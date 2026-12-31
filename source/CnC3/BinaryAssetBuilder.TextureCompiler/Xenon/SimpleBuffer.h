#pragma once

#include "../../../CheckedMemory.h"

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

public struct SimpleBuffer
{
	void *m_Data;
	unsigned int m_Size;
	unsigned int m_Capacity;

	SimpleBuffer( unsigned int capacity )
	{
		m_Size = 0;
		m_Capacity = capacity;
		m_Data = CheckMemory( malloc( m_Capacity ) );
	}

	~SimpleBuffer()
	{
		if ( m_Data )
		{
			free( m_Data );
			m_Data = NULL;
		}
		m_Size = 0;
		m_Capacity = 0;
	}

	void Reset()
	{
		m_Size = 0;
	}

	void Append( const void *data, unsigned int size )
	{
		if ( m_Size + size > m_Capacity )
		{
			unsigned int capacity = m_Capacity;
			while ( m_Size + size > capacity )
			{
				capacity *= 2;
			}
			m_Data = CheckMemory( realloc( m_Data, capacity ) );
			m_Capacity = capacity;
		}
		memcpy( (char *)m_Data + m_Size, data, size );
		m_Size += size;
	}
};

}
}
