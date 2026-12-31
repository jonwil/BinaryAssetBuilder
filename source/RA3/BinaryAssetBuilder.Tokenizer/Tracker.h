#pragma once

#include "../../CheckedMemory.h"
#include <EASTL/sort.h>
#include <EASTL/stack.h>
#include <EASTL/string.h>
#include <EASTL/vector.h>

#include "Endian.h"

namespace Relo
{

struct Chunk
{
	Chunk()
	{
		InstanceData = NULL;
		InstanceDataSize = 0;
		RelocationData = NULL;
		RelocationDataSize = 0;
		ImportsData = NULL;
		ImportsDataSize = 0;
	}

	~Chunk()
	{
		Free();
	}

	bool Allocate( unsigned int instanceBufferSize, unsigned int relocationBufferSize, unsigned int importsBufferSize )
	{
		RelocationDataSize = relocationBufferSize;
		InstanceDataSize = instanceBufferSize;
		ImportsDataSize = importsBufferSize;
		if ( RelocationDataSize > 0 )
			RelocationData = CheckMemory( malloc( RelocationDataSize ) );
		if ( ImportsDataSize > 0 )
			ImportsData = CheckMemory( malloc( ImportsDataSize ) );
		InstanceData = CheckMemory( malloc( InstanceDataSize ) );
		return true;
	}

	void Free()
	{
		if ( RelocationData )
		{
			free( RelocationData );
			RelocationData = NULL;
		}
		if ( ImportsData )
		{
			free( ImportsData );
			ImportsData = NULL;
		}
		if ( InstanceData )
		{
			free( InstanceData );
			InstanceData = NULL;
		}
	}

	void *InstanceData;
	unsigned int InstanceDataSize;
	void *RelocationData;
	unsigned int RelocationDataSize;
	void *ImportsData;
	unsigned int ImportsDataSize;
};

class Tracker
{
public:
	struct ExternalReference
	{
		eastl::string Unknown00;
		eastl::string Unknown10;
	};

private:
	struct Block
	{
		void *m_Data;
		unsigned int m_Size;
		unsigned int m_ElementSize;
	};

	template <class T>
	struct GenericBookmark
	{
		unsigned int m_Block;
		unsigned int m_Offset;
		T m_Target;

		bool operator<( const GenericBookmark &right ) const
		{
			if ( m_Block < right.m_Block )
				return true;
			if ( m_Block > right.m_Block )
				return false;
			return m_Offset < right.m_Offset;
		}
	};

	template <class B>
	static bool BookmarkCompare( const B &left, const B &right )
	{
		return left < right;
	}

	template <class T>
	void AlterBookmark( GenericBookmark<T> &bookmark, unsigned int aStart, unsigned int bStart, unsigned int elementSize )
	{
		unsigned int offset = bookmark.m_Offset;
		if ( offset >= aStart && offset < aStart + elementSize )
			bookmark.m_Offset = offset - aStart + bStart;
		else if ( offset >= bStart && offset < bStart + elementSize )
			bookmark.m_Offset = offset - bStart + aStart;
	}

	typedef eastl::vector<Block>::iterator BlockIterator;
	typedef eastl::vector<GenericBookmark<unsigned int> >::iterator BookmarkIterator;
	typedef eastl::vector<GenericBookmark<void *> >::iterator MemberOffsetIterator;

	unsigned int m_TotalSize;
	eastl::stack<unsigned int> m_Stack;
	eastl::vector<Block> m_Blocks;
	eastl::vector<GenericBookmark<unsigned int> > m_Relocations;
	eastl::vector<GenericBookmark<unsigned int> > m_Imports;
	eastl::vector<GenericBookmark<void *> > m_MemberOffsets;
	unsigned int *m_BlockOffsets;

public:
	void *Push( void **pointerLocation, unsigned int objectSize, unsigned int objectCount )
	{
		if ( m_Stack.size() == 0 )
		{
			unsigned int block = Allocate( objectCount, objectSize );
			m_Stack.push( block );
			return *pointerLocation = m_Blocks[block].m_Data;
		}
		unsigned int parent = m_Stack.top();
		unsigned int block = Allocate( objectCount, objectSize );
		m_Stack.push( block );
		if ( pointerLocation )
		{
			GenericBookmark<unsigned int> bookmark;
			bookmark.m_Block = parent;
			bookmark.m_Offset = (unsigned int)( (char *)pointerLocation - (char *)m_Blocks[parent].m_Data );
			bookmark.m_Target = block;
			*pointerLocation = m_Blocks[block].m_Data;
			m_Relocations.push_back( bookmark );
			return *pointerLocation;
		}
		return NULL;
	}

