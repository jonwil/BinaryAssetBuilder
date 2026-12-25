#pragma once

#include "AssetStream.h"
#include "Endian.h"
#include "StructWrapper.h"

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class ManifestHeader : public StructWrapper<AssetStream::ManifestHeader>
{
protected:
	virtual void Swap() override
	{
		m_Data->AssetCount = EA::Endian::big_endian( m_Data->AssetCount );
		m_Data->AssetNameBufferSize = EA::Endian::big_endian( m_Data->AssetNameBufferSize );
		m_Data->AssetReferenceBufferSize = EA::Endian::big_endian( m_Data->AssetReferenceBufferSize );
		m_Data->MaxImportsChunkSize = EA::Endian::big_endian( m_Data->MaxImportsChunkSize );
		m_Data->MaxInstanceChunkSize = EA::Endian::big_endian( m_Data->MaxInstanceChunkSize );
		m_Data->MaxRelocationChunkSize = EA::Endian::big_endian( m_Data->MaxRelocationChunkSize );
		m_Data->ReferencedManifestNameBufferSize = EA::Endian::big_endian( m_Data->ReferencedManifestNameBufferSize );
		m_Data->SourceFileNameBufferSize = EA::Endian::big_endian( m_Data->SourceFileNameBufferSize );
		m_Data->StreamChecksum = EA::Endian::big_endian( m_Data->StreamChecksum );
		m_Data->AllTypesHash = EA::Endian::big_endian( m_Data->AllTypesHash );
		m_Data->TotalInstanceDataSize = EA::Endian::big_endian( m_Data->TotalInstanceDataSize );
		m_Data->Version = EA::Endian::big_endian( m_Data->Version );
		m_Data->Header = EA::Endian::big_endian( m_Data->Header );
	}

public:
	ManifestHeader()
	{
		m_Data->Header = HeaderIdentifier;
		m_Data->Version = LatestVersion;
	}

	virtual void SaveToStream( System::IO::Stream ^output, bool isBigEndian ) override
	{
		m_Data->IsBigEndian = isBigEndian;
		StructWrapper<AssetStream::ManifestHeader>::SaveToStream( output, isBigEndian );
	}

	static property unsigned int HeaderIdentifier
	{
		unsigned int get()
		{
			return 0;
		}
	}

	static property unsigned short LatestVersion
	{
		unsigned short get()
		{
			return 7;
		}
	}

	property unsigned int AssetCount
	{
		unsigned int get()
		{
			return m_Data->AssetCount;
		}

		void set( unsigned int value )
		{
			m_Data->AssetCount = value;
		}
	}

	property unsigned int AssetNameBufferSize
	{
		unsigned int get()
		{
			return m_Data->AssetNameBufferSize;
		}

		void set( unsigned int value )
		{
			m_Data->AssetNameBufferSize = value;
		}
	}

	property unsigned int AssetReferenceBufferSize
	{
		unsigned int get()
		{
			return m_Data->AssetReferenceBufferSize;
		}

		void set( unsigned int value )
		{
			m_Data->AssetReferenceBufferSize = value;
		}
	}

	property unsigned int MaxImportsChunkSize
	{
		unsigned int get()
		{
			return m_Data->MaxImportsChunkSize;
		}

		void set( unsigned int value )
		{
			m_Data->MaxImportsChunkSize = value;
		}
	}

	property unsigned int MaxInstanceChunkSize
	{
		unsigned int get()
		{
			return m_Data->MaxInstanceChunkSize;
		}

		void set( unsigned int value )
		{
			m_Data->MaxInstanceChunkSize = value;
		}
	}

	property unsigned int MaxRelocationChunkSize
	{
		unsigned int get()
		{
			return m_Data->MaxRelocationChunkSize;
		}

		void set( unsigned int value )
		{
			m_Data->MaxRelocationChunkSize = value;
		}
	}

	property unsigned int ReferencedManifestNameBufferSize
	{
		unsigned int get()
		{
			return m_Data->ReferencedManifestNameBufferSize;
		}

		void set( unsigned int value )
		{
			m_Data->ReferencedManifestNameBufferSize = value;
		}
	}

	property unsigned int SourceFileNameBufferSize
	{
		unsigned int get()
		{
			return m_Data->SourceFileNameBufferSize;
		}

		void set( unsigned int value )
		{
			m_Data->SourceFileNameBufferSize = value;
		}
	}

	property unsigned int StreamChecksum
	{
		unsigned int get()
		{
			return m_Data->StreamChecksum;
		}

		void set( unsigned int value )
		{
			m_Data->StreamChecksum = value;
		}
	}

	property unsigned int AllTypesHash
	{
		unsigned int get()
		{
			return m_Data->AllTypesHash;
		}

		void set( unsigned int value )
		{
			m_Data->AllTypesHash = value;
		}
	}

	property unsigned int TotalInstanceDataSize
	{
		unsigned int get()
		{
			return m_Data->TotalInstanceDataSize;
		}

		void set( unsigned int value )
		{
			m_Data->TotalInstanceDataSize = value;
		}
	}

	property bool IsLinked
	{
		bool get()
		{
			return m_Data->IsLinked;
		}

		void set( bool value )
		{
			m_Data->IsLinked = value;
		}
	}

	property unsigned short Version
	{
		unsigned short get()
		{
			return m_Data->Version;
		}

		void set( unsigned short value )
		{
			m_Data->Version = value;
		}
	}

	property unsigned int Header
	{
		unsigned int get()
		{
			return m_Data->Header;
		}

		void set( unsigned int value )
		{
			m_Data->Header = value;
		}
	}

	property bool IsBigEndian
	{
		bool get()
		{
			return m_Data->IsBigEndian;
		}
	}
};

}
}
