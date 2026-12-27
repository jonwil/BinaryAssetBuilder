#include "Stdafx.h"
#include "Manifest.h"
#include "AssetHandle.h"
#include "Endian.h"

using namespace System;
using namespace System::Collections::Generic;
using namespace System::IO;
using namespace System::Xml;

namespace BinaryAssetBuilder
{
namespace Utility
{

Manifest::Manifest()
{
	m_StringHashes = gcnew SortedDictionary<unsigned int, String ^>();
	m_PatchManifest = nullptr;
}

Manifest ^Manifest::Create( String ^fileName )
{
	Manifest ^manifest = gcnew Manifest();
	return manifest->Load( fileName, nullptr ) ? manifest : nullptr;
}

Manifest ^Manifest::Create( String ^fileName, array<String ^> ^patchSearchPaths )
{
	Manifest ^manifest = gcnew Manifest();
	return manifest->Load( fileName, patchSearchPaths ) ? manifest : nullptr;
}

Manifest ^Manifest::Create( String ^fileName, array<String ^> ^patchSearchPaths, bool validateAssets )
{
	Manifest ^manifest = gcnew Manifest();
	if ( manifest->Load( fileName, patchSearchPaths, validateAssets ) )
		return manifest;
	return nullptr;
}

bool Manifest::Reload()
{
	if ( String::IsNullOrEmpty( m_FileName ) )
		return false;
	return Load( m_FileName );
}

bool Manifest::Load( String ^fileName, array<String ^> ^patchSearchPaths, bool validateAssets )
{
	Free();
	m_pHeader = NULL;
	m_FileName = Path::GetFullPath( fileName );

	pin_ptr<const wchar_t> nativeFileName = PtrToStringChars( fileName );
	FILE *file = _wfopen( nativeFileName, L"rb" );
	if ( file == NULL )
		return false;
	fseek( file, 0, SEEK_END );
	long fileSize = ftell( file );
	if ( fileSize < (long)sizeof( AssetStream::ManifestHeader ) )
	{
		fclose( file );
		throw gcnew ArgumentException( "Can't read manifest. Incomplete file header." );
	}
	fseek( file, 0, SEEK_SET );
	m_pBuffer = new char[fileSize];
	size_t bytesRead = fread( m_pBuffer, 1, fileSize, file );
	fclose( file );
	if ( bytesRead != (size_t)fileSize )
	{
		Free();
		throw gcnew IOException( "Can't read manifest. Incomplete file." );
	}

	AssetStream::ManifestHeader *pHeader = (AssetStream::ManifestHeader *)m_pBuffer;
	unsigned short version = pHeader->IsBigEndian ? EA::Endian::big_endian( pHeader->Version ) : pHeader->Version;
	if ( pHeader->Header != ManifestHeader::HeaderIdentifier || version != ManifestHeader::LatestVersion )
	{
		Free();
		throw gcnew ArgumentException( "Can't read manifest. Unsupported file version." );
	}

	String ^basePath = Path::Combine( Path::GetDirectoryName( m_FileName ), Path::GetFileNameWithoutExtension( m_FileName ) );
	LoadStringHashes( basePath );

	char *pCurrent = m_pBuffer + sizeof( AssetStream::ManifestHeader );
	m_pHeader = pHeader;
	m_pHeader->Version = version;
	if ( m_pHeader->IsBigEndian )
	{
		m_pHeader->AssetCount = EA::Endian::big_endian( m_pHeader->AssetCount );
		m_pHeader->AssetNameBufferSize = EA::Endian::big_endian( m_pHeader->AssetNameBufferSize );
		m_pHeader->AssetReferenceBufferSize = EA::Endian::big_endian( m_pHeader->AssetReferenceBufferSize );
		m_pHeader->MaxImportsChunkSize = EA::Endian::big_endian( m_pHeader->MaxImportsChunkSize );
		m_pHeader->MaxInstanceChunkSize = EA::Endian::big_endian( m_pHeader->MaxInstanceChunkSize );
		m_pHeader->MaxRelocationChunkSize = EA::Endian::big_endian( m_pHeader->MaxRelocationChunkSize );
		m_pHeader->ReferencedManifestNameBufferSize = EA::Endian::big_endian( m_pHeader->ReferencedManifestNameBufferSize );
		m_pHeader->SourceFileNameBufferSize = EA::Endian::big_endian( m_pHeader->SourceFileNameBufferSize );
		m_pHeader->StreamChecksum = EA::Endian::big_endian( m_pHeader->StreamChecksum );
		m_pHeader->AllTypesHash = EA::Endian::big_endian( m_pHeader->AllTypesHash );
		m_pHeader->TotalInstanceDataSize = EA::Endian::big_endian( m_pHeader->TotalInstanceDataSize );
	}

	unsigned __int64 size = sizeof( AssetStream::ManifestHeader ) + (unsigned __int64)m_pHeader->AssetCount * sizeof( AssetStream::AssetEntry );
	size += m_pHeader->AssetReferenceBufferSize;
	size += m_pHeader->ReferencedManifestNameBufferSize;
	size += m_pHeader->AssetNameBufferSize;
	size += m_pHeader->SourceFileNameBufferSize;
	if ( size > (unsigned __int64)fileSize )
	{
		Free();
		m_pHeader = NULL;
		throw gcnew ArgumentException( "Can't read manifest. Incomplete file." );
	}

	m_Assets = gcnew array<Asset ^>( m_pHeader->AssetCount );
	AssetStream::AssetEntry *pAssetEntries = (AssetStream::AssetEntry *)pCurrent;
	pCurrent += m_pHeader->AssetCount * sizeof( AssetStream::AssetEntry );
	char *pAssetReferences = pCurrent;
	pCurrent += m_pHeader->AssetReferenceBufferSize;
	char *pReferencedManifestName = pCurrent;
	pCurrent += m_pHeader->ReferencedManifestNameBufferSize;

	List<ReferencedManifest ^> ^referencedManifests = gcnew List<ReferencedManifest ^>();
	while ( pReferencedManifestName < pCurrent )
	{
		bool isPatch = *pReferencedManifestName == 2;
		pReferencedManifestName++;
		String ^path = gcnew String( pReferencedManifestName );
		referencedManifests->Add( gcnew ReferencedManifest( path, isPatch ) );
		pReferencedManifestName += path->Length + 1;
	}
	m_ReferencedManifests = referencedManifests->ToArray();

	char *pAssetNames = pCurrent;
	pCurrent += m_pHeader->AssetNameBufferSize;
	char *pSourceFileNames = pCurrent;

	AssetStream::AssetEntry *pAssetEntry = pAssetEntries;
	int linkedInstanceOffset = 8;
	int linkedRelocationOffset = 8;
	int linkedImportsOffset = 8;
	for ( unsigned int assetIndex = 0; assetIndex < AssetCount; assetIndex++, pAssetEntry++ )
	{
		if ( m_pHeader->IsBigEndian )
		{
			pAssetEntry->AssetReferenceCount = EA::Endian::big_endian( pAssetEntry->AssetReferenceCount );
			pAssetEntry->AssetReferenceOffset = EA::Endian::big_endian( pAssetEntry->AssetReferenceOffset );
			pAssetEntry->Id.TypeId = EA::Endian::big_endian( pAssetEntry->Id.TypeId );
			pAssetEntry->Id.InstanceId = EA::Endian::big_endian( pAssetEntry->Id.InstanceId );
			pAssetEntry->ImportsDataSize = EA::Endian::big_endian( pAssetEntry->ImportsDataSize );
			pAssetEntry->InstanceDataSize = EA::Endian::big_endian( pAssetEntry->InstanceDataSize );
			pAssetEntry->InstanceHash = EA::Endian::big_endian( pAssetEntry->InstanceHash );
			pAssetEntry->NameOffset = EA::Endian::big_endian( pAssetEntry->NameOffset );
			pAssetEntry->RelocationDataSize = EA::Endian::big_endian( pAssetEntry->RelocationDataSize );
			pAssetEntry->SourceFileNameOffset = EA::Endian::big_endian( pAssetEntry->SourceFileNameOffset );
			pAssetEntry->TypeHash = EA::Endian::big_endian( pAssetEntry->TypeHash );
			pAssetEntry->Tokenized = EA::Endian::big_endian( pAssetEntry->Tokenized );
		}

		array<ReferenceHandle ^> ^externalReferences = gcnew array<ReferenceHandle ^>( pAssetEntry->AssetReferenceCount );
		AssetStream::AssetId *pAssetId = (AssetStream::AssetId *)( pAssetReferences + pAssetEntry->AssetReferenceOffset );
		for ( unsigned int referenceIndex = 0; referenceIndex < pAssetEntry->AssetReferenceCount; referenceIndex++, pAssetId++ )
		{
			if ( m_pHeader->IsBigEndian )
			{
				pAssetId->TypeId = EA::Endian::big_endian( pAssetId->TypeId );
				pAssetId->InstanceId = EA::Endian::big_endian( pAssetId->InstanceId );
			}
			externalReferences[referenceIndex] = gcnew ReferenceHandle();
			externalReferences[referenceIndex]->TypeId = pAssetId->TypeId;
			externalReferences[referenceIndex]->InstanceId = pAssetId->InstanceId;
			externalReferences[referenceIndex]->TypeName = StringFromHash( pAssetId->TypeId );
			externalReferences[referenceIndex]->InstanceName = StringFromHash( pAssetId->InstanceId );
			externalReferences[referenceIndex]->QualifiedName = String::Format( "{0}:{1}", externalReferences[referenceIndex]->TypeName, externalReferences[referenceIndex]->InstanceName );
		}

		m_Assets[assetIndex] = gcnew Asset( assetIndex, basePath, pAssetEntry, pAssetNames + pAssetEntry->NameOffset,
			pSourceFileNames + pAssetEntry->SourceFileNameOffset, externalReferences, this, linkedInstanceOffset,
			linkedRelocationOffset, linkedImportsOffset );
		if ( validateAssets )
			m_Assets[assetIndex]->Update();
		linkedInstanceOffset += pAssetEntry->InstanceDataSize;
		linkedRelocationOffset += pAssetEntry->RelocationDataSize;
		linkedImportsOffset += pAssetEntry->ImportsDataSize;
	}

	List<String ^> ^searchPaths = gcnew List<String ^>();
	searchPaths->Add( Path::GetDirectoryName( fileName ) );
	if ( patchSearchPaths != nullptr )
	{
		for each ( String ^searchPath in patchSearchPaths )
		{
			searchPaths->Add( searchPath );
		}
	}

	Manifest ^patchManifest = nullptr;
	for each ( ReferencedManifest ^referencedManifest in m_ReferencedManifests )
	{
		if ( referencedManifest->IsPatch )
		{
			for each ( String ^searchPath in searchPaths )
			{
				String ^patchPath = Path::Combine( searchPath, referencedManifest->Path );
				if ( File::Exists( patchPath ) )
				{
					patchManifest = gcnew Manifest();
					patchManifest->Load( patchPath, patchSearchPaths );
					break;
				}
			}
			if ( patchManifest == nullptr )
				throw gcnew ArgumentException( String::Format( "Base patch manifest {0} does not exist.", referencedManifest->Path ) );
		}
	}

	if ( patchManifest != nullptr )
	{
		IDictionary<AssetHandle ^, Asset ^> ^patchAssets = gcnew SortedDictionary<AssetHandle ^, Asset ^>();
		for each ( Asset ^patchAsset in patchManifest->m_Assets )
		{
			patchAssets->Add( gcnew AssetHandle( patchAsset->TypeId, patchAsset->InstanceId ), patchAsset );
		}
		for ( int assetIndex = 0; assetIndex < m_Assets->Length; assetIndex++ )
		{
			Asset ^asset = m_Assets[assetIndex];
			if ( asset->InstanceDataSize == 0 && asset->RelocationDataSize == 0 && asset->ImportsDataSize == 0 )
			{
				Asset ^baseAsset = nullptr;
				if ( patchAssets->TryGetValue( gcnew AssetHandle( asset->TypeId, asset->InstanceId ), baseAsset ) )
					m_Assets[assetIndex] = baseAsset;
			}
		}
		m_PatchManifest = patchManifest;
	}
	return true;
}

void Manifest::LoadStringHashes( String ^basePath )
{
	m_StringHashes->Clear();

	String ^fileName = String::Empty;
	while ( basePath && basePath->Length > 3 )
	{
		String ^candidate = Path::Combine( basePath, "StringHashes.xml" );
		if ( File::Exists( candidate ) )
		{
			fileName = candidate;
			break;
		}
		basePath = Path::GetDirectoryName( basePath );
	}
	if ( fileName == String::Empty || !File::Exists( fileName ) )
		return;

	XmlReader ^reader = XmlReader::Create( fileName );
	try
	{
		while ( reader->Read() )
		{
			if ( reader->Name != "StringAndHash" )
				continue;
			unsigned int hash = Convert::ToUInt32( reader->GetAttribute( "Hash" ) );
			String ^text = reader->GetAttribute( "Text" );
			if ( !m_StringHashes->ContainsKey( hash ) )
				m_StringHashes->Add( hash, text );
		}
	}
	catch ( XmlException ^ )
	{
		m_StringHashes->Clear();
	}
	reader->Close();
}

int Manifest::GetBaseStreamPosition( AssetEntry ^assetEntry )
{
	for ( int assetIndex = 0; assetIndex < m_Assets->Length; assetIndex++ )
	{
		Asset ^asset = m_Assets[assetIndex];
		if ( IsEquivalent( assetEntry, asset ) )
			return assetIndex;
	}
	return -1;
}

bool Manifest::IsEquivalent( AssetEntry ^assetEntry, Asset ^asset )
{
	return assetEntry->InstanceId == asset->InstanceId && assetEntry->InstanceHash == asset->InstanceHash &&
		assetEntry->TypeId == asset->TypeId && ( assetEntry->TypeHash == asset->TypeHash || asset->Tokenized );
}

bool Manifest::IsLoaded::get()
{
	return m_pBuffer != NULL;
}

Manifest ^Manifest::PatchManifest::get()
{
	return m_PatchManifest;
}

array<ReferencedManifest ^> ^Manifest::ReferencedManifests::get()
{
	return m_ReferencedManifests;
}

String ^Manifest::FileName::get()
{
	return m_FileName;
}

array<Asset ^> ^Manifest::Assets::get()
{
	return m_Assets;
}

unsigned int Manifest::AssetCount::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->AssetCount;
}

int Manifest::AssetNameBufferSize::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->AssetNameBufferSize;
}

