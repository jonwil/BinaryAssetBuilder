using System;
using System.Collections.Generic;
using System.IO;
using System.Security.Cryptography;
using System.Text;

namespace EALABuild
{
	// Builds mods and maps for all five games. Change this file to change what a build does.
	// Each step is a check box in EALAModStudio, and an option of its command line under the same key.
	class BuildScript : EALABuildScript
	{
		class Step
		{
			// A step without a label has no check box. It runs whenever its condition holds.
			public string Key;
			public string Label;
			public bool IsChecked = true;
			public Func<bool> Condition;
			public StepType Type;
			public Func<object> GetArguments;
		}

		// The files of a stream beside its manifest, and the names of the files with the parts of its assets
		static readonly string[] streamExtensions = { ".manifest", ".bin", ".relo", ".imp", ".version" };
		const string AssetPattern = "????????.????????.????????.????????.asset";
		const string DataPattern = "????????.????????.????????.????????.cdata";

		// Stands before the name of a file that a build is going to add.
		const char Planned = '?';

		// A file has this behind its name until it is complete.
		const string PartOfCopy = ".new.tmp";

		GameInfo game = GameInfo.Current;
		List<Step> modSteps = new List<Step>();
		List<Step> mapSteps = new List<Step>();
		List<Step> steps;
		Dictionary<string, object> options;

		// Whether the list of the mod's files says what this build may add, see WriteFileList
		bool isListWritten;

		string Target
		{
			get { return BuildHelper.BuildTarget; }
		}

		// This function is called once, right after the script has been loaded.
		public void initialize()
		{
			CreateModSteps();
			CreateMapSteps();
		}

		// These two functions are called once to get the options of a build.
		public List<GUIElementData> GetModBuildGUIData()
		{
			List<GUIElementData> data = GetCheckBoxes(modSteps, ScriptIndex.ModScript);
			data.Add(new GUIElementData("compress", "Compress Big File", GUIElementData.CheckBoxType, ScriptIndex.ModScript) { IsChecked = true });
			data.Add(new GUIElementData("", "Game Version", GUIElementData.LabelType, ScriptIndex.ModScript));
			data.Add(new GUIElementData("gameversion", game.DefaultVersion, GUIElementData.InputBoxType, ScriptIndex.ModScript));
			return data;
		}

		public List<GUIElementData> GetMapBuildGUIData()
		{
			List<GUIElementData> data = GetCheckBoxes(mapSteps, ScriptIndex.MapScript);
			data.Add(new GUIElementData("", "Mod the map is made for", GUIElementData.LabelType, ScriptIndex.MapScript));
			data.Add(new GUIElementData("mod", "", GUIElementData.InputBoxType, ScriptIndex.MapScript));
			return data;
		}

		// These two functions are called when the user builds a mod or a map.
		public void buildMod(string modName, Dictionary<string, object> GUIResults)
		{
			if (modName.Equals("Maps", StringComparison.OrdinalIgnoreCase))
			{
				throw new ArgumentException("Mods\\Maps is the folder for copies of maps. A mod needs another name.");
			}
			string modXml = StaticPaths.convertModNameToModXMLPath(modName);
			if (!File.Exists(modXml))
			{
				throw new FileNotFoundException(modXml + " does not exist.");
			}
			Start(modSteps, GUIResults);
		}

		public void buildMap(string mapName, Dictionary<string, object> GUIResults)
		{
			Start(mapSteps, GUIResults);
		}

		// This function is called to determine if a step should run.
		public bool shouldExecuteStep(int stepId)
		{
			Step step = steps[stepId - 1];
			return (step.Label == null || IsChecked(step.Key)) && (step.Condition == null || step.Condition());
		}

		public void onStepSuccess(int stepId)
		{
			RunNextStep();
		}

		public void onStepFailure(int stepId)
		{
			BuildHelper.DisplayLine("Build failed on step " + stepId + ", " + (steps[stepId - 1].Label ?? steps[stepId - 1].Key));
			WriteUnfinishedFileList();
		}

		public void onBuildStopped()
		{
			WriteUnfinishedFileList();
		}

		void Start(List<Step> buildSteps, Dictionary<string, object> GUIResults)
		{
			steps = buildSteps;
			options = GUIResults;
			if (!steps.Exists(step => step.Label != null && IsChecked(step.Key)))
			{
				throw new ArgumentException("There is nothing to build, as no step is checked.");
			}
			isListWritten = false;
			BuildHelper.CurrentBuildSteps = steps.Count;
			RunNextStep();
		}

		void RunNextStep()
		{
			int stepId = BuildHelper.GetNextExecutableStep();
			if (stepId == -1)
			{
				BuildHelper.OnBuildComplete();
				return;
			}
			Step step = steps[stepId - 1];
			if (step.Label != null)
			{
				BuildHelper.DisplayLine("--- " + step.Label);
			}
			BuildHelper.RunStep(step.Type, step.GetArguments());
		}

