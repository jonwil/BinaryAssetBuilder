#pragma once

namespace AssetStream
{

struct AssetId
{
	unsigned int TypeId;
	unsigned int InstanceId;

	AssetId()
	{
	}
};

// The header of one .asset file; the instance, relocation and imports data follow it.
struct AssetHeader
{
	AssetId Id;
	unsigned int TypeHash;
	unsigned int InstanceHash;
	unsigned int InstanceDataSize;
	unsigned int RelocationDataSize;
	unsigned int ImportsDataSize;
	unsigned int Unknown1C;
};

// The header of a .manifest file. The asset entries, the asset references, the referenced
// manifest names, the asset names and the source file names follow it in that order.
// Before version 7 there is no Header, and Version comes after IsLinked.
struct ManifestHeader
{
	unsigned int Header;
	unsigned short Version;
	bool IsBigEndian;
	bool IsLinked;
	unsigned int StreamChecksum;
	unsigned int AllTypesHash;
	unsigned int AssetCount;
	unsigned int TotalInstanceDataSize;
	unsigned int MaxInstanceChunkSize;
	unsigned int MaxRelocationChunkSize;
	unsigned int MaxImportsChunkSize;
	unsigned int AssetReferenceBufferSize;
	unsigned int ReferencedManifestNameBufferSize;
	unsigned int AssetNameBufferSize;
	unsigned int SourceFileNameBufferSize;
};

// One asset of a manifest. Tokenized is there from version 6 on.
struct AssetEntry
{
	AssetId Id;
	unsigned int TypeHash;
	unsigned int InstanceHash;
	unsigned int AssetReferenceOffset;
	unsigned int AssetReferenceCount;
	unsigned int NameOffset;
	unsigned int SourceFileNameOffset;
	unsigned int InstanceDataSize;
	unsigned int RelocationDataSize;
	unsigned int ImportsDataSize;
	unsigned int Tokenized;
};

}
