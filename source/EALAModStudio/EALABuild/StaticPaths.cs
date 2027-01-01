using System;
using System.IO;

namespace EALABuild
{
	// The places of a build's files. The current directory is that of the SDK.
	public class StaticPaths
	{
		public static string ModFolderPath
		{
			get { return "Mods"; }
		}

		public static string BinaryAssetBuilderPath
		{
			get { return @"Tools\BinaryAssetBuilder.exe"; }
		}

		public static string BigToolPath
		{
			get { return @"Tools\BigTool.exe"; }
		}

		// EA's tool for .big files. Only build scripts of other people may still use it.
		public static string MakeBigPath
		{
			get { return @"Tools\MakeBig.exe"; }
		}

		public static string AssetResolverPath
		{
			get { return @"Tools\AssetResolver.exe"; }
		}

		public static string BuiltModsPath
		{
			get { return Path.Combine(CurrentDirectory, "BuiltMods"); }
		}

		public static string CurrentDirectory
		{
			get { return Environment.CurrentDirectory; }
		}

		public static string DirectorySeparator
		{
			get { return Path.DirectorySeparatorChar.ToString(); }
		}

		public static string UserDataLeaf { get; set; }

		public static string convertStreamNameToManifestPath(string streamName)
		{
			return Path.Combine(BuiltModsPath, GameInfo.Current.XmlFolder, Path.GetFileNameWithoutExtension(streamName) + ".manifest");
		}

		public static string convertModNameToRelativeDataPath(string modName)
		{
			return Path.Combine(modName, "data");
		}

		public static string convertModNameToBaseDataPath(string modName)
		{
			return Path.Combine(CurrentDirectory, ModFolderPath, modName);
		}

		// The project file EALAModStudio writes. One in the mod's own folder would be the modder's.
		public static string convertModNameToBABProjPath(string modName)
		{
			return Path.Combine(BuiltModsPath, "Projects", modName + ".babproj");
		}

		// The list of the files that builds of a mod have put into the built mod
		public static string getBuiltModFileListPath(string modName)
		{
			return Path.Combine(BuiltModsPath, "Projects", modName + ".files.txt");
		}

		// The same for the files from the mod's folders Misc and Additional
		public static string getBuiltModMiscListPath(string modName)
		{
			return Path.Combine(BuiltModsPath, "Projects", modName + ".misc.txt");
		}

		public static string convertModNameToModXMLPath(string modName)
		{
			return Path.Combine(convertModNameToFullDataPath(modName), "mod.xml");
		}

		public static string convertModNameToFullDataPath(string modName)
		{
			return Path.Combine(convertModNameToBaseDataPath(modName), "data");
		}

		public static string convertModNametoUIFolderPath(string modName)
		{
			return Path.Combine(convertModNameToFullDataPath(modName), "aptui");
		}

		public static string convertModNameToRelativeUIFolderPath(string modName)
		{
			return Path.Combine(convertModNameToRelativeDataPath(modName), "aptui");
		}

		public static string getBuiltModPath(string modName)
		{
			return Path.Combine(BuiltModsPath, "Mods", modName);
		}

		public static string getBuiltModShaderPath(string modName)
		{
			return Path.Combine(getBuiltModPath(modName), "Shaders");
		}

		public static string getBuiltModDataPath(string modName)
		{
			return Path.Combine(getBuiltModPath(modName), "data");
		}

		public static string getBuiltModManifestPath(string modName)
		{
			return Path.Combine(getBuiltModDataPath(modName), "mod.manifest");
		}

		public static string getBuiltModBigPath(string modName)
		{
			return getBuiltModPath(modName) + ".big";
		}

		public static string getModInstallPath(string modName)
		{
			return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Personal), BuildHelper.UserDataLeafName, "Mods", modName);
		}

		public static string getModInstallBigFilePath(string modName)
		{
			return Path.Combine(getModInstallPath(modName), modName + ".big");
		}

		public static string getModInstallSKUDefPath(string modName, string modVersion)
		{
			return Path.Combine(getModInstallPath(modName), modName + "_" + modVersion + ".skudef");
		}

		// The folder the game and its WorldBuilder keep maps in
		public static string getUserMapsPath()
		{
			return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), BuildHelper.UserDataLeafName, "Maps");
		}

		public static string getUserMapPath(string mapName)
		{
			return Path.Combine(getUserMapsPath(), mapName);
		}

		// The copy of a map that is built
		public static string getMapPath(string mapName)
		{
			return Path.Combine(CurrentDirectory, ModFolderPath, "Maps", mapName);
		}

		// The list of the files in the copy of a map
		public static string getMapCopyListPath(string mapName)
		{
			return Path.Combine(getMapPath(mapName), "CopiedFromGame.txt");
		}

		public static string getMapXMLPath(string mapName)
		{
			return Path.Combine(getMapPath(mapName), "map.xml");
		}

		public static string getBuiltMapPath(string mapName)
		{
			return Path.Combine(BuiltModsPath, "Mods", "Maps", mapName);
		}

		public static string getBuiltMapManifestPath(string mapName)
		{
			return Path.Combine(getBuiltMapPath(mapName), "map.manifest");
		}
	}
}
