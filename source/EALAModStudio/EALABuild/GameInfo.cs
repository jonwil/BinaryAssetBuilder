using System;
using System.Collections.Generic;
using System.IO;
using System.Xml;
using Microsoft.Win32;

namespace EALABuild
{
	// What differs between the games when a mod or map is built for them.
	public sealed class GameInfo
	{
		private static readonly GameInfo[] _games =
		{
			new GameInfo("TW", "Tiberium Wars", @"Electronic Arts\Electronic Arts\Command and Conquer 3", "Command and Conquer 3 Tiberium Wars", "CNC3.exe", 24790, "1.9"),
			new GameInfo("KW", "Kane's Wrath", @"Electronic Arts\Electronic Arts\Command and Conquer 3 Kanes Wrath", "Command and Conquer 3 Kanes Wrath", "CNC3EP1.exe", 24810, "1.2"),
			new GameInfo("RA3", "Red Alert 3", @"Electronic Arts\Electronic Arts\Red Alert 3", "Red Alert 3", "RA3.exe", 17480, "1.12"),
			new GameInfo("RA3EP1", "Uprising", @"Electronic Arts\Electronic Arts\Red Alert 3 Uprising", "Red Alert 3 Uprising", "RA3EP1.exe", 24800, "1.0"),
			new GameInfo("TT", "Tiberian Twilight", @"Electronic Arts\Command and Conquer 4", "Command and Conquer 4", "CNC4.exe", 47700, "1.0")
		};

		private static GameInfo _current;

		private readonly string _registryKey;

		private readonly string _defaultUserDataLeafName;

		private readonly string _program;

		private readonly int _steamId;

		private string _installPath;

		private GameInfo(string name, string title, string registryKey, string userDataLeafName, string program, int steamId, string version)
		{
			Name = name;
			Title = title;
			DefaultVersion = version;
			_registryKey = @"SOFTWARE\" + registryKey;
			_defaultUserDataLeafName = userDataLeafName;
			_program = program;
			_steamId = steamId;
		}

		// The game of this SDK folder, which its BinaryAssetBuilder.exe.config names.
		public static GameInfo Current
		{
			get
			{
				if (_current == null)
				{
					_current = Find(ReadConfiguredGame()) ?? Find(Directory.Exists("Cnc3Xml") ? "TW" : "RA3");
				}
				return _current;
			}
		}

		// Whether the tools and with them the name of the game are there
		public static bool IsConfigured
		{
			get
			{
				return File.Exists(StaticPaths.BinaryAssetBuilderPath + ".config");
			}
		}

		public string Name { get; }

		public string Title { get; }

		// The version of the game a mod is for unless it says otherwise
		public string DefaultVersion { get; }

		public bool IsCnC3
		{
			get
			{
				return Name == "TW" || Name == "KW";
			}
		}

		// The folder of the game's own XML files, and of its streams in BuiltMods
		public string XmlFolder
		{
			get
			{
				return IsCnC3 ? "CnC3Xml" : "SageXml";
			}
		}

		// The game's own streams that mods and maps refer to
		public string[] BaseStreams
		{
			get
			{
				return IsCnC3 ? new string[] { "global", "static" } : new string[] { "audio", "global", "static" };
			}
		}

		public bool HasMediumLod
		{
			get
			{
				return !IsCnC3;
			}
		}

		// The name of the game's folders in My Documents and AppData. The games have the same names for it if the registry has none.
		public string UserDataLeafName
		{
			get
			{
				return ReadRegistry("UserDataLeafName") ?? _defaultUserDataLeafName;
			}
		}

		// Where the game is installed, or null if that is not known
		public string InstallPath
		{
			get
			{
				if (_installPath == null)
				{
					string path = Array.Find(new string[] { ReadRegistry("installpath"), ReadSteamPath() }, HasProgram);
					_installPath = path == null ? null : Path.TrimEndingDirectorySeparator(path);
				}
				return _installPath;
			}
			set
			{
				// The streams of another game would be taken for this one's.
				if (value != null && !HasProgram(value))
				{
					throw new FileNotFoundException(string.Format("{0} is not the folder of {1}. {2} is not there.", value, Title, _program));
				}
				// A backslash at the end would escape the quote after it in a command line.
				_installPath = value == null ? null : Path.TrimEndingDirectorySeparator(value);
			}
		}

		private bool HasProgram(string folder)
		{
			return folder != null && File.Exists(Path.Combine(folder, _program));
		}

		private static GameInfo Find(string name)
		{
			return Array.Find(_games, game => string.Equals(game.Name, name, StringComparison.OrdinalIgnoreCase));
		}

		private static string ReadConfiguredGame()
		{
			string file = StaticPaths.BinaryAssetBuilderPath + ".config";
			if (!File.Exists(file))
			{
				return null;
			}
			XmlDocument config = new XmlDocument();
			using (FileStream stream = File.OpenRead(file))
			{
				config.Load(stream);
			}
			XmlElement settings = config.SelectSingleNode("//assetbuilder") as XmlElement;
			return settings == null ? null : settings.GetAttribute("game");
		}

		private string ReadRegistry(string value)
		{
			foreach (RegistryHive hive in new RegistryHive[] { RegistryHive.LocalMachine, RegistryHive.CurrentUser })
			{
				using (RegistryKey root = RegistryKey.OpenBaseKey(hive, RegistryView.Registry32))
				using (RegistryKey key = root.OpenSubKey(_registryKey))
				{
					string text = key == null ? null : key.GetValue(value) as string;
					if (!string.IsNullOrEmpty(text))
					{
						return text;
					}
				}
			}
			return null;
		}

		private string ReadSteamPath()
		{
			foreach (RegistryView view in new RegistryView[] { RegistryView.Registry64, RegistryView.Registry32 })
			{
				using (RegistryKey root = RegistryKey.OpenBaseKey(RegistryHive.LocalMachine, view))
				using (RegistryKey key = root.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App " + _steamId))
				{
					string path = key == null ? null : key.GetValue("InstallLocation") as string;
					if (!string.IsNullOrEmpty(path))
					{
						return path;
					}
				}
			}
			return null;
		}
	}
}
