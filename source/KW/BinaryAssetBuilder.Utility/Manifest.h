#pragma once

#include "Asset.h"
#include "AssetStream.h"
#include "ReferencedManifest.h"

namespace BinaryAssetBuilder
{
namespace Utility
{

// A .manifest file read into memory, with the assets it lists.
public ref class Manifest
{
private:
	char *m_pBuffer;
	AssetStream::ManifestHeader *m_pHeader;
	System::String ^m_FileName;
	array<Asset ^> ^m_Assets;
	System::Collections::Generic::Dictionary<unsigned int, System::String ^> ^m_StringHashes;
	array<ReferencedManifest ^> ^m_ReferencedManifests;
	Manifest ^m_PatchManifest;

	bool ReadManifest( System::String ^fileName, array<System::String ^> ^patchSearchPaths, System::Collections::Generic::List<System::String ^> ^ancestors );

	void Free();

public:
	Manifest();

	static Manifest ^Create( System::String ^fileName );
	static Manifest ^Create( System::String ^fileName, array<System::String ^> ^patchSearchPaths );

	bool Reload();

	bool Load( System::String ^fileName )
	{
		return Load( fileName, nullptr );
	}

	bool Load( System::String ^fileName, array<System::String ^> ^patchSearchPaths );
	void LoadStringHashes( System::String ^basePath );

	property bool IsLoaded
	{
		bool get();
	}

	property Manifest ^PatchManifest
	{
		Manifest ^get();
	}

	property array<ReferencedManifest ^> ^ReferencedManifests
	{
		array<ReferencedManifest ^> ^get();
	}

	property System::String ^FileName
	{
		System::String ^get();
	}

	property array<Asset ^> ^Assets
	{
		array<Asset ^> ^get();
	}

	property unsigned int AssetCount
	{
		unsigned int get();
	}

	property int AssetNameBufferSize
	{
		int get();
	}

	property int ExternalReferenceBufferSize
	{
		int get();
	}

	property int ExternalManifestNameBufferSize
	{
		int get();
	}

	property int SourceFileNameBufferSize
	{
		int get();
	}

	property bool IsLinked
	{
		bool get();
	}

	property bool IsBigEndian
	{
		bool get();
	}

	property int Version
	{
		int get();
	}

	property unsigned int StreamChecksum
	{
		unsigned int get();
	}

	property unsigned int AllTypesHash
	{
		unsigned int get();
	}

	property unsigned int TotalInstanceDataSize
	{
		unsigned int get();
	}

	property unsigned int MaxImportsChunkSize
	{
		unsigned int get();
	}

	property unsigned int MaxRelocationChunkSize
	{
		unsigned int get();
	}

	property unsigned int MaxInstanceChunkSize
	{
		unsigned int get();
	}

	System::String ^StringFromHash( unsigned int hash );

	!Manifest()
	{
		delete[] m_pBuffer;
		m_pBuffer = NULL;
	}

	~Manifest()
	{
		Free();
	}
};

}
}