		bool IsChecked(string key)
		{
			return !options.ContainsKey(key) || (bool)options[key];
		}

		List<GUIElementData> GetCheckBoxes(List<Step> buildSteps, ScriptIndex index)
		{
			List<GUIElementData> data = new List<GUIElementData>();
			foreach (Step step in buildSteps)
			{
				if (step.Label != null)
				{
					GUIElementData element = new GUIElementData(step.Key, step.Label, GUIElementData.CheckBoxType, index);
					element.IsChecked = step.IsChecked;
					data.Add(element);
				}
			}
			return data;
		}

		void CreateModSteps()
		{
			modSteps.Add(new Step { Key = "manifests", Condition = MissesManifests, Type = StepType.RunExecutable, GetArguments = GetManifests });
			modSteps.Add(new Step { Key = "outdated", Condition = () => FindOutdatedFiles().Count > 0, Type = StepType.DeleteFileList,
				GetArguments = () => DeleteFiles(FindOutdatedFiles()) });
			modSteps.Add(new Step { Key = "filelist", Type = StepType.WriteFile, GetArguments = WriteFileList });
			modSteps.Add(new Step { Key = "oldmisc", Condition = () => IsChecked("misc") && FindOldMiscFiles().Count > 0, Type = StepType.DeleteFileList,
				GetArguments = () => DeleteFiles(FindOldMiscFiles()) });
			modSteps.Add(new Step { Key = "misclist", Condition = () => IsChecked("misc") && FindNewMiscFiles().Count > 0, Type = StepType.WriteFile, GetArguments = WriteMiscList });
			modSteps.Add(new Step { Key = "misc", Label = "Copy Misc Files", Condition = () => FindNewMiscFiles().Count > 0, Type = StepType.CopyFileList, GetArguments = CopyMiscFiles });
			modSteps.Add(new Step { Key = "data", Label = "Build Data", Type = StepType.RunExecutable,
				GetArguments = () => BuildData(ModSource, GetModOption(Target)) });
			if (game.HasMediumLod)
			{
				modSteps.Add(new Step { Key = "mediumlod", Label = "Build Medium LOD", Type = StepType.RunExecutable,
					GetArguments = () => BuildData(ModSource, GetModOption(Target) + " /bcn:MediumLOD /bps:\"" + StaticPaths.getBuiltModManifestPath(Target) + "\"") });
			}
			modSteps.Add(new Step { Key = "lowlod", Label = "Build Low LOD", Type = StepType.RunExecutable,
				GetArguments = () => BuildData(ModSource, GetModOption(Target) + " /bcn:LowLOD /bps:\"" + StaticPaths.getBuiltModManifestPath(Target) + "\"") });
			if (game.IsCnC3)
			{
				modSteps.Add(new Step { Key = "lowlodversion", Condition = () => File.Exists(LowLodVersionFile), Type = StepType.DeleteFiles,
					GetArguments = () => new DeleteFileArguments(LowLodVersionFile) });
			}
			modSteps.Add(new Step { Key = "unused", Condition = () => IsChecked("data") && FindUnusedStreams().Count > 0, Type = StepType.DeleteFileList,
				GetArguments = () => DeleteFiles(FindUnusedStreams()) });
			modSteps.Add(new Step { Key = "str", Label = "Copy STR File", Type = StepType.CopyFile,
				GetArguments = () => CopyFolder(StaticPaths.convertModNameToFullDataPath(Target), "*.str", StaticPaths.getBuiltModDataPath(Target)) });
			if (game.IsCnC3)
			{
				// The older two games need the SDK's shaders in the mod.
				modSteps.Add(new Step { Key = "sdkshaders", Condition = () => IsChecked("shaders") && FindSdkShaders().Length > 0, Type = StepType.CopyFileList,
					GetArguments = () => CopyFiles(FindSdkShaders(), StaticPaths.getBuiltModShaderPath(Target)) });
			}
			modSteps.Add(new Step { Key = "shaders", Label = "Include Shaders", Condition = () => Directory.Exists(ModShaders), Type = StepType.CopyFile,
				GetArguments = () => CopyFolder(ModShaders, "*.fx", StaticPaths.getBuiltModShaderPath(Target)) });
			modSteps.Add(new Step { Key = "newfilelist", Type = StepType.WriteFile, GetArguments = WriteFinalFileList });
			modSteps.Add(new Step { Key = "civilian", Label = "Add Civilian Assets", IsChecked = false, Type = StepType.RunExecutable,
				GetArguments = () => ResolveAssets(StaticPaths.getBuiltModManifestPath(Target), "mod", "") });
			modSteps.Add(new Step { Key = "leftovers", Condition = () => IsChecked("data") && FindLeftovers().Count > 0, Type = StepType.DeleteFileList,
				GetArguments = () => DeleteFiles(FindLeftovers()) });
			modSteps.Add(new Step { Key = "big", Label = "Make Big File", Type = StepType.RunExecutable, GetArguments = MakeBig });
			modSteps.Add(new Step { Key = "install", Label = "Copy Big File", Type = StepType.CopyFile,
				GetArguments = () => CopyFile(StaticPaths.getBuiltModBigPath(Target), StaticPaths.getModInstallBigFilePath(Target)) });
			modSteps.Add(new Step { Key = "skudef", Label = "Create SKUDEF", Type = StepType.WriteFile, GetArguments = WriteSkudef });
		}

