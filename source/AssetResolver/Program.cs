using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using BinaryAssetBuilder;
using BinaryAssetBuilder.Utility;

namespace AssetResolver
{
	// Takes the options of EA's AssetResolver and works on the streams of all five games.
	static class Program
	{
		private class AssetIdComparer : IEqualityComparer<Asset>
		{
			public bool Equals(Asset x, Asset y)
			{
				return x.TypeId == y.TypeId && x.InstanceId == y.InstanceId;
			}

			public int GetHashCode(Asset asset)
			{
				return HashCode.Combine(asset.TypeId, asset.InstanceId);
			}
		}

		private static string _manifestFile;

		private static string _stream;

		private static string _dependency;

		private static string _gameFolder;

		private static bool _backup;

		private static bool _verbose;

		private static bool _help;

		private static int Main(string[] args)
		{
			try
			{
				ParseArguments(args);
				if (_help || _manifestFile == null && _gameFolder == null)
				{
					PrintHelp();
					return _help ? 0 : 1;
				}
				if (_gameFolder != null)
				{
					new InstalledGame(_gameFolder).SaveMissingManifests();
				}
				if (_manifestFile != null)
				{
					Run();
				}
				return 0;
			}
			catch (Exception e) when (e is IOException || e is UnauthorizedAccessException || e is ArgumentException || e is NotSupportedException || e is InvalidDataException)
			{
				Console.WriteLine("Critical: {0}", e.Message);
				return 1;
			}
		}

		private static void ParseArguments(string[] args)
		{
			for (int i = 0; i < args.Length; i++)
			{
				switch (args[i].ToLowerInvariant())
				{
				case "-h":
				case "-help":
				case "--help":
					_help = true;
					break;
				case "-v":
				case "-verbose":
					_verbose = true;
					break;
				case "-b":
				case "-backup":
					_backup = true;
					break;
				case "-m":
				case "-manifest":
					_manifestFile = GetValue(args, ref i);
					break;
				case "-s":
				case "-streamtype":
					_stream = GetValue(args, ref i);
					break;
				case "-d":
				case "-dependency":
					_dependency = GetValue(args, ref i);
					break;
				case "-g":
				case "-game":
					_gameFolder = GetValue(args, ref i);
					break;
				default:
					throw new ArgumentException(string.Format("Unknown option '{0}'. See help (-h) for more information.", args[i]));
				}
			}
		}

		private static string GetValue(string[] args, ref int position)
		{
			if (position + 1 >= args.Length)
			{
				throw new ArgumentException(string.Format("Option '{0}' needs a value.", args[position]));
			}
			return args[++position];
		}

		private static void PrintHelp()
		{
			Console.WriteLine("Gives a mod or map the civilian and terrain assets it uses, which only the WorldBuilder's stream has.");
			Console.WriteLine();
			Console.WriteLine("Usage: AssetResolver [-g <folder>] -m <manifest> [-s <stream>] [-d <mod>] [-b] [-v]");
			Console.WriteLine();
			Console.WriteLine("  -m, -manifest <file>     manifest of the mod or map, which is changed");
			Console.WriteLine("  -s, -streamtype <name>   name of the stream's files, mod or map (that of the manifest by default)");
			Console.WriteLine("  -d, -dependency <mod>    mod in BuiltMods\\mods the map is made for");
			Console.WriteLine("  -b, -backup              keep the files as they were as <stream>_old");
			Console.WriteLine("  -v, -verbose             print every asset looked at");
			Console.WriteLine("  -g, -game <folder>       game to take manifests from that are missing in BuiltMods");
			Console.WriteLine();
			Console.WriteLine("Run it in the SDK's folder. The game's streams are read from BuiltMods.");
		}

