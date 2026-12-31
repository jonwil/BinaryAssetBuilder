#pragma once

#include "AssetStream.h"
#include "Endian.h"
#include "ManifestFormat.h"
#include "StructWrapper.h"

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class AssetEntry : public StructWrapper<AssetStream::AssetEntry>
{
protected:
	virtual void Swap() override
	{
		m_Data->Id.TypeId = EA::Endian::big_endian( m_Data->Id.TypeId );
		m_Data->Id.InstanceId = EA::Endian::big_endian( m_Data->Id.InstanceId );
		m_Data->InstanceHash = EA::Endian::big_endian( m_Data->InstanceHash );
		m_Data->TypeHash = EA::Endian::big_endian( m_Data->TypeHash );
		m_Data->AssetReferenceOffset = EA::Endian::big_endian( m_Data->AssetReferenceOffset );
		m_Data->AssetReferenceCount = EA::Endian::big_endian( m_Data->AssetReferenceCount );
		m_Data->NameOffset = EA::Endian::big_endian( m_Data->NameOffset );
		m_Data->SourceFileNameOffset = EA::Endian::big_endian( m_Data->SourceFileNameOffset );
		m_Data->InstanceDataSize = EA::Endian::big_endian( m_Data->InstanceDataSize );
		m_Data->RelocationDataSize = EA::Endian::big_endian( m_Data->RelocationDataSize );
		m_Data->ImportsDataSize = EA::Endian::big_endian( m_Data->ImportsDataSize );
		m_Data->Tokenized = EA::Endian::big_endian( m_Data->Tokenized );
	}

	virtual int GetSize() override
	{
		return ManifestFormat::Current->HasTokenized ? sizeof( AssetStream::AssetEntry ) : offsetof( AssetStream::AssetEntry, Tokenized );
	}

public:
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

	property int AssetReferenceOffset
	{
		int get()
		{
			return m_Data->AssetReferenceOffset;
		}

		void set( int value )
		{
			m_Data->AssetReferenceOffset = value;
		}
	}

	property int AssetReferenceCount
	{
		int get()
		{
			return m_Data->AssetReferenceCount;
		}

		void set( int value )
		{
			m_Data->AssetReferenceCount = value;
		}
	}

	property int NameOffset
	{
		int get()
		{
			return m_Data->NameOffset;
		}

		void set( int value )
		{
			m_Data->NameOffset = value;
		}
	}

	property int SourceFileNameOffset
	{
		int get()
		{
			return m_Data->SourceFileNameOffset;
		}

		void set( int value )
		{
			m_Data->SourceFileNameOffset = value;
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

	property unsigned int Tokenized
	{
		unsigned int get()
		{
			return m_Data->Tokenized;
		}

		void set( unsigned int value )
		{
			m_Data->Tokenized = value;
		}
	}
};

}
}