		void CreateMapSteps()
		{
			mapSteps.Add(new Step { Key = "manifests", Condition = MissesManifests, Type = StepType.RunExecutable, GetArguments = GetManifests });
			mapSteps.Add(new Step { Key = "oldcopy", Condition = () => IsChecked("copy") && HasMapCopy(), Type = StepType.DeleteFiles,
				GetArguments = () => DeleteFolder(StaticPaths.getMapPath(Target)) });
			mapSteps.Add(new Step { Key = "copylist", Condition = () => IsChecked("copy"), Type = StepType.WriteFile, GetArguments = WriteMapCopyList });
			mapSteps.Add(new Step { Key = "copy", Label = "Copy Map from Game", Type = StepType.CopyFile,
				GetArguments = () => CopyFolder(StaticPaths.getUserMapPath(Target), "*", StaticPaths.getMapPath(Target)) });
			mapSteps.Add(new Step { Key = "data", Label = "Build Data", Type = StepType.RunExecutable,
				GetArguments = () => BuildData(StaticPaths.getMapXMLPath(Target), (string)options["mod"] == "" ? "" : GetModOption((string)options["mod"])) });
			mapSteps.Add(new Step { Key = "civilian", Label = "Add Civilian Assets", Type = StepType.RunExecutable,
				GetArguments = () => ResolveAssets(StaticPaths.getBuiltMapManifestPath(Target), "map", (string)options["mod"]) });
			mapSteps.Add(new Step { Key = "mapdata", Condition = () => IsChecked("install") && FindFiles(BuiltMapData, DataPattern).Length > 0, Type = StepType.CopyFileList,
				GetArguments = () => CopyFiles(FindFiles(BuiltMapData, DataPattern), UserMapData) });
			mapSteps.Add(new Step { Key = "install", Label = "Copy Map to Game", Type = StepType.CopyFileList, GetArguments = CopyMapToGame });
			mapSteps.Add(new Step { Key = "olddata", Condition = () => IsChecked("install") && FindOldMapData().Count > 0, Type = StepType.DeleteFileList,
				GetArguments = () => DeleteFiles(FindOldMapData()) });
			mapSteps.Add(new Step { Key = "clean", Label = "Delete Map's Copy", Condition = () => IsChecked("copy") && IsUnchangedMapCopy(), Type = StepType.DeleteFiles,
				GetArguments = () => DeleteFolder(StaticPaths.getMapPath(Target)) });
			mapSteps.Add(new Step { Key = "cleanbuilt", Condition = () => IsChecked("clean") && IsChecked("install") && Directory.Exists(StaticPaths.getBuiltMapPath(Target)), Type = StepType.DeleteFileList,
				GetArguments = DeleteBuiltMap });
		}

		string ModSource
		{
			get { return game.IsCnC3 ? StaticPaths.convertModNameToModXMLPath(Target) : StaticPaths.convertModNameToBABProjPath(Target); }
		}

		string ModShaders
		{
			get { return Path.Combine(ModFolder, "Shaders"); }
		}

		string ModFolder
		{
			get { return StaticPaths.convertModNameToBaseDataPath(Target); }
		}

		string BuiltModFolder
		{
			get { return StaticPaths.getBuiltModPath(Target); }
		}

		// The sounds and textures of a map lie in files of their own.
		string BuiltMapData
		{
			get { return Path.Combine(StaticPaths.getBuiltMapPath(Target), "map", "cdata"); }
		}

		string UserMapData
		{
			get { return Path.Combine(StaticPaths.getUserMapPath(Target), "map", "cdata"); }
		}

		string LowLodVersionFile
		{
			get { return Path.Combine(StaticPaths.getBuiltModDataPath(Target), "mod_L.version"); }
		}

		object BuildData(string source, string more)
		{
			RunExecutableArguments args = new RunExecutableArguments(StaticPaths.BinaryAssetBuilderPath);
			string output = StaticPaths.BuiltModsPath;
			args.Arguments = "\"" + source + "\" /od:\"" + output + "\" /iod:\"" + output + "\" /ls:true /gui:false /pc:true " +
				(game.IsCnC3 ? "/vf:true" : "/vf:false /el:0") + more;
			return args;
		}

		// The mod that BinaryAssetBuilder looks for art, sounds and XML files in before it takes the shared ones
		string GetModOption(string mod)
		{
			return " /mod:\"" + mod + "\"";
		}

