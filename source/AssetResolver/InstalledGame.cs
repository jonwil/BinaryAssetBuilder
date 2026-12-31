using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using BinaryAssetBuilder.Utility;

namespace AssetResolver
{
	// Takes the manifests of the game's streams out of its .big files, for the games without a Mod SDK of their own.
	class InstalledGame
	{
		private class ManifestFile
		{
			public string Name;

			public string BigFile;

			public uint Offset;

			public int Size;
		}

		private static readonly string[] _streams = { "static", "audio", "global", "worldbuilder" };

		private readonly string _directory;

		private readonly Dictionary<string, ManifestFile> _manifests = new Dictionary<string, ManifestFile>(StringComparer.OrdinalIgnoreCase);

		// The audio stream of Red Alert 3 is older than the others. BinaryAssetBuilder wants them all to have the types of the first.
		private uint? _allTypesHash;

		public InstalledGame(string directory)
		{
			_directory = Path.GetFullPath(directory);
			foreach (string bigFile in Directory.GetFiles(_directory, "*.big", SearchOption.AllDirectories))
			{
				// Kane's Wrath comes with a copy of Tiberium Wars.
				if (!Path.GetRelativePath(_directory, bigFile).StartsWith("CNC3TW" + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase))
				{
					try
					{
						ReadIndex(bigFile);
					}
					catch (EndOfStreamException e)
					{
						// It could be the one with the newest streams, so the others are not used without it.
						throw new InvalidDataException(string.Format("{0} is damaged. Its list of files is cut off.", bigFile), e);
					}
				}
			}
			if (_manifests.Count == 0)
			{
				throw new FileNotFoundException(string.Format("No streams of a game found in {0}.", _directory));
			}
		}

		// Writes the manifests that are not in BuiltMods yet.
		public void SaveMissingManifests()
		{
			foreach (string stream in _streams)
			{
				ManifestFile newest = FindNewest(stream);
				if (newest != null)
				{
					Save(stream, newest);
				}
			}
		}

		private void ReadIndex(string bigFile)
		{
			using (FileStream file = File.OpenRead(bigFile))
			using (BinaryReader reader = new BinaryReader(file, Encoding.Latin1))
			{
				if (file.Length < 16 || !Encoding.Latin1.GetString(reader.ReadBytes(4)).StartsWith("BIG", StringComparison.Ordinal))
				{
					return;
				}
				reader.ReadUInt32();
				uint count = BinaryPrimitives.ReverseEndianness(reader.ReadUInt32());
				uint indexEnd = BinaryPrimitives.ReverseEndianness(reader.ReadUInt32());
				StringBuilder name = new StringBuilder();
				for (uint i = 0; i < count && file.Position < indexEnd; i++)
				{
					ManifestFile manifest = new ManifestFile();
					manifest.BigFile = bigFile;
					manifest.Offset = BinaryPrimitives.ReverseEndianness(reader.ReadUInt32());
					manifest.Size = (int)BinaryPrimitives.ReverseEndianness(reader.ReadUInt32());
					name.Clear();
					for (char c = reader.ReadChar(); c != 0; c = reader.ReadChar())
					{
						name.Append(c);
					}
					Match match = Regex.Match(name.ToString(), @"^data[\\/]([^\\/]+\.manifest)$", RegexOptions.IgnoreCase);
					if (match.Success)
					{
						manifest.Name = match.Groups[1].Value;
						if (manifest.Size < 0 || manifest.Offset + (long)manifest.Size > file.Length)
						{
							throw new InvalidDataException(string.Format("{0} is damaged. {1} goes beyond its end.", bigFile, manifest.Name));
						}
						// The WorldBuilder of Red Alert 3 has streams of its own under the same names. The game's patches do not belong to them.
						if (!_manifests.ContainsKey(manifest.Name) || !Path.GetFileName(bigFile).StartsWith("WB", StringComparison.OrdinalIgnoreCase))
						{
							_manifests[manifest.Name] = manifest;
						}
					}
				}
			}
		}

