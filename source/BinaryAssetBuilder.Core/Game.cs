using System;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	// What differs between the games. Each game reads streams made by its own BinaryAssetBuilder, so a build has to
	// give the hashes, the order and the file format that one gives. Everything else is the same for all of them.
	public sealed class Game
	{
		public static readonly Game TW = new Game("TW", "Command & Conquer 3: Tiberium Wars", ManifestFormat.CnC3);

		public static readonly Game KW = new Game("KW", "Command & Conquer 3: Kane's Wrath", ManifestFormat.CnC3);

		public static readonly Game RA3 = new Game("RA3", "Command & Conquer: Red Alert 3", ManifestFormat.RedAlert3);

		public static readonly Game RA3EP1 = new Game("RA3EP1", "Command & Conquer: Red Alert 3 - Uprising", ManifestFormat.Uprising);

		public static readonly Game TT = new Game("TT", "Command & Conquer 4: Tiberian Twilight", ManifestFormat.Uprising);

		public static readonly Game[] All = { TW, KW, RA3, RA3EP1, TT };

		private static Game _Current;

		private readonly string _Id;

		private readonly string _Title;

		private readonly ManifestFormat _ManifestFormat;

		private Game(string id, string title, ManifestFormat manifestFormat)
		{
			_Id = id;
			_Title = title;
			_ManifestFormat = manifestFormat;
		}

		// The game this process builds for. The program sets it before anything else.
		public static Game Current
		{
			get
			{
				if (_Current == null)
				{
					throw new InvalidOperationException("No game has been selected.");
				}
				return _Current;
			}
			set
			{
				_Current = value;
				ManifestFormat.Current = value._ManifestFormat;
			}
		}

		public static Game FromId(string id)
		{
			foreach (Game game in All)
			{
				if (string.Equals(game._Id, id, StringComparison.OrdinalIgnoreCase))
				{
					return game;
				}
			}
			return null;
		}

		public string Id
		{
			get
			{
				return _Id;
			}
		}

		public string Title
		{
			get
			{
				return _Title;
			}
		}

		private bool IsCnC3
		{
			get
			{
				return this == TW || this == KW;
			}
		}

		// Part of the hash of every asset.
		public uint DocumentProcessorVersion
		{
			get
			{
				return IsCnC3 ? 10u : 11u;
			}
		}

		// The hash of an asset's XML is taken over the whole text, or over pieces of 512 characters.
		public bool HashesXmlInPieces
		{
			get
			{
				return !IsCnC3;
			}
		}

		// The linked files start with a number that tells what they are.
		public bool HasLinkedFileMarkers
		{
			get
			{
				return _ManifestFormat.HasMarkers;
			}
		}

		// The assets are put in the order of their handles before they are sorted by their dependencies.
		public bool SortsStreamsByHandle
		{
			get
			{
				return !IsCnC3;
			}
		}

		// The types are ordered by their dependencies in the order the schemas define them, or in the order of their ids.
		public bool SortsTypesInSchemaOrder
		{
			get
			{
				return IsCnC3;
			}
		}

		// The number of assets that are sorted at a time before the parts are merged.
		public int StreamSortSize
		{
			get
			{
				return IsCnC3 ? int.MaxValue : 16384;
			}
		}

		// The assets that a patch stream shares with its base stream keep the order they have there.
		public bool KeepsBaseStreamOrder
		{
			get
			{
				return !IsCnC3;
			}
		}

		// An asset that is only the target of a weak reference is added to the stream.
		public bool AddsWeakReferences
		{
			get
			{
				return !IsCnC3;
			}
		}

		// A mistake in an override or a failed check of the game data stops the build instead of being reported.
		public bool StopsAtDataErrors
		{
			get
			{
				return !IsCnC3;
			}
		}

		// The type of a reference can come from the type it extends.
		public bool HasInheritedReferenceTypes
		{
			get
			{
				return this != TW;
			}
		}

		// The path of a stream is relative to the data root, or to the data path it was found in.
		public bool HasPathsFromDataRoot
		{
			get
			{
				return IsCnC3;
			}
		}

		// The folder of the game's own streams in the output folder
		public string StreamFolder
		{
			get
			{
				return IsCnC3 ? "CnC3Xml" : "SageXml";
			}
		}

		// A stream that is only referenced has to be linked like the one being built and hold the same types. Those in
		// the Mod SDK of Tiberium Wars are not linked.
		public bool ChecksPrecompiledStreams
		{
			get
			{
				return !IsCnC3;
			}
		}

		public bool HasPlayStation3Version
		{
			get
			{
				return !IsCnC3;
			}
		}

		// A version file holds the postfix of the build configuration, or only the custom one.
		public bool HasConfigurationInVersionFile
		{
			get
			{
				return IsCnC3;
			}
		}

		// All string hashes are in one table, or there is a table for each kind of string.
		public bool HasSingleStringHashTable
		{
			get
			{
				return IsCnC3;
			}
		}

		// The asset report can be built into the stream of the string hashes.
		public bool HasAssetReportType
		{
			get
			{
				return !IsCnC3;
			}
		}

		// The strings of a table that takes no account of case are hashed in lower case.
		public bool HasCaseInsensitiveStringHashes
		{
			get
			{
				return this != TT;
			}
		}

		// Part of the version number in the string hash tables.
		public uint StringHashTableVersion
		{
			get
			{
				return this == TT ? 1u : 2u;
			}
		}

		// The unlockables are checked against each other, so all of them are loaded again if one changes.
		public bool ChecksUnlockablesTogether
		{
			get
			{
				return this == TT;
			}
		}

		public override string ToString()
		{
			return _Title;
		}
	}
}
