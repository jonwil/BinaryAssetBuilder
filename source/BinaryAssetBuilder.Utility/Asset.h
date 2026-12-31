#pragma once

#include "AssetStream.h"
#include "ReferenceHandle.h"

namespace BinaryAssetBuilder
{
namespace Utility
{

ref class Manifest;

// One asset of a loaded manifest.
public ref class Asset
{
private:
	// Assets can outlive the manifest buffer after a reload.
	unsigned int m_TypeId;
	unsigned int m_InstanceId;
	unsigned int m_TypeHash;
	unsigned int m_InstanceHash;
	unsigned int m_ImportsDataSize;
	unsigned int m_InstanceDataSize;
	unsigned int m_RelocationDataSize;
	unsigned int m_Tokenized;
	array<ReferenceHandle ^> ^m_ExternalReferences;
	array<System::String ^> ^m_Id;
	System::String ^m_QualifiedName;
	bool m_HasErrors;
	System::String ^m_Message;
	System::String ^m_Source;
	System::String ^m_BasePath;
	int m_Index;
	int m_LinkedInstanceOffset;
	int m_LinkedRelocationOffset;
	int m_LinkedImportsOffset;
	Manifest ^m_SourceManifest;

public:
	Asset( int index, System::String ^basePath, const AssetStream::AssetEntry *assetEntry, char *assetName, char *assetSource,
		array<ReferenceHandle ^> ^externalReferences, Manifest ^sourceManifest, int linkedInstanceOffset,
		int linkedRelocationOffset, int linkedImportsOffset );

private:
	// Made when they are asked for, as most of the assets of a big stream are never looked up.
	System::String ^GetPath( System::String ^directory );

public:
	void Delete();
	void Update();

	property array<ReferenceHandle ^> ^ExternalReferences
	{
		array<ReferenceHandle ^> ^get();
	}

	property System::String ^FileBasePath
	{
		System::String ^get();
	}

	property System::String ^CdataPath
	{
		System::String ^get();
	}

	property bool HasErrors
	{
		bool get();
	}

	property System::String ^Source
	{
		System::String ^get();
	}

	property System::String ^Message
	{
		System::String ^get();
	}

	property System::String ^QualifiedName
	{
		System::String ^get();
	}

	property System::String ^InstanceName
	{
		System::String ^get();
	}

	property System::String ^TypeName
	{
		System::String ^get();
	}

	property int Index
	{
		int get();
	}

	property int InstanceDataSize
	{
		int get();
	}

	property int ImportsDataSize
	{
		int get();
	}

	property int RelocationDataSize
	{
		int get();
	}

	property unsigned int TypeId
	{
		unsigned int get();
	}

	property unsigned int TypeHash
	{
		unsigned int get();
	}

	property unsigned int InstanceId
	{
		unsigned int get();
	}

	property unsigned int InstanceHash
	{
		unsigned int get();
	}

	property int LinkedInstanceOffset
	{
		int get();
	}

	property int LinkedRelocationOffset
	{
		int get();
	}

	property int LinkedImportsOffset
	{
		int get();
	}

	property bool Tokenized
	{
		bool get();
	}

	property Manifest ^SourceManifest
	{
		Manifest ^get();
	}
};

}
}
