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
	: m_TypeId( assetEntry->Id.TypeId )
	, m_InstanceId( assetEntry->Id.InstanceId )
	, m_TypeHash( assetEntry->TypeHash )
	, m_InstanceHash( assetEntry->InstanceHash )
	, m_ImportsDataSize( assetEntry->ImportsDataSize )
	, m_InstanceDataSize( assetEntry->InstanceDataSize )
	, m_RelocationDataSize( assetEntry->RelocationDataSize )
	, m_Tokenized( assetEntry->Tokenized )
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
	m_Id = m_QualifiedName->Split( L':' );
	m_Index = index;
	m_BasePath = basePath;
}

String ^Asset::GetPath( String ^directory )
{
	return Path::Combine( m_BasePath, directory, String::Format( "{0:x8}.{1:x8}.{2:x8}.{3:x8}", m_TypeId, m_TypeHash, m_InstanceId, m_InstanceHash ) );
}

void Asset::Delete()
{
	if ( File::Exists( FileBasePath + ".asset" ) )
		File::Delete( FileBasePath + ".asset" );
	Update();
}

void Asset::Update()
{
	if ( !File::Exists( FileBasePath + ".asset" ) )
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
	return GetPath( "assets" );
}

String ^Asset::CdataPath::get()
{
	return GetPath( "cdata" ) + ".cdata";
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
	return m_InstanceDataSize;
}

int Asset::ImportsDataSize::get()
{
	return m_ImportsDataSize;
}

int Asset::RelocationDataSize::get()
{
	return m_RelocationDataSize;
}

unsigned int Asset::TypeId::get()
{
	return m_TypeId;
}

unsigned int Asset::TypeHash::get()
{
	return m_TypeHash;
}

unsigned int Asset::InstanceId::get()
{
	return m_InstanceId;
}

unsigned int Asset::InstanceHash::get()
{
	return m_InstanceHash;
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
	return m_Tokenized != 0;
}

Manifest ^Asset::SourceManifest::get()
{
	return m_SourceManifest;
}

}
}
