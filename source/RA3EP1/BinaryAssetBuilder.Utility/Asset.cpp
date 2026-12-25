#include "Stdafx.h"
#include "Asset.h"
#include "Manifest.h"

using namespace System;
using namespace System::IO;
using namespace System::Runtime::InteropServices;

namespace BinaryAssetBuilder
{
namespace Utility
{

Asset::Asset( int index, String ^basePath, const AssetStream::AssetEntry *assetEntry, char *assetName, char *assetSource,
	array<ReferenceHandle ^> ^externalReferences, Manifest ^sourceManifest, int linkedInstanceOffset,
	int linkedRelocationOffset, int linkedImportsOffset )
	: m_AssetEntry( assetEntry )
	, m_ExternalReferences( externalReferences )
	, m_HasErrors( false )
	, m_Message( "" )
	, m_Source( gcnew String( assetSource ) )
	, m_LinkedInstanceOffset( linkedInstanceOffset )
	, m_LinkedRelocationOffset( linkedRelocationOffset )
	, m_LinkedImportsOffset( linkedImportsOffset )
	, m_SourceManifest( sourceManifest )
{
	IntPtr name( assetName );
	m_QualifiedName = Marshal::PtrToStringAnsi( name );
	m_Id = m_QualifiedName->Split( ':' );
	m_Index = index;

	String ^fileName = String::Format( "{0:x8}.{1:x8}.{2:x8}.{3:x8}", m_AssetEntry->Id.TypeId, m_AssetEntry->TypeHash,
		m_AssetEntry->Id.InstanceId, m_AssetEntry->InstanceHash );
	m_FileBasePath = Path::Combine( Path::Combine( basePath, "assets" ), fileName );
	m_CdataPath = Path::Combine( Path::Combine( basePath, "cdata" ), fileName + ".cdata" );
}

void Asset::Delete()
{
	if ( File::Exists( m_FileBasePath + ".asset" ) )
		File::Delete( m_FileBasePath + ".asset" );
	Update();
}

void Asset::Update()
{
	if ( !File::Exists( m_FileBasePath + ".asset" ) )
	{
		m_HasErrors |= true;
		m_Message += "Asset file missing. ";
	}
}

array<ReferenceHandle ^> ^Asset::ExternalReferences::get()
{
	return m_ExternalReferences;
}

String ^Asset::FileBasePath::get()
{
	return m_FileBasePath;
}

String ^Asset::CdataPath::get()
{
	return m_CdataPath;
}

bool Asset::HasErrors::get()
{
	return m_HasErrors;
}

String ^Asset::Source::get()
{
	return m_Source;
}

String ^Asset::Message::get()
{
	return m_Message;
}

String ^Asset::QualifiedName::get()
{
	return m_QualifiedName;
}

String ^Asset::InstanceName::get()
{
	return m_Id[1];
}

String ^Asset::TypeName::get()
{
	return m_Id[0];
}

int Asset::Index::get()
{
	return m_Index;
}

int Asset::InstanceDataSize::get()
{
	return m_AssetEntry->InstanceDataSize;
}

int Asset::ImportsDataSize::get()
{
	return m_AssetEntry->ImportsDataSize;
}

int Asset::RelocationDataSize::get()
{
	return m_AssetEntry->RelocationDataSize;
}

unsigned int Asset::TypeId::get()
{
	return m_AssetEntry->Id.TypeId;
}

unsigned int Asset::TypeHash::get()
{
	return m_AssetEntry->TypeHash;
}

unsigned int Asset::InstanceId::get()
{
	return m_AssetEntry->Id.InstanceId;
}

unsigned int Asset::InstanceHash::get()
{
	return m_AssetEntry->InstanceHash;
}

int Asset::LinkedInstanceOffset::get()
{
	return m_LinkedInstanceOffset;
}

int Asset::LinkedRelocationOffset::get()
{
	return m_LinkedRelocationOffset;
}

int Asset::LinkedImportsOffset::get()
{
	return m_LinkedImportsOffset;
}

bool Asset::Tokenized::get()
{
	return m_AssetEntry->Tokenized != 0;
}

Manifest ^Asset::SourceManifest::get()
{
	return m_SourceManifest;
}

}
}
