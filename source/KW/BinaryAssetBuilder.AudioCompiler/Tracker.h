#pragma once

#include <algorithm>
#include <deque>
#include <stack>
#include <string>
#include <vector>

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
			RelocationData = malloc( RelocationDataSize );
		if ( ImportsDataSize > 0 )
			ImportsData = malloc( ImportsDataSize );
		InstanceData = malloc( InstanceDataSize );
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
		std::string Unknown00;
		std::string Unknown1C;
	};

private:
	struct Block
	{
		void *m_Data;
		unsigned int m_Size;
	};

	struct Bookmark
	{
		unsigned int m_Block;
		unsigned int m_Offset;
		unsigned int m_Target;

		// SDK bug: orders by the block and the target, not the offset in the block.
		bool operator<( const Bookmark &right ) const
		{
			if ( m_Block < right.m_Block )
				return true;
			if ( m_Block > right.m_Block )
				return false;
			return m_Target < right.m_Target;
		}
	};

	static bool BookmarkCompare( const Bookmark &left, const Bookmark &right )
	{
		return left < right;
	}

	typedef std::vector<Block>::iterator BlockIterator;
	typedef std::vector<Bookmark>::iterator BookmarkIterator;

	unsigned int m_TotalSize;
	std::stack<unsigned int> m_Stack;
	std::vector<Block> m_Blocks;
	std::vector<Bookmark> m_Relocations;
	std::vector<Bookmark> m_Imports;
	bool m_IsBigEndian;

public:
	void ByteSwap16( unsigned short &value )
	{
		unsigned char *src = (unsigned char *)&value;
		unsigned short swapped;
		unsigned char *dst = (unsigned char *)&swapped;
		dst[0] = src[1];
		dst[1] = src[0];
		value = swapped;
	}

	void ByteSwap32( unsigned int &value )
	{
		unsigned char *src = (unsigned char *)&value;
		unsigned int swapped;
		unsigned char *dst = (unsigned char *)&swapped;
		dst[0] = src[3];
		dst[1] = src[2];
		dst[2] = src[1];
		dst[3] = src[0];
		value = swapped;
	}

	void EndianCorrect( unsigned char &value )
	{
	}

	void EndianCorrect( unsigned short &value )
	{
		if ( m_IsBigEndian )
			ByteSwap16( value );
	}

	void EndianCorrect( unsigned int &value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( value );
	}

	void EndianCorrect( float &value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( (unsigned int &)value );
	}

	unsigned short ByteSwapped( unsigned short value )
	{
		if ( m_IsBigEndian )
			ByteSwap16( value );
		return value;
	}

	unsigned int ByteSwapped( unsigned int value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( value );
		return value;
	}

	int ByteSwapped( int value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( (unsigned int &)value );
		return value;
	}

	float ByteSwapped( float value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( (unsigned int &)value );
		return value;
	}

	void EndianCorrect( int &value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( (unsigned int &)value );
	}

	void *Push( void **pointerLocation, unsigned int objectSize, unsigned int objectCount )
	{
		unsigned int parent = m_Stack.top();
		unsigned int block = Allocate( objectCount, objectSize );
		m_Stack.push( block );
		if ( pointerLocation )
		{
			Bookmark bookmark;
			bookmark.m_Block = parent;
			bookmark.m_Offset = (unsigned int)( (char *)pointerLocation - (char *)m_Blocks.at( parent ).m_Data );
			bookmark.m_Target = block;
			*pointerLocation = m_Blocks.at( block ).m_Data;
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

	void Pop()
	{
		m_Stack.pop();
	}

	Tracker() :
		m_TotalSize( 0 )
	{
		m_IsBigEndian = false;
	}

	template <class T>
	Tracker( T **rootPointer, bool isBigEndian ) :
		m_TotalSize( 0 )
	{
		m_IsBigEndian = isBigEndian;
		unsigned int pos = Allocate( 1, sizeof( T ) );
		m_Stack.push( pos );
		*rootPointer = (T *)m_Blocks.at( pos ).m_Data;
	}

	static Tracker &NullTracker()
	{
		static Tracker nullTracker;
		return nullTracker;
	}

	~Tracker()
	{
		while ( !m_Blocks.empty() )
		{
			free( m_Blocks.back().m_Data );
			m_Blocks.pop_back();
		}
	}

	bool MakeRelocatable( Chunk *chunk )
	{
		unsigned int importsSize = m_Imports.size() > 0 ? ( m_Imports.size() + 1 ) * sizeof( unsigned int ) : 0;
		unsigned int relocationSize = m_Relocations.size() > 0 ? ( m_Relocations.size() + 1 ) * sizeof( unsigned int ) : 0;
		if ( !chunk->Allocate( m_TotalSize, relocationSize, importsSize ) )
			return false;

		char *instanceData = (char *)chunk->InstanceData;
		char *dest = instanceData;
		// SDK bug: the offsets are never deleted.
		unsigned int *blockOffsets = new unsigned int[m_Blocks.size()];
		unsigned int remaining = m_TotalSize;
		int blockIndex = 0;
		for ( BlockIterator it = m_Blocks.begin(); it != m_Blocks.end(); ++it )
		{
			memcpy( dest, it->m_Data, it->m_Size );
			blockOffsets[blockIndex] = dest - instanceData;
			blockIndex++;
			remaining -= it->m_Size;
			dest += it->m_Size;
		}

		if ( relocationSize > 0 )
		{
			unsigned int *relocation = (unsigned int *)chunk->RelocationData;
			std::sort( m_Relocations.begin(), m_Relocations.end(), BookmarkCompare );
			for ( BookmarkIterator it = m_Relocations.begin(); it != m_Relocations.end(); ++it )
			{
				unsigned int offset = blockOffsets[it->m_Block] + it->m_Offset;
				*relocation = ByteSwapped( offset );
				unsigned int target = blockOffsets[it->m_Target];
				*(unsigned int *)( instanceData + offset ) = ByteSwapped( target );
				relocation++;
			}
			*relocation = 0xFFFFFFFF;
		}

		if ( importsSize > 0 )
		{
			unsigned int *import = (unsigned int *)chunk->ImportsData;
			std::sort( m_Imports.begin(), m_Imports.end(), BookmarkCompare );
			for ( BookmarkIterator it = m_Imports.begin(); it != m_Imports.end(); ++it )
			{
				unsigned int offset = blockOffsets[it->m_Block] + it->m_Offset;
				*import = ByteSwapped( offset );
				int target = it->m_Target;
				*(int *)( instanceData + offset ) = ByteSwapped( target );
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
		block.m_Data = calloc( 1, size );
		block.m_Size = size;
		m_Blocks.push_back( block );
		m_TotalSize += block.m_Size;
		return m_Blocks.size() - 1;
	}

	void AddReference( void *location, unsigned int value )
	{
		unsigned int block = m_Stack.top();
		Bookmark bookmark;
		bookmark.m_Block = block;
		bookmark.m_Offset = (unsigned int)( (char *)location - (char *)m_Blocks.at( block ).m_Data );
		bookmark.m_Target = value;
		*(unsigned int *)location = value;
		m_Imports.push_back( bookmark );
	}
};

}
