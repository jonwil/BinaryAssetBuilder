using System;
using System.IO;
using BinaryAssetBuilder.Utility;
using EALA.Hash;

namespace AssetResolver
{
	// Collects the assets and references of a manifest and writes it in the form of the current game.
	class ManifestWriter
	{
		private readonly bool _bigEndian;

		private readonly MemoryStream _entries = new MemoryStream();

		private readonly MemoryStream _checksumData = new MemoryStream();

		private readonly BinaryWriter _checksumWriter;

		private readonly UInt32Buffer _assetReferences = new UInt32Buffer();

		private readonly ReferencedFileBuffer _manifestReferences = new ReferencedFileBuffer();

		private readonly NameBuffer _names = new NameBuffer();

		private readonly NameBuffer _sourceFiles = new NameBuffer();

		private readonly ManifestHeader _header = new ManifestHeader();

		public ManifestWriter(bool bigEndian)
		{
			_bigEndian = bigEndian;
			_checksumWriter = new BinaryWriter(_checksumData);
		}

		// An asset without data is one of the patched stream's, where the game finds it.
		public void AddAsset(Asset asset, bool hasData)
		{
			AssetEntry entry = new AssetEntry();
			entry.TypeId = asset.TypeId;
			entry.InstanceId = asset.InstanceId;
			entry.TypeHash = asset.TypeHash;
			entry.InstanceHash = asset.InstanceHash;
			entry.AssetReferenceOffset = _assetReferences.Length;
			entry.AssetReferenceCount = asset.ExternalReferences.Length;
			entry.NameOffset = _names.AddName(asset.TypeName + ":" + asset.InstanceName);
			entry.SourceFileNameOffset = _sourceFiles.AddName(asset.Source);
			entry.Tokenized = asset.Tokenized ? 1u : 0u;
			if (hasData)
			{
				entry.InstanceDataSize = asset.InstanceDataSize;
				entry.RelocationDataSize = asset.RelocationDataSize;
				entry.ImportsDataSize = asset.ImportsDataSize;
			}
			foreach (ReferenceHandle reference in asset.ExternalReferences)
			{
				_assetReferences.AddValue(reference.TypeId);
				_assetReferences.AddValue(reference.InstanceId);
			}
			entry.SaveToStream(_entries, _bigEndian);

			_checksumWriter.Write(asset.TypeId);
			_checksumWriter.Write(asset.TypeHash);
			_checksumWriter.Write(asset.InstanceId);
			_checksumWriter.Write(asset.InstanceHash);
			_checksumWriter.Write(asset.ExternalReferences.Length);

			// These cover the assets without data too, as in the streams of BinaryAssetBuilder.
			_header.AssetCount++;
			_header.TotalInstanceDataSize += (uint)asset.InstanceDataSize;
			_header.MaxInstanceChunkSize = Math.Max(_header.MaxInstanceChunkSize, (uint)asset.InstanceDataSize);
			_header.MaxRelocationChunkSize = Math.Max(_header.MaxRelocationChunkSize, (uint)asset.RelocationDataSize);
			_header.MaxImportsChunkSize = Math.Max(_header.MaxImportsChunkSize, (uint)asset.ImportsDataSize);
		}

		public void AddManifest(string name, bool isPatch)
		{
			_manifestReferences.AddReference(name, isPatch);
		}

		// Returns the checksum, which the data files of the stream start with.
		public uint Save(string file, uint allTypesHash, bool isLinked)
		{
			_header.StreamChecksum = FastHash.GetHashCode(_checksumData.ToArray());
			_header.AllTypesHash = allTypesHash;
			_header.IsLinked = isLinked;
			_header.AssetReferenceBufferSize = (uint)_assetReferences.Length;
			_header.ReferencedManifestNameBufferSize = (uint)_manifestReferences.Length;
			_header.AssetNameBufferSize = (uint)_names.Length;
			_header.SourceFileNameBufferSize = (uint)_sourceFiles.Length;
			using (FileStream output = File.Create(file))
			{
				_header.SaveToStream(output, _bigEndian);
				output.Write(_entries.GetBuffer(), 0, (int)_entries.Length);
				_assetReferences.SaveToStream(output, _bigEndian);
				_manifestReferences.SaveToStream(output);
				_names.SaveToStream(output);
				_sourceFiles.SaveToStream(output);
			}
			return _header.StreamChecksum;
		}
	}
}