		// Civilian and terrain assets are only in the WorldBuilder's stream. This names the ones the mod or map uses.
		object ResolveAssets(string manifest, string stream, string dependency)
		{
			RunExecutableArguments args = new RunExecutableArguments(StaticPaths.AssetResolverPath);
			args.Arguments = "-m \"" + manifest + "\" -s " + stream;
			if (dependency != "")
			{
				args.Arguments += " -d \"" + dependency + "\"";
			}
			return args;
		}

		// Without the manifests of the game's own streams in BuiltMods, they are taken from the installed game.
		bool MissesManifests()
		{
			foreach (string stream in game.BaseStreams)
			{
				if (!File.Exists(StaticPaths.convertStreamNameToManifestPath(stream)))
				{
					return true;
				}
			}
			return IsChecked("civilian") && !File.Exists(StaticPaths.convertStreamNameToManifestPath("worldbuilder"));
		}

		object GetManifests()
		{
			if (game.InstallPath == null)
			{
				throw new DirectoryNotFoundException(game.Title + " was not found. Copy the manifests of its streams to BuiltMods\\" + game.XmlFolder + ".");
			}
			RunExecutableArguments args = new RunExecutableArguments(StaticPaths.AssetResolverPath);
			args.Arguments = "-g \"" + game.InstallPath + "\"";
			return args;
		}

		object MakeBig()
		{
			RunExecutableArguments args = new RunExecutableArguments(StaticPaths.BigToolPath);
			args.Arguments = "-create -big \"" + StaticPaths.getBuiltModBigPath(Target) + "\" -path \"" + BuiltModFolder + "\" -exclude *.tmp" + (IsChecked("compress") ? " -compress" : "");
			return args;
		}

		object CopyFile(string file, string destination)
		{
			CopyFileArguments args = new CopyFileArguments(file, destination);
			args.RaiseErrors = true;
			return args;
		}

		object CopyFolder(string folder, string filter, string destination)
		{
			CopyFileArguments args = new CopyFileArguments(folder, destination);
			args.Filter = filter;
			args.RaiseErrors = true;
			return args;
		}

		object CopyFiles(string[] files, string destination)
		{
			CopyFileListArguments args = new CopyFileListArguments(files, destination);
			args.RaiseErrors = true;
			return args;
		}

		object CopyMapToGame()
		{
			List<string> files = new List<string>();
			foreach (string extension in new string[] { ".manifest", ".bin", ".relo", ".imp" })
			{
				files.Add(Path.ChangeExtension(StaticPaths.getBuiltMapManifestPath(Target), extension));
			}
			return CopyFiles(files.ToArray(), StaticPaths.getUserMapPath(Target));
		}

		List<string> FindOldMapData()
		{
			List<string> files = new List<string>();
			foreach (string file in FindFiles(UserMapData, DataPattern))
			{
				if (!File.Exists(Path.Combine(BuiltMapData, Path.GetFileName(file))))
				{
					files.Add(file);
				}
			}
			return files;
		}

		// Other files in the folder stay.
		object DeleteBuiltMap()
		{
			string folder = StaticPaths.getBuiltMapPath(Target);
			List<string> files = FindStreamFiles(StaticPaths.getBuiltMapManifestPath(Target));
			files.AddRange(FindFiles(BuiltMapData, DataPattern));
			files.AddRange(FindFiles(Path.Combine(folder, "map", "assets"), AssetPattern));
			DeleteFileListArguments args = (DeleteFileListArguments)DeleteFiles(files);
			args.EmptyFolder = folder;
			return args;
		}

		// Stops the build if the folder of the copy holds anything else.
		bool HasMapCopy()
		{
			string folder = StaticPaths.getMapPath(Target);
			if (!File.Exists(Path.Combine(StaticPaths.getUserMapPath(Target), "map.xml")))
			{
				throw new FileNotFoundException("There is no map.xml in " + StaticPaths.getUserMapPath(Target) + ".");
			}
			if (!Directory.Exists(folder))
			{
				return false;
			}
			if (!IsUnchangedMapCopy())
			{
				throw new IOException(folder + " holds files that are not a copy of the game's map. Leave out \"Copy Map from Game\" to build it as it is, or move it away.");
			}
			return true;
		}

		object WriteMapCopyList()
		{
			List<string> lines = new List<string>();
			foreach (string file in Directory.GetFiles(StaticPaths.getUserMapPath(Target)))
			{
				lines.Add(DescribeFile(file));
			}
			WriteFileArguments args = new WriteFileArguments(StaticPaths.getMapCopyListPath(Target));
			args.Content = string.Join("\r\n", lines);
			return args;
		}