		private static void Run()
		{
			Console.WriteLine("Manifest Path: {0}", _manifestFile);
			Manifest manifest = LoadManifest(_manifestFile);
			ManifestFormat.Current = ManifestFormat.FromVersion(manifest.Version);
			string patched = GetPatchedManifest(manifest);
			bool isResolved = string.Equals(patched, GameStreams.WorldBuilder, StringComparison.OrdinalIgnoreCase);
			if (patched != null && !isResolved)
			{
				throw new ArgumentException(string.Format("{0} is a patch of {1}. Resolve that stream instead.", _manifestFile, patched));
			}
			string path = Path.Combine(Path.GetDirectoryName(Path.GetFullPath(_manifestFile)), _stream ?? Path.GetFileNameWithoutExtension(_manifestFile));
			Dictionary<string, Manifest> manifests = new Dictionary<string, Manifest>();
			manifests.Add(path, manifest);
			AddLevelsOfDetail(manifests, path);

			GameStreams streams = new GameStreams(manifest.Version);
			AssetFinder finder = new AssetFinder(_verbose);
			foreach (string file in streams.Loaded)
			{
				finder.AddLoaded(LoadManifest(file, manifest).Assets);
			}
			finder.AddLoaded(isResolved ? manifest.Assets.Except(manifest.PatchManifest.Assets) : manifest.Assets);
			if (_dependency != null)
			{
				string dependencyFile = Path.Combine("BuiltMods", "mods", _dependency, "data", "mod.manifest");
				Console.WriteLine("Extra dependency: {0}", dependencyFile);
				finder.AddLoaded(LoadManifest(dependencyFile, manifest).Assets);
			}
			Manifest worldBuilder = LoadManifest(streams.WorldBuilderFile, manifest);
			finder.AddWorldBuilder(worldBuilder);

			List<Asset> missing = finder.FindMissing(manifests.Values);
			if (isResolved)
			{
				// One of the levels of detail may have been built again since.
				manifests = manifests.Where(stream => missing.Except(stream.Value.Assets, new AssetIdComparer()).Any()).ToDictionary(stream => stream.Key, stream => stream.Value);
				if (manifests.Count == 0)
				{
					Console.WriteLine("The assets of this stream are resolved already.");
					return;
				}
			}
			using (FileReplacer replacer = new FileReplacer())
			{
				foreach (KeyValuePair<string, Manifest> stream in manifests)
				{
					new StreamPatcher(stream.Key, stream.Value).Patch(missing, GetPatchedManifest(stream.Value) ?? GameStreams.WorldBuilder, _backup, replacer);
				}
				replacer.Replace();
			}

			Console.WriteLine("Assets prepended: {0}", missing.Count);
			Console.WriteLine("Known Assets Found: {0}", finder.LoadedCount);
			Console.WriteLine("Dangling Assets remaining: {0}", finder.Dangling.Count);
			foreach (ReferenceHandle reference in finder.Dangling)
			{
				Console.WriteLine("{0} {1} {2} {3}", reference.InstanceId, reference.InstanceName, reference.TypeId, reference.TypeName);
			}
		}

		// Finds the streams for medium and low detail, which are patches of the one for high detail.
		private static void AddLevelsOfDetail(Dictionary<string, Manifest> manifests, string path)
		{
			foreach (string postfix in new string[] { "_M", "_L" })
			{
				string file = path + postfix + ".manifest";
				if (File.Exists(file))
				{
					Manifest manifest = LoadManifest(file);
					if (string.Equals(GetPatchedManifest(manifest), Path.GetFileName(path) + ".manifest", StringComparison.OrdinalIgnoreCase))
					{
						manifests.Add(path + postfix, manifest);
					}
				}
			}
		}

		private static string GetPatchedManifest(Manifest manifest)
		{
			foreach (ReferencedManifest reference in manifest.ReferencedManifests)
			{
				if (reference.IsPatch)
				{
					return Path.GetFileName(reference.Path);
				}
			}
			return null;
		}

		// Loads a manifest that another one is to be used with.
		private static Manifest LoadManifest(string file, Manifest other)
		{
			Manifest manifest = LoadManifest(file);
			if (!GameStreams.CanBeOfOneGame(manifest.AllTypesHash, other.AllTypesHash))
			{
				throw new InvalidDataException(string.Format("{0} is of another game than {1}.", file, _manifestFile));
			}
			return manifest;
		}

		private static Manifest LoadManifest(string file)
		{
			// Where the stream lies that this one patches, if it is a patch.
			string[] searchPaths = { "BuiltMods", Path.Combine("BuiltMods", "CnC3Xml"), Path.Combine("BuiltMods", "SageXml") };
			Manifest manifest = File.Exists(file) ? Manifest.Create(file, searchPaths, false) : null;
			if (manifest == null)
			{
				throw new FileNotFoundException(string.Format("Manifest {0} not found.", file));
			}
			return manifest;
		}
	}
}
