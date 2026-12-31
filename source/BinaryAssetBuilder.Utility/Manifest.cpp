#include "Stdafx.h"
#include "Manifest.h"
#include "AssetHandle.h"
#include "Endian.h"
#include "../FileName.h"
#include <msclr/auto_handle.h>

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
	try
	{
		return ReadManifest( fileName, patchSearchPaths, validateAssets, gcnew List<String ^>() );
	}
	catch ( Exception ^ )
	{
		Free();
		throw;
	}
}

bool Manifest::ReadManifest( String ^fileName, array<String ^> ^patchSearchPaths, bool validateAssets, List<String ^> ^ancestors )
{
	m_FileName = Path::GetFullPath( fileName );
	for each ( String ^ancestor in ancestors )
	{
		if ( String::Equals( ancestor, m_FileName, StringComparison::OrdinalIgnoreCase ) )
			throw gcnew ArgumentException( "Circular patch manifest reference." );
	}

	pin_ptr<const wchar_t> nativeFileName = PtrToStringChars( GetExtendedPath( m_FileName ) );
	FILE *file = _wfopen( nativeFileName, L"rb" );
	if ( file == NULL )
		return false;
	fseek( file, 0, SEEK_END );
	long fileSize = ftell( file );
	fseek( file, 0, SEEK_SET );
	size_t bytesRead;
	try
	{
		m_pBuffer = new char[fileSize];
		bytesRead = fread( m_pBuffer, 1, fileSize, file );
	}
	finally
	{
		fclose( file );
	}
	if ( bytesRead != (size_t)fileSize )
	{
		Free();
		throw gcnew IOException( "Can't read manifest. Incomplete file." );
	}

	m_pHeader = new AssetStream::ManifestHeader();
	int headerSize = AssetStream::ReadManifestHeader( m_pBuffer, fileSize, *m_pHeader );
	if ( headerSize == 0 )
	{
		Free();
		throw gcnew ArgumentException( "Can't read manifest. Incomplete file header." );
	}
	ManifestFormat ^format = ManifestFormat::FromVersion( m_pHeader->Version );
	if ( format == nullptr )
	{
		Free();
		throw gcnew ArgumentException( "Can't read manifest. Unsupported file version." );
	}
	int entrySize = format->HasTokenized ? sizeof( AssetStream::AssetEntry ) : offsetof( AssetStream::AssetEntry, Tokenized );

	String ^basePath = Path::Combine( Path::GetDirectoryName( m_FileName ), Path::GetFileNameWithoutExtension( m_FileName ) );
	char *pCurrent = m_pBuffer + headerSize;

	unsigned __int64 size = headerSize + (unsigned __int64)m_pHeader->AssetCount * entrySize;
	size += m_pHeader->AssetReferenceBufferSize;
	size += m_pHeader->ReferencedManifestNameBufferSize;
	size += m_pHeader->AssetNameBufferSize;
	size += m_pHeader->SourceFileNameBufferSize;
	if ( size > (unsigned __int64)fileSize )
	{
		Free();
		throw gcnew ArgumentException( "Can't read manifest. Incomplete file." );
	}

	m_Assets = gcnew array<Asset ^>( m_pHeader->AssetCount );
	char *pAssetEntries = pCurrent;
	pCurrent += m_pHeader->AssetCount * entrySize;
	char *pAssetReferences = pCurrent;
	pCurrent += m_pHeader->AssetReferenceBufferSize;
	char *pReferencedManifestName = pCurrent;
	pCurrent += m_pHeader->ReferencedManifestNameBufferSize;

	List<ReferencedManifest ^> ^referencedManifests = gcnew List<ReferencedManifest ^>();
	while ( pReferencedManifestName < pCurrent )
	{
		bool isPatch = *pReferencedManifestName == 2;
		pReferencedManifestName++;
		char *end = (char *)memchr( pReferencedManifestName, 0, pCurrent - pReferencedManifestName );
		if ( !end )
		{
			Free();
			throw gcnew ArgumentException( "Can't read manifest. Incomplete reference path." );
		}
		String ^path = gcnew String( pReferencedManifestName );
		referencedManifests->Add( gcnew ReferencedManifest( path, isPatch ) );
		pReferencedManifestName = end + 1;
	}
	m_ReferencedManifests = referencedManifests->ToArray();

	char *pAssetNames = pCurrent;
	pCurrent += m_pHeader->AssetNameBufferSize;
	char *pSourceFileNames = pCurrent;

	AssetStream::AssetEntry assetEntry = AssetStream::AssetEntry();
	AssetStream::AssetEntry *pAssetEntry = &assetEntry;
	int linkedInstanceOffset = format->LinkedHeaderSize;
	int linkedRelocationOffset = format->LinkedHeaderSize;
	int linkedImportsOffset = format->LinkedHeaderSize;
	m_Positions = gcnew Dictionary<unsigned __int64, int>( m_pHeader->AssetCount );
	for ( unsigned int assetIndex = 0; assetIndex < AssetCount; assetIndex++ )
	{
		memcpy( pAssetEntry, pAssetEntries + assetIndex * entrySize, entrySize );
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

		if ( (unsigned __int64)pAssetEntry->AssetReferenceOffset +
			 (unsigned __int64)pAssetEntry->AssetReferenceCount * sizeof( AssetStream::AssetId ) > m_pHeader->AssetReferenceBufferSize ||
			 pAssetEntry->NameOffset >= m_pHeader->AssetNameBufferSize ||
			 !memchr( pAssetNames + pAssetEntry->NameOffset, 0, m_pHeader->AssetNameBufferSize - pAssetEntry->NameOffset ) ||
			 pAssetEntry->SourceFileNameOffset >= m_pHeader->SourceFileNameBufferSize ||
			 !memchr( pSourceFileNames + pAssetEntry->SourceFileNameOffset, 0, m_pHeader->SourceFileNameBufferSize - pAssetEntry->SourceFileNameOffset ) )
		{
			Free();
			throw gcnew ArgumentException( "Can't read manifest. Invalid asset entry." );
		}

		array<ReferenceHandle ^> ^externalReferences = gcnew array<ReferenceHandle ^>( pAssetEntry->AssetReferenceCount );
		AssetStream::AssetId *pAssetId = (AssetStream::AssetId *)( pAssetReferences + pAssetEntry->AssetReferenceOffset );
		for ( unsigned int referenceIndex = 0; referenceIndex < pAssetEntry->AssetReferenceCount; referenceIndex++, pAssetId++ )
		{
			AssetStream::AssetId id = *pAssetId;
			if ( m_pHeader->IsBigEndian )
			{
				id.TypeId = EA::Endian::big_endian( id.TypeId );
				id.InstanceId = EA::Endian::big_endian( id.InstanceId );
			}
			externalReferences[referenceIndex] = gcnew ReferenceHandle();
			externalReferences[referenceIndex]->TypeId = id.TypeId;
			externalReferences[referenceIndex]->InstanceId = id.InstanceId;
			externalReferences[referenceIndex]->TypeName = StringFromHash( id.TypeId );
			externalReferences[referenceIndex]->InstanceName = StringFromHash( id.InstanceId );
			externalReferences[referenceIndex]->QualifiedName = String::Format( "{0}:{1}", externalReferences[referenceIndex]->TypeName, externalReferences[referenceIndex]->InstanceName );
		}

		m_Assets[assetIndex] = gcnew Asset( assetIndex, basePath, pAssetEntry, pAssetNames + pAssetEntry->NameOffset,
			pSourceFileNames + pAssetEntry->SourceFileNameOffset, externalReferences, this, linkedInstanceOffset,
			linkedRelocationOffset, linkedImportsOffset );
		if ( validateAssets )
			m_Assets[assetIndex]->Update();
		unsigned __int64 key = (unsigned __int64)pAssetEntry->Id.TypeId << 32 | pAssetEntry->Id.InstanceId;
		if ( !m_Positions->ContainsKey( key ) )
			m_Positions->Add( key, assetIndex );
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
			patchManifest = nullptr;
			for each ( String ^searchPath in searchPaths )
			{
				String ^patchPath = Path::Combine( searchPath, referencedManifest->Path );
				if ( File::Exists( patchPath ) )
				{
					patchManifest = gcnew Manifest();
					ancestors->Add( m_FileName );
					if ( !patchManifest->ReadManifest( patchPath, patchSearchPaths, validateAssets, ancestors ) )
						throw gcnew ArgumentException( "Can't read base patch manifest." );
					ancestors->RemoveAt( ancestors->Count - 1 );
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
	m_StringHashes = gcnew SortedDictionary<unsigned int, String ^>();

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
	if ( fileName == String::Empty )
		return;

	try
	{
		// Given a name, the reader would take it for an address and replace %20 in it.
		msclr::auto_handle<FileStream> file( gcnew FileStream( fileName, FileMode::Open, FileAccess::Read, FileShare::Read ) );
		XmlReader ^reader = XmlReader::Create( file.get() );
		while ( reader->Read() )
		{
			if ( reader->Name != "StringAndHash" )
				continue;
			unsigned int hash = Convert::ToUInt32( reader->GetAttribute( "Hash" ) );
			String ^text = reader->GetAttribute( "Text" );
			if ( text != nullptr && !m_StringHashes->ContainsKey( hash ) )
				m_StringHashes->Add( hash, text );
		}
	}
	catch ( SystemException ^ )
	{
		// The file is damaged or cannot be read. The hashes are shown instead.
		m_StringHashes->Clear();
	}
}

int Manifest::GetBaseStreamPosition( AssetEntry ^assetEntry )
{
	int first;
	if ( !m_Positions->TryGetValue( (unsigned __int64)assetEntry->TypeId << 32 | assetEntry->InstanceId, first ) )
		return -1;
	for ( int assetIndex = first; assetIndex < m_Assets->Length; assetIndex++ )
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
	// The file is large and few need it, so it is not read with the manifest.
	if ( m_StringHashes == nullptr && m_FileName != nullptr )
		LoadStringHashes( Path::Combine( Path::GetDirectoryName( m_FileName ), Path::GetFileNameWithoutExtension( m_FileName ) ) );
	String ^text = nullptr;
	if ( m_StringHashes != nullptr && m_StringHashes->TryGetValue( hash, text ) )
		return text;
	return hash.ToString( "x8" );
}

}
}