int Manifest::ExternalReferenceBufferSize::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->AssetReferenceBufferSize;
}

int Manifest::ExternalManifestNameBufferSize::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->ReferencedManifestNameBufferSize;
}

int Manifest::SourceFileNameBufferSize::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->SourceFileNameBufferSize;
}

bool Manifest::IsLinked::get()
{
	if ( m_pHeader == NULL )
		return false;
	return m_pHeader->IsLinked;
}

bool Manifest::IsBigEndian::get()
{
	if ( m_pHeader == NULL )
		return false;
	return m_pHeader->IsBigEndian;
}

int Manifest::Version::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->Version;
}

unsigned int Manifest::StreamChecksum::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->StreamChecksum;
}

unsigned int Manifest::AllTypesHash::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->AllTypesHash;
}

unsigned int Manifest::TotalInstanceDataSize::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->TotalInstanceDataSize;
}

unsigned int Manifest::MaxImportsChunkSize::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->MaxImportsChunkSize;
}

unsigned int Manifest::MaxRelocationChunkSize::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->MaxRelocationChunkSize;
}

unsigned int Manifest::MaxInstanceChunkSize::get()
{
	if ( m_pHeader == NULL )
		return 0;
	return m_pHeader->MaxInstanceChunkSize;
}

String ^Manifest::StringFromHash( unsigned int hash )
{
	String ^text = nullptr;
	if ( m_StringHashes->TryGetValue( hash, text ) )
		return text;
	return hash.ToString( "x8" );
}

}
}