		// The names are those of static.manifest, static.12.manifest, static_common_9.manifest and global_english_7.manifest.
		private ManifestFile FindNewest(string stream)
		{
			ManifestFile newest = null;
			int newestPatch = -1;
			bool newestIsCommon = false;
			foreach (ManifestFile manifest in _manifests.Values)
			{
				Match match = Regex.Match(manifest.Name, "^" + stream + @"(_[a-z]{3,})?([._](\d+))?\.manifest$", RegexOptions.IgnoreCase);
				if (!match.Success)
				{
					continue;
				}
				int patch = match.Groups[3].Success ? int.Parse(match.Groups[3].Value) : 0;
				bool isCommon = match.Groups[1].Value.Equals("_common", StringComparison.OrdinalIgnoreCase);
				// The stream of a language has all the common one has and the sounds of the language.
				if (patch > newestPatch || patch == newestPatch && newestIsCommon && !isCommon)
				{
					newest = manifest;
					newestPatch = patch;
					newestIsCommon = isCommon;
				}
			}
			return newest;
		}

		private void Save(string stream, ManifestFile newest)
		{
			DirectoryInfo temporary = Directory.CreateTempSubdirectory("AssetResolver");
			try
			{
				ExtractWithBases(newest, temporary.FullName);
				Manifest manifest = Manifest.Create(Path.Combine(temporary.FullName, newest.Name), null, false);
				_allTypesHash ??= manifest.AllTypesHash;
				string output = Path.Combine("BuiltMods", new GameStreams(manifest.Version).Folder, stream + ".manifest");
				if (File.Exists(output))
				{
					return;
				}
				// A patch and its bases become one manifest.
				ManifestFormat.Current = ManifestFormat.FromVersion(manifest.Version);
				ManifestWriter writer = new ManifestWriter(manifest.IsBigEndian);
				foreach (Asset asset in manifest.Assets)
				{
					writer.AddAsset(asset, true);
				}
				foreach (ReferencedManifest reference in manifest.ReferencedManifests)
				{
					if (!reference.IsPatch)
					{
						writer.AddManifest(reference.Path, false);
					}
				}
				Directory.CreateDirectory(Path.GetDirectoryName(output));
				writer.Save(output, _allTypesHash.Value, manifest.IsLinked);
				Console.WriteLine("{0} written from {1} in {2}", output, newest.Name, newest.BigFile);
			}
			finally
			{
				temporary.Delete(true);
			}
		}

		private void ExtractWithBases(ManifestFile manifest, string directory)
		{
			while (manifest != null)
			{
				string file = Path.Combine(directory, manifest.Name);
				if (File.Exists(file))
				{
					throw new InvalidDataException(string.Format("{0} is a patch of itself.", manifest.Name));
				}
				byte[] data = new byte[manifest.Size];
				using (FileStream bigFile = File.OpenRead(manifest.BigFile))
				{
					bigFile.Position = manifest.Offset;
					bigFile.ReadExactly(data);
				}
				if (RefPack.IsPacked(data))
				{
					data = RefPack.Unpack(data);
				}
				File.WriteAllBytes(file, data);
				manifest = FindBase(manifest, data);
			}
		}

		// Reads only the name of the base, as the whole manifest cannot be read without it.
		private ManifestFile FindBase(ManifestFile manifest, byte[] data)
		{
			Match match = Regex.Match(Encoding.Latin1.GetString(data), "\x02([ -~]+\\.manifest)\0", RegexOptions.IgnoreCase);
			if (!match.Success)
			{
				return null;
			}
			if (!_manifests.TryGetValue(match.Groups[1].Value, out ManifestFile found))
			{
				throw new FileNotFoundException(string.Format("{0} needs {1}, which the game does not have.", manifest.Name, match.Groups[1].Value));
			}
			return found;
		}
	}
}
