#pragma once

#include "AssetStream.h"
#include "Endian.h"
#include "StructWrapper.h"

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class AssetHeader : public StructWrapper<AssetStream::AssetHeader>
{
protected:
	virtual void Swap() override
	{
		m_Data->Id.TypeId = EA::Endian::big_endian( m_Data->Id.TypeId );
		m_Data->Id.InstanceId = EA::Endian::big_endian( m_Data->Id.InstanceId );
		m_Data->ImportsDataSize = EA::Endian::big_endian( m_Data->ImportsDataSize );
		m_Data->InstanceDataSize = EA::Endian::big_endian( m_Data->InstanceDataSize );
		m_Data->InstanceHash = EA::Endian::big_endian( m_Data->InstanceHash );
		m_Data->RelocationDataSize = EA::Endian::big_endian( m_Data->RelocationDataSize );
		m_Data->TypeHash = EA::Endian::big_endian( m_Data->TypeHash );
	}

public:
	AssetHeader()
	{
		m_Data->Unknown1C = 0;
	}

	bool IsValidFileLength( System::Int64 fileLength )
	{
		return (System::Int64)m_Data->InstanceDataSize + sizeof( AssetStream::AssetHeader ) +
			m_Data->RelocationDataSize + m_Data->ImportsDataSize == fileLength;
	}

	property unsigned int TypeId
	{
		unsigned int get()
		{
			return m_Data->Id.TypeId;
		}

		void set( unsigned int value )
		{
			m_Data->Id.TypeId = value;
		}
	}

	property unsigned int InstanceId
	{
		unsigned int get()
		{
			return m_Data->Id.InstanceId;
		}

		void set( unsigned int value )
		{
			m_Data->Id.InstanceId = value;
		}
	}

	property unsigned int InstanceHash
	{
		unsigned int get()
		{
			return m_Data->InstanceHash;
		}

		void set( unsigned int value )
		{
			m_Data->InstanceHash = value;
		}
	}

	property unsigned int TypeHash
	{
		unsigned int get()
		{
			return m_Data->TypeHash;
		}

		void set( unsigned int value )
		{
			m_Data->TypeHash = value;
		}
	}

	property int ImportsDataSize
	{
		int get()
		{
			return m_Data->ImportsDataSize;
		}

		void set( int value )
		{
			m_Data->ImportsDataSize = value;
		}
	}

	property int InstanceDataSize
	{
		int get()
		{
			return m_Data->InstanceDataSize;
		}

		void set( int value )
		{
			m_Data->InstanceDataSize = value;
		}
	}

	property int RelocationDataSize
	{
		int get()
		{
			return m_Data->RelocationDataSize;
		}

		void set( int value )
		{
			m_Data->RelocationDataSize = value;
		}
	}
};

}
}
