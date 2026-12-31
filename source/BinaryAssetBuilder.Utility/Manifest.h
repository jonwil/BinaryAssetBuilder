#pragma once

#include "Asset.h"
#include "AssetEntry.h"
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
	System::Collections::Generic::IDictionary<unsigned int, System::String ^> ^m_StringHashes;
	array<ReferencedManifest ^> ^m_ReferencedManifests;
	Manifest ^m_PatchManifest;

	// The first place of each asset in the manifest, to find one without going through them all.
	System::Collections::Generic::Dictionary<unsigned __int64, int> ^m_Positions;

	bool ReadManifest( System::String ^fileName, array<System::String ^> ^patchSearchPaths, bool validateAssets, System::Collections::Generic::List<System::String ^> ^ancestors );

	void Free()
	{
		delete m_pHeader;
		m_pHeader = NULL;
		m_Positions = nullptr;
		m_StringHashes = nullptr;
		m_ReferencedManifests = nullptr;
		m_PatchManifest = nullptr;
		m_Assets = nullptr;
		m_FileName = nullptr;
		if ( m_pBuffer != NULL )
		{
			delete[] m_pBuffer;
			m_pBuffer = NULL;
		}
	}

public:
	Manifest();

	static Manifest ^Create( System::String ^fileName );
	static Manifest ^Create( System::String ^fileName, array<System::String ^> ^patchSearchPaths );
	static Manifest ^Create( System::String ^fileName, array<System::String ^> ^patchSearchPaths, bool validateAssets );

	bool Reload();

	bool Load( System::String ^fileName )
	{
		return Load( fileName, nullptr, true );
	}

	bool Load( System::String ^fileName, bool validateAssets )
	{
		return Load( fileName, nullptr, validateAssets );
	}

	bool Load( System::String ^fileName, array<System::String ^> ^patchSearchPaths )
	{
		return Load( fileName, patchSearchPaths, true );
	}

	bool Load( System::String ^fileName, array<System::String ^> ^patchSearchPaths, bool validateAssets );
	void LoadStringHashes( System::String ^basePath );
	int GetBaseStreamPosition( AssetEntry ^assetEntry );
	static bool IsEquivalent( AssetEntry ^assetEntry, Asset ^asset );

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
		delete m_pHeader;
		m_pHeader = NULL;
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