	template <class T>
	T *Push( T **pointerLocation, unsigned int objectCount = 1 )
	{
		return (T *)Push( (void **)pointerLocation, sizeof( T ), objectCount );
	}

	bool GetMemberOffset( const void *member, unsigned int &offset )
	{
		unsigned int blockOffset = 0;
		for ( BlockIterator it = m_Blocks.begin(); it != m_Blocks.end(); ++it )
		{
			const char *data = (const char *)it->m_Data;
			if ( member >= data && member < data + it->m_Size )
			{
				offset = blockOffset + ( (const char *)member - data );
				return true;
			}
			blockOffset += it->m_Size;
		}
		return false;
	}

	bool ExchangePointers( const void *a, const void *b )
	{
		unsigned int index = m_Stack.top();
		Block &block = m_Blocks[index];
		const char *end = (const char *)block.m_Data + block.m_Size;
		if ( a < block.m_Data || a >= end || b < block.m_Data || b >= end )
			return false;
		unsigned int aStart = (unsigned int)( (const char *)a - (const char *)block.m_Data );
		unsigned int bStart = (unsigned int)( (const char *)b - (const char *)block.m_Data );
		for ( BookmarkIterator it = m_Relocations.begin(); it != m_Relocations.end(); ++it )
		{
			if ( it->m_Block == index )
				AlterBookmark( *it, aStart, bStart, block.m_ElementSize );
		}
		for ( BookmarkIterator it = m_Imports.begin(); it != m_Imports.end(); ++it )
		{
			if ( it->m_Block == index )
				AlterBookmark( *it, aStart, bStart, block.m_ElementSize );
		}
		for ( MemberOffsetIterator it = m_MemberOffsets.begin(); it != m_MemberOffsets.end(); ++it )
		{
			if ( it->m_Block == index )
				AlterBookmark( *it, aStart, bStart, block.m_ElementSize );
		}
		return true;
	}

	template <class T>
	bool ExchangeObjects( T &a, T &b )
	{
		return ExchangePointers( &a, &b );
	}

	void FixupMemberOffsets( Tracker &dataOwner, Chunk &chunk, Endian::EndianHelper &endian )
	{
		char *instanceData = (char *)chunk.InstanceData;
		for ( MemberOffsetIterator it = m_MemberOffsets.begin(); it != m_MemberOffsets.end(); ++it )
		{
			unsigned int offset = m_BlockOffsets[it->m_Block] + it->m_Offset;
			unsigned int memberOffset;
			dataOwner.GetMemberOffset( it->m_Target, memberOffset );
			*(unsigned int *)( instanceData + offset ) = endian.EndianToPlatform( chunk.InstanceDataSize + memberOffset );
		}
	}

	Tracker() :
		m_TotalSize( 0 ),
		m_BlockOffsets( NULL )
	{
	}

	static Tracker &NullTracker()
	{
		static Tracker nullTracker;
		return nullTracker;
	}

	template <class T>
	Tracker( T **rootPointer ) :
		m_TotalSize( 0 ),
		m_BlockOffsets( NULL )
	{
		unsigned int pos = Allocate( 1, sizeof( T ) );
		m_Stack.push( pos );
		*rootPointer = (T *)m_Blocks[pos].m_Data;
	}

	~Tracker()
	{
		while ( !m_Blocks.empty() )
		{
			free( m_Blocks.back().m_Data );
			m_Blocks.pop_back();
		}
		if ( m_BlockOffsets )
			delete[] m_BlockOffsets;
	}