		// Whether all files in the folder of the copy are as they were copied, or as the game has them.
		bool IsUnchangedMapCopy()
		{
			string folder = StaticPaths.getMapPath(Target);
			if (!Directory.Exists(folder) || Directory.GetDirectories(folder).Length > 0)
			{
				return false;
			}
			string list = StaticPaths.getMapCopyListPath(Target);
			List<string> copied = new List<string>();
			if (File.Exists(list))
			{
				copied.AddRange(File.ReadAllLines(list));
			}
			foreach (string file in Directory.GetFiles(folder))
			{
				string original = Path.Combine(StaticPaths.getUserMapPath(Target), Path.GetFileName(file));
				// A build that was stopped can leave a part of a copy.
				bool isPart = file.EndsWith(PartOfCopy) && (file == list + PartOfCopy || File.Exists(original.Substring(0, original.Length - PartOfCopy.Length)));
				if (file != list && !isPart && !copied.Contains(DescribeFile(file)) && !(File.Exists(original) && DescribeFile(file) == DescribeFile(original)))
				{
					return false;
				}
			}
			return true;
		}

		string DescribeFile(string file)
		{
			return Path.GetFileName(file) + "|" + Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(file)));
		}

		// The files that builds of this mod have put into the built mod. All others there are the modder's, and are kept and packed.
		HashSet<string> ReadFileList()
		{
			HashSet<string> files = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
			string list = StaticPaths.getBuiltModFileListPath(Target);
			if (!File.Exists(list))
			{
				return files;
			}
			foreach (string line in File.ReadAllLines(list))
			{
				string name = line.TrimStart(Planned);
				string file = Path.Combine(BuiltModFolder, name);
				if (name.Contains("..") || Path.IsPathRooted(name) || !File.Exists(file))
				{
					continue;
				}
				// If the last build had no chance to write what it did, a stream that is older than the list was not made by it.
				if (line == name || isListWritten || (name.EndsWith(".manifest", StringComparison.OrdinalIgnoreCase) ? File.GetLastWriteTimeUtc(file) >= File.GetLastWriteTimeUtc(list) : IsCopy(name)))
				{
					files.Add(name);
				}
			}
			return files;
		}

		// The build can end at any step, so the list is written before it adds anything. What it may add is marked as planned.
		object WriteFileList()
		{
			HashSet<string> files = FindBuiltFiles();
			HashSet<string> plan = FindNewStreams();
			AddCopies(plan, FindCopies());
			AddCopies(plan, FindSdkShaders());
			foreach (string file in plan)
			{
				if (!File.Exists(Path.Combine(BuiltModFolder, file)))
				{
					files.Add(Planned + file);
				}
			}
			isListWritten = true;
			return WriteFileList(files);
		}

		// What the build did not add yet can still come from the modder.
		void WriteUnfinishedFileList()
		{
			if (isListWritten)
			{
				File.WriteAllLines(StaticPaths.getBuiltModFileListPath(Target), FindBuiltFiles());
			}
		}

		// Written after the last copy. A file that was there before is the modder's until it has been replaced.
		object WriteFinalFileList()
		{
			HashSet<string> files = FindBuiltFiles();
			AddCopies(files, FindCopies());
			if (game.IsCnC3 && IsChecked("shaders"))
			{
				foreach (string shader in FindFiles("Shaders", "*.fx"))
				{
					string name = Path.Combine("Shaders", Path.GetFileName(shader));
					if (files.Contains(name))
					{
						continue;
					}
					if (File.ReadAllBytes(shader).AsSpan().SequenceEqual(File.ReadAllBytes(Path.Combine(BuiltModFolder, name))))
					{
						files.Add(name);
					}
					else
					{
						BuildHelper.DisplayLine("Kept " + Path.Combine(BuiltModFolder, name) + ", which is not the SDK's");
					}
				}
			}
			return WriteFileList(files);
		}

		object WriteFileList(HashSet<string> files)
		{
			WriteFileArguments args = new WriteFileArguments(StaticPaths.getBuiltModFileListPath(Target));
			args.Content = string.Join("\r\n", files);
			return args;
		}

		// Whether the file in the built mod is what a build copied there, which gives it the date of the original
		bool IsCopy(string name)
		{
			string[] originals = { Path.Combine(ModFolder, name), Path.GetFullPath(name) };
			return Array.Exists(originals, original => File.Exists(original) && File.GetLastWriteTimeUtc(original) == File.GetLastWriteTimeUtc(Path.Combine(BuiltModFolder, name)));
		}

		HashSet<string> FindBuiltFiles()
		{
			HashSet<string> files = ReadFileList();
			foreach (string manifest in FindBuiltStreams())
			{
				files.Add(Path.GetRelativePath(BuiltModFolder, manifest));
			}
			return files;
		}

		// The streams that the XML files of the mod could become
		HashSet<string> FindNewStreams()
		{
			HashSet<string> streams = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
			// Links count here. The limit is for one that leads back to a folder above it.
			EnumerationOptions options = new EnumerationOptions();
			options.RecurseSubdirectories = true;
			options.MaxRecursionDepth = 12;
			options.AttributesToSkip = 0;
			foreach (string file in Directory.GetFiles(ModFolder, "*.xml", options))
			{
				string stream = Path.ChangeExtension(Path.GetRelativePath(ModFolder, file), null);
				streams.Add(stream + ".manifest");
				streams.Add(stream + "_L.manifest");
				streams.Add(stream + "_M.manifest");
			}
			return streams;
		}

		// The mod's own files that are copied into the built mod
		string[] FindCopies()
		{
			List<string> files = new List<string>();
			if (IsChecked("str"))
			{
				files.AddRange(FindFiles(StaticPaths.convertModNameToFullDataPath(Target), "*.str"));
			}
			if (IsChecked("shaders"))
			{
				files.AddRange(FindFiles(ModShaders, "*.fx"));
			}
			return files.ToArray();
		}

		// The older two games need the SDK's shaders in the mod, except those of which the mod has its own.
		string[] FindSdkShaders()
		{
			return game.IsCnC3 && IsChecked("shaders") ? Array.FindAll(FindFiles("Shaders", "*.fx"), file => !File.Exists(Path.Combine(ModShaders, Path.GetFileName(file))) &&
				!File.Exists(Path.Combine(StaticPaths.getBuiltModShaderPath(Target), Path.GetFileName(file)))) : new string[0];
		}

		// The files in the mod's folders Misc and Additional go into the built mod as they are. These are their paths there, and where they are now.
		Dictionary<string, string> FindMiscFiles()
		{
			Dictionary<string, string> files = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
			EnumerationOptions options = new EnumerationOptions();
			options.RecurseSubdirectories = true;
			options.MaxRecursionDepth = 12;
			foreach (string folder in new string[] { Path.Combine(ModFolder, "Misc"), Path.Combine(ModFolder, "Additional") })
			{
				foreach (string file in Directory.Exists(folder) ? Directory.GetFiles(folder, "*", options) : new string[0])
				{
					files.TryAdd(Path.GetRelativePath(folder, file), file);
				}
			}
			return files;
		}

		// The ones that are not in the built mod yet, or have changed
		Dictionary<string, string> FindNewMiscFiles()
		{
			Dictionary<string, string> files = FindMiscFiles();
			foreach (KeyValuePair<string, string> file in FindMiscFiles())
			{
				if (DescribeCopy(file.Key, Path.Combine(BuiltModFolder, file.Key)) == DescribeCopy(file.Key, file.Value))
				{
					files.Remove(file.Key);
				}
			}
			return files;
		}

		// Copies of files that are not in the mod any more
		List<string> FindOldMiscFiles()
		{
			Dictionary<string, string> files = FindMiscFiles();
			return ReadMiscList().FindAll(line => !files.ContainsKey(line.Split('|')[0])).ConvertAll(line => Path.Combine(BuiltModFolder, line.Split('|')[0]));
		}

		// A copy has the date of its original. With another date or size the file is not the copy, but the modder's own.
		string DescribeCopy(string name, string file)
		{
			FileInfo info = new FileInfo(file);
			return info.Exists ? name + "|" + info.LastWriteTimeUtc.Ticks + "|" + info.Length : null;
		}

		// The copies in the built mod that are still as a build has made them
		List<string> ReadMiscList()
		{
			string list = StaticPaths.getBuiltModMiscListPath(Target);
			List<string> lines = new List<string>(File.Exists(list) ? File.ReadAllLines(list) : new string[0]);
			return lines.FindAll(line => !line.Contains("..") && !Path.IsPathRooted(line) && line == DescribeCopy(line.Split('|')[0], Path.Combine(BuiltModFolder, line.Split('|')[0])));
		}

		// Written before the files are copied, so it has both the old and the new ones.
		object WriteMiscList()
		{
			List<string> lines = ReadMiscList();
			foreach (KeyValuePair<string, string> file in FindMiscFiles())
			{
				lines.Add(DescribeCopy(file.Key, file.Value));
			}
			WriteFileArguments args = new WriteFileArguments(StaticPaths.getBuiltModMiscListPath(Target));
			args.Content = string.Join("\r\n", new HashSet<string>(lines));
			return args;
		}

		object CopyMiscFiles()
		{
			Dictionary<string, string> files = FindNewMiscFiles();
			CopyFileListArguments args = (CopyFileListArguments)CopyFiles(new List<string>(files.Values).ToArray(), BuiltModFolder);
			args.TargetNames = new List<string>(files.Keys).ToArray();
			return args;
		}

		void AddCopies(HashSet<string> files, string[] copies)
		{
			foreach (string file in copies)
			{
				files.Add(Path.Combine(file.EndsWith(".str", StringComparison.OrdinalIgnoreCase) ? "data" : "Shaders", Path.GetFileName(file)));
			}
		}

		// What the steps of this build make again, or what no longer fits when they have run.
		List<string> FindOutdatedFiles()
		{
			List<string> files = new List<string>();
			HashSet<string> made = ReadFileList();
			if (IsChecked("data"))
			{
				List<string> built = FindBuiltStreams();
				foreach (string manifest in FindManifests())
				{
					if (IsOutdated(manifest, made, built))
					{
						files.AddRange(FindStreamFiles(manifest));
					}
				}
			}
			foreach (string file in made)
			{
				if (IsChecked("str") && file.EndsWith(".str", StringComparison.OrdinalIgnoreCase) || IsChecked("shaders") && file.EndsWith(".fx", StringComparison.OrdinalIgnoreCase))
				{
					files.Add(Path.Combine(BuiltModFolder, file));
				}
			}
			return files;
		}

		// BinaryAssetBuilder looks for changes in mod.xml, but it takes a stream that mod.xml refers to as it was built last (/pc:true).
		// So a stream of the mod's own has to go. Its assets stay, and linking them again takes little time.
		bool IsOutdated(string manifest, HashSet<string> made, List<string> built)
		{
			string name = GetStreamName(manifest);
			return !IsMain(name) && (built.Contains(manifest) || (HasSource(name) || IsUI(name)) && made.Contains(name + ".manifest"));
		}

		// The streams that this build makes, even if there are some already that are not in the list
		List<string> FindBuiltStreams()
		{
			string[] manifests = FindManifests();
			// Those of the main stream first, then what these refer to, and so on
			List<string> linked = new List<string>(Array.FindAll(manifests, manifest => IsMain(GetFullName(GetStreamName(manifest)))));
			for (int i = 0; i < linked.Count; i++)
			{
				string text = File.ReadAllText(linked[i], Encoding.Latin1);
				linked.AddRange(Array.FindAll(manifests, manifest => !linked.Contains(manifest) && text.Contains(GetReference(manifest), StringComparison.Ordinal)));
			}
			return new List<string>(Array.FindAll(manifests, manifest => IsBuilt(manifest, linked.Contains(manifest))));
		}

		bool IsBuilt(string manifest, bool isLinked)
		{
			string name = GetStreamName(manifest);
			if (!HasSource(name))
			{
				return false;
			}
			// The project of a mod for the newer three games has a stream for each folder of the user interface.
			string fullName = GetFullName(name);
			bool isInProject = IsMain(fullName) || !game.IsCnC3 && IsUI(fullName) && Directory.Exists(Path.Combine(ModFolder, fullName));
			if (isInProject && (fullName == name || IsChecked(name.EndsWith("_L", StringComparison.OrdinalIgnoreCase) ? "lowlod" : "mediumlod")))
			{
				return true;
			}
			// For the older two, the streams that mod.xml refers to are built with it.
			if (game.IsCnC3 && isLinked)
			{
				return true;
			}
			// Other tools, and older versions of this one, make no list. Their streams can only be told by the names.
			return (IsMain(fullName) || IsUI(name) || game.IsCnC3 && fullName != name) && !File.Exists(StaticPaths.getBuiltModFileListPath(Target)) &&
				File.Exists(StaticPaths.getBuiltModManifestPath(Target));
		}

		bool IsMain(string name)
		{
			return name.Equals("data\\mod", StringComparison.OrdinalIgnoreCase);
		}

		bool IsUI(string name)
		{
			return name.StartsWith("data\\aptui\\", StringComparison.OrdinalIgnoreCase);
		}

		// Streams of earlier builds that have no source any more and that nothing refers to now
		List<string> FindUnusedStreams()
		{
			List<string> files = new List<string>();
			HashSet<string> made = ReadFileList();
			List<string> manifests = new List<string>(FindManifests());
			Predicate<string> isUnused = manifest => made.Contains(GetStreamName(manifest) + ".manifest") && !HasSource(GetStreamName(manifest)) && !IsReferred(manifest, manifests.ToArray());
			for (string unused = manifests.Find(isUnused); unused != null; unused = manifests.Find(isUnused))
			{
				manifests.Remove(unused);
				files.AddRange(FindStreamFiles(unused));
			}
			return files;
		}

		// Whether one of the other streams names this one
		bool IsReferred(string manifest, string[] manifests)
		{
			string reference = GetReference(manifest);
			return Array.Exists(manifests, file => file != manifest && File.ReadAllText(file, Encoding.Latin1).Contains(reference, StringComparison.Ordinal));
		}

		// How other manifests name this one: the byte 1, the path in lower case and in the code page of Windows, and a zero
		string GetReference(string manifest)
		{
			string path = Path.GetRelativePath(StaticPaths.BuiltModsPath, manifest).ToLowerInvariant();
			return "\u0001" + Encoding.Latin1.GetString(Encoding.GetEncoding(0).GetBytes(path)) + "\0";
		}

		// The name of a stream is the path of its file in the mod's folder without the extension.
		string GetStreamName(string manifest)
		{
			return Path.ChangeExtension(Path.GetRelativePath(BuiltModFolder, manifest), null);
		}

		bool HasSource(string name)
		{
			string source = Path.Combine(ModFolder, name);
			return File.Exists(source + ".xml") || File.Exists(GetFullName(source) + ".xml");
		}

		// The name without the mark for a level of detail
		string GetFullName(string name)
		{
			return IsLevelOfDetail(name) ? name.Substring(0, name.Length - 2) : name;
		}

		bool IsLevelOfDetail(string name)
		{
			return name.EndsWith("_L", StringComparison.OrdinalIgnoreCase) || name.EndsWith("_M", StringComparison.OrdinalIgnoreCase);
		}

		// Files with the assets of a stream that is not built any more
		List<string> FindLeftovers()
		{
			List<string> files = new List<string>();
			foreach (string folder in FindStreamFolders())
			{
				if (!IsStreamRoot(folder) && !File.Exists(folder + ".manifest"))
				{
					files.AddRange(FindFiles(Path.Combine(folder, "assets"), AssetPattern));
					files.AddRange(FindFiles(Path.Combine(folder, "cdata"), DataPattern));
				}
			}
			return files;
		}

		string[] FindManifests()
		{
			List<string> manifests = new List<string>();
			foreach (string folder in FindStreamFolders())
			{
				manifests.AddRange(FindFiles(folder, "*.manifest"));
			}
			return manifests.ToArray();
		}

		List<string> FindStreamFiles(string manifest)
		{
			List<string> files = new List<string>();
			foreach (string extension in streamExtensions)
			{
				string file = Path.ChangeExtension(manifest, extension);
				if (File.Exists(file))
				{
					files.Add(file);
				}
			}
			return files;
		}

		string[] FindFiles(string folder, string filter)
		{
			return Directory.Exists(folder) ? Directory.GetFiles(folder, filter) : new string[0];
		}

		// The folders that can hold streams. The data folder counts even if it is a link.
		HashSet<string> FindStreamFolders()
		{
			string data = StaticPaths.getBuiltModDataPath(Target);
			HashSet<string> folders = new HashSet<string>(StringComparer.OrdinalIgnoreCase) { BuiltModFolder, data };
			folders.UnionWith(FindFolders(BuiltModFolder));
			folders.UnionWith(FindFolders(data));
			return folders;
		}

		bool IsStreamRoot(string folder)
		{
			return folder.Equals(BuiltModFolder, StringComparison.OrdinalIgnoreCase) || folder.Equals(StaticPaths.getBuiltModDataPath(Target), StringComparison.OrdinalIgnoreCase);
		}

		// All folders in this one. What a link leads to is not a part of it.
		string[] FindFolders(string folder)
		{
			EnumerationOptions options = new EnumerationOptions();
			options.RecurseSubdirectories = true;
			options.AttributesToSkip = FileAttributes.ReparsePoint;
			return Directory.Exists(folder) ? Directory.GetDirectories(folder, "*", options) : new string[0];
		}

		object DeleteFiles(List<string> files)
		{
			DeleteFileListArguments args = new DeleteFileListArguments(files.ToArray());
			args.RaiseErrors = true;
			return args;
		}

		object DeleteFolder(string folder)
		{
			DeleteFileArguments args = new DeleteFileArguments(folder);
			args.Recursive = true;
			args.RaiseErrors = true;
			return args;
		}

		// Lines that were added to the SKUDEF by hand are kept as they are. The game reads names in UTF-8, but not every editor writes it.
		object WriteSkudef()
		{
			string file = StaticPaths.getModInstallSKUDefPath(Target, "1.0");
			string bigLine = "add-big " + Target + ".big";
			string[] oldLines = new string[0];
			Encoding encoding = new UTF8Encoding(false, true);
			if (File.Exists(file))
			{
				try
				{
					oldLines = File.ReadAllLines(file, encoding);
				}
				catch (DecoderFallbackException)
				{
					// This one takes every byte as a character and writes it back.
					bigLine = Encoding.Latin1.GetString(encoding.GetBytes(bigLine));
					encoding = Encoding.Latin1;
					oldLines = File.ReadAllLines(file, encoding);
				}
			}
			List<string> lines = new List<string>();
			lines.Add("mod-game " + options["gameversion"]);
			bool hasBig = false;
			foreach (string line in oldLines)
			{
				hasBig |= line.Trim().Equals(bigLine, StringComparison.OrdinalIgnoreCase);
				if (line.Trim() != "" && !line.StartsWith("mod-game", StringComparison.OrdinalIgnoreCase))
				{
					lines.Add(line);
				}
			}
			if (!hasBig)
			{
				lines.Add(bigLine);
			}
			WriteFileArguments args = new WriteFileArguments(file);
			args.Content = string.Join("\r\n", lines);
			args.Encoding = encoding;
			return args;
		}
	}
}
