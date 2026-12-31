#pragma once

#include "AssetStream.h"
#include "Endian.h"
#include "ManifestFormat.h"

namespace AssetStream
{

// Reads the header of a manifest of any version, in either byte order. Returns its size in the file, or 0 if it is incomplete.
int ReadManifestHeader( const char *data, int size, ManifestHeader &header );

// Writes the header in the form of its version. Returns its size in the file.
int WriteManifestHeader( char *data, const ManifestHeader &source );

}

namespace BinaryAssetBuilder
{
namespace Utility
{

// The header of a manifest to be written.
public ref class ManifestHeader
{
private:
	AssetStream::ManifestHeader *m_Data;

public:
	ManifestHeader()
		: m_Data( new AssetStream::ManifestHeader() )
	{
		m_Data->Version = ManifestFormat::Current->Version;
	}

	~ManifestHeader()
	{
		this->!ManifestHeader();
	}

	!ManifestHeader()
	{
		delete m_Data;
		m_Data = NULL;
	}

	void SaveToStream( System::IO::Stream ^output, bool isBigEndian );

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
};

}
}
