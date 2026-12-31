using System;
using System.IO;
using System.Xml;
using System.Xml.Serialization;

namespace BinaryAssetBuilder.Core
{
	public class SettingsLoader
	{
		// Reads the assetbuilder section of the program's configuration file.
		public static Settings Load(string configurationFile)
		{
			if (!File.Exists(configurationFile))
			{
				throw new BinaryAssetBuilderException(ErrorCode.FileNotFound, "Configuration file '{0}' not found.", configurationFile);
			}
			Settings settings = null;
			try
			{
				using (XmlReader reader = XmlReader.Create(FileNameResolver.GetAddress(configurationFile)))
				{
					if (reader.ReadToFollowing("assetbuilder"))
					{
						XmlSerializer serializer = new XmlSerializer(typeof(Settings), new XmlRootAttribute("assetbuilder"));
						settings = (Settings)serializer.Deserialize(reader);
					}
				}
			}
			catch (Exception e) when (e is XmlException || e is InvalidOperationException)
			{
				throw new BinaryAssetBuilderException(e.InnerException ?? e, ErrorCode.XmlFormattingError, "Configuration file '{0}' is not valid", configurationFile);
			}
			if (settings == null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "'{0}' has no assetbuilder section.", configurationFile);
			}
			Game game = Game.FromId(settings.GameName);
			if (game == null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "The assetbuilder section of '{0}' has to name its game: game=\"TW\", \"KW\", \"RA3\", \"RA3EP1\" or \"TT\".", configurationFile);
			}
			Game.Current = game;
			return settings;
		}

		public static Settings GetSettingsForConfiguration(string configName)
		{
			Settings settings = (Settings)Settings.Current.Clone();
			SetConfiguration(settings, configName);
			return settings;
		}

		private static void SetConfiguration(Settings settings, string configName)
		{
			string artPaths = null;
			string dataPaths = null;
			string audioPaths = null;
			if (!string.IsNullOrEmpty(configName))
			{
				BuildConfiguration configuration = null;
				foreach (BuildConfiguration candidate in settings.BuildConfigurations)
				{
					if (candidate.Name.Equals(configName, StringComparison.InvariantCultureIgnoreCase))
					{
						configuration = candidate;
						break;
					}
				}
				if (configuration == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "Invalid build configuration '{0}' specified.", configName);
				}
				artPaths = configuration.ArtPaths;
				audioPaths = configuration.AudioPaths;
				dataPaths = configuration.DataPaths;
				settings.Postfix = configuration.Postfix;
				settings.StreamPostfix = configuration.GetStreamPostfix();
			}
			else
			{
				settings.Postfix = null;
			}
			if (artPaths == null)
			{
				artPaths = settings.DefaultArtPaths;
			}
			if (audioPaths == null)
			{
				audioPaths = settings.DefaultAudioPaths;
			}
			if (dataPaths == null)
			{
				dataPaths = settings.DefaultDataPaths;
			}
			if (string.IsNullOrEmpty(artPaths) || string.IsNullOrEmpty(dataPaths) || string.IsNullOrEmpty(audioPaths))
			{
				throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "No search paths for selected configuration specified.");
			}
			settings.ArtPaths = ProcessPaths(artPaths);
			settings.DataPaths = ProcessPaths(dataPaths);
			settings.AudioPaths = ProcessPaths(audioPaths);
		}

		public static void PostProcessSettings(string anchorPath)
		{
			Settings settings = Settings.Current;
			if (Path.GetFileName(anchorPath) == "running")
			{
				anchorPath = Path.GetDirectoryName(anchorPath);
			}
			if (string.IsNullOrEmpty(settings.DataRoot))
			{
				throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "Data root not set in application configuration file.");
			}
			settings.DataRoot = Path.GetFullPath(Path.Combine(anchorPath, settings.DataRoot));
			if (!string.IsNullOrEmpty(settings.InputPath))
			{
				settings.InputPath = Path.GetFullPath(settings.InputPath);
			}
			if (!Path.IsPathRooted(settings.SchemaPath))
			{
				settings.SchemaPath = Path.GetFullPath(Path.Combine(anchorPath, settings.SchemaPath));
			}
			if (string.IsNullOrEmpty(settings.OutputDirectory))
			{
				settings.OutputDirectory = Path.GetDirectoryName(settings.InputPath);
			}
			else
			{
				settings.OutputDirectory = Path.GetFullPath(settings.OutputDirectory);
			}
			if (string.IsNullOrEmpty(settings.IntermediateOutputDirectory) || !settings.LinkedStreams)
			{
				settings.IntermediateOutputDirectory = settings.OutputDirectory;
			}
			else
			{
				settings.IntermediateOutputDirectory = Path.GetFullPath(settings.IntermediateOutputDirectory);
			}
			if (settings.BuildCache && string.IsNullOrEmpty(settings.BuildCacheDirectory))
			{
				settings.BuildCacheDirectory = Path.Combine(settings.OutputDirectory, "cache");
			}
			if (string.IsNullOrEmpty(settings.SessionCacheDirectory))
			{
				settings.SessionCacheDirectory = settings.OutputDirectory;
			}
			if (settings.TargetPlatform == TargetPlatform.PlayStation3 && !Game.Current.HasPlayStation3Version)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "There is no PlayStation 3 version of {0}.", Game.Current);
			}
			settings.BigEndian = settings.TargetPlatform != TargetPlatform.Win32;
			SetConfiguration(settings, settings.BuildConfigurationName);
		}

		private static string[] ProcessPaths(string combinedPaths)
		{
			string[] paths = combinedPaths.Split(new char[] { ';' }, StringSplitOptions.RemoveEmptyEntries);
			for (int i = 0; i < paths.Length; i++)
			{
				if (paths[i] != "*")
				{
					paths[i] = Path.GetFullPath(Path.Combine(Settings.Current.DataRoot, paths[i]));
				}
			}
			return paths;
		}
	}
}
