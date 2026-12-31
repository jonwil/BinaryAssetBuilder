using System;
using System.Collections.Generic;
using System.IO;

namespace AssetResolver
{
	// The manifests of the game's own streams in BuiltMods.
	class GameStreams
	{
		public const string WorldBuilder = "worldbuilder.manifest";

		// The hashes of all types in the streams of each game. The WorldBuilder's stream in the SDK of Tiberium Wars is older than the game's.
		private static readonly uint[][] _allTypesHashes =
		{
			new uint[] { 0xeb19d975, 0xbe24860d },
			new uint[] { 0x12b3e763 },
			new uint[] { 0x54eee764 },
			new uint[] { 0x5454a8e9 },
			new uint[] { 0x876d8ea1 }
		};

		private readonly string _directory;

		private readonly List<string> _loaded = new List<string>();

		public GameStreams(int manifestVersion)
		{
			// Red Alert 3 and the games after it have a stream for the audio and another name for the folder.
			bool isCnC3 = manifestVersion <= 5;
			Folder = isCnC3 ? "CnC3Xml" : "SageXml";
			_directory = Path.Combine("BuiltMods", Folder);
			_loaded.Add(Path.Combine(_directory, "global.manifest"));
			_loaded.Add(Path.Combine(_directory, "static.manifest"));
			if (!isCnC3)
			{
				_loaded.Add(Path.Combine(_directory, "audio.manifest"));
			}
		}

		public string Folder { get; }

		// The streams the game loads before any mod or map
		public IEnumerable<string> Loaded => _loaded;

		public string WorldBuilderFile => Path.Combine(_directory, WorldBuilder);

		// Streams with other hashes are not known to be of any game.
		public static bool CanBeOfOneGame(uint x, uint y)
		{
			uint[] game = Array.Find(_allTypesHashes, hashes => Array.IndexOf(hashes, x) >= 0);
			uint[] otherGame = Array.Find(_allTypesHashes, hashes => Array.IndexOf(hashes, y) >= 0);
			return game == null || otherGame == null || game == otherGame;
		}
	}
}
