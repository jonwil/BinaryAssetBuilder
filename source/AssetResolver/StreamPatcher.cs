using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using BinaryAssetBuilder;
using BinaryAssetBuilder.Utility;

namespace AssetResolver
{
	// Makes a stream a patch of the WorldBuilder's, with assets of that ahead of its own.
	// A stream for another level of detail is a patch of that one and gets the same assets.
	class StreamPatcher
	{
		private static readonly string[] _dataExtensions = { ".bin", ".relo", ".imp" };

		private readonly string _path;

		private readonly Manifest _manifest;

		// The path is that of the stream's files without the extension.
		public StreamPatcher(string path, Manifest manifest)
		{
			_path = path;
			_manifest = manifest;
		}

		// The files take their places when all streams are done.
		public void Patch(List<Asset> added, string patched, bool keepOld, FileReplacer replacer)
		{
			HashSet<Asset> patchedAssets = new HashSet<Asset>();
			if (_manifest.PatchManifest != null)
			{
				patchedAssets.UnionWith(_manifest.PatchManifest.Assets);
			}
			ManifestWriter writer = new ManifestWriter(_manifest.IsBigEndian);
			foreach (Asset asset in added)
			{
				writer.AddAsset(asset, false);
			}
			foreach (Asset asset in _manifest.Assets)
			{
				writer.AddAsset(asset, !patchedAssets.Contains(asset));
			}
			writer.AddManifest(patched, true);
			foreach (ReferencedManifest reference in _manifest.ReferencedManifests)
			{
				string name = Path.GetFileName(reference.Path);
				if (!name.Equals(patched, StringComparison.OrdinalIgnoreCase) && !name.Equals(GameStreams.WorldBuilder, StringComparison.OrdinalIgnoreCase))
				{
					writer.AddManifest(name, false);
				}
			}
			uint checksum = writer.Save(replacer.Add(_path + ".manifest"), _manifest.AllTypesHash, _manifest.IsLinked);

			List<string> extensions = new List<string>();
			extensions.Add(".manifest");
			if (_manifest.IsLinked)
			{
				foreach (string extension in _dataExtensions)
				{
					extensions.Add(extension);
					CopyData(extension, checksum, replacer);
				}
			}

			Console.WriteLine("Replacing the files of {0}", _path);
			if (keepOld)
			{
				foreach (string extension in extensions)
				{
					File.Copy(_path + extension, _path + "_old" + extension, true);
				}
			}
		}

		// Only the manifest's checksum changes in a data file.
		private void CopyData(string extension, uint checksum, FileReplacer replacer)
		{
			byte[] data = File.ReadAllBytes(_path + extension);
			int headerSize = ManifestFormat.Current.LinkedHeaderSize;
			if (data.Length < headerSize)
			{
				throw new InvalidDataException(string.Format("{0} is not a stream's data.", _path + extension));
			}
			Span<byte> field = data.AsSpan(headerSize - 4, 4);
			if (_manifest.IsBigEndian)
			{
				BinaryPrimitives.WriteUInt32BigEndian(field, checksum);
			}
			else
			{
				BinaryPrimitives.WriteUInt32LittleEndian(field, checksum);
			}
			File.WriteAllBytes(replacer.Add(_path + extension), data);
		}
	}
}