	bool MakeRelocatable( Chunk *chunk, Endian::EndianHelper &endian, unsigned int absoluteInstanceOffset )
	{
		unsigned int importsSize = m_Imports.size() > 0 ? ( m_Imports.size() + 1 ) * sizeof( unsigned int ) : 0;
		unsigned int relocationSize = m_Relocations.size() > 0 ? ( m_Relocations.size() + 1 ) * sizeof( unsigned int ) : 0;
		if ( !chunk->Allocate( m_TotalSize, relocationSize, importsSize ) )
			return false;

		char *instanceData = (char *)chunk->InstanceData;
		char *dest = instanceData;
		if ( m_BlockOffsets )
			delete[] m_BlockOffsets;
		m_BlockOffsets = new unsigned int[m_Blocks.size()];
		unsigned int remaining = m_TotalSize;
		int blockIndex = 0;
		for ( BlockIterator it = m_Blocks.begin(); it != m_Blocks.end(); ++it )
		{
			memcpy( dest, it->m_Data, it->m_Size );
			m_BlockOffsets[blockIndex] = dest - instanceData;
			blockIndex++;
			remaining -= it->m_Size;
			dest += it->m_Size;
		}

		if ( relocationSize > 0 )
		{
			unsigned int *relocation = (unsigned int *)chunk->RelocationData;
			eastl::sort( m_Relocations.begin(), m_Relocations.end(), BookmarkCompare<GenericBookmark<unsigned int> > );
			for ( BookmarkIterator it = m_Relocations.begin(); it != m_Relocations.end(); ++it )
			{
				unsigned int offset = m_BlockOffsets[it->m_Block] + it->m_Offset;
				*relocation = endian.EndianToPlatform( offset + absoluteInstanceOffset );
				unsigned int target = m_BlockOffsets[it->m_Target];
				*(unsigned int *)( instanceData + offset ) = endian.EndianToPlatform( target + absoluteInstanceOffset );
				relocation++;
			}
			*relocation = 0xFFFFFFFF;
		}

		if ( importsSize > 0 )
		{
			unsigned int *import = (unsigned int *)chunk->ImportsData;
			eastl::sort( m_Imports.begin(), m_Imports.end(), BookmarkCompare<GenericBookmark<unsigned int> > );
			for ( BookmarkIterator it = m_Imports.begin(); it != m_Imports.end(); ++it )
			{
				unsigned int offset = m_BlockOffsets[it->m_Block] + it->m_Offset;
				*import = endian.EndianToPlatform( offset + absoluteInstanceOffset );
				int target = it->m_Target;
				*(int *)( instanceData + offset ) = endian.EndianToPlatform( target + 1 );
				import++;
			}
			*import = 0xFFFFFFFF;
		}

		return true;
	}

	unsigned int Allocate( unsigned int count, unsigned int elementSize )
	{
		unsigned int size = ( count * elementSize + 3 ) & ~3;
		Block block;
		block.m_Data = CheckMemory( calloc( 1, size ) );
		block.m_Size = size;
		block.m_ElementSize = elementSize;
		m_Blocks.push_back( block );
		m_TotalSize += block.m_Size;
		return m_Blocks.size() - 1;
	}

	void Pop()
	{
		m_Stack.pop();
	}

	void AddReference( void *location, unsigned int value )
	{
		unsigned int block = m_Stack.top();
		GenericBookmark<unsigned int> bookmark;
		bookmark.m_Block = block;
		bookmark.m_Offset = (unsigned int)( (char *)location - (char *)m_Blocks[block].m_Data );
		bookmark.m_Target = value;
		*(unsigned int *)location = value;
		m_Imports.push_back( bookmark );
	}

	void BookmarkMemberOffset( void *member, void *&offset )
	{
		unsigned int block = m_Stack.top();
		GenericBookmark<void *> bookmark;
		bookmark.m_Block = block;
		bookmark.m_Offset = (unsigned int)( (char *)&offset - (char *)m_Blocks[block].m_Data );
		bookmark.m_Target = member;
		m_MemberOffsets.push_back( bookmark );
	}
};

}
