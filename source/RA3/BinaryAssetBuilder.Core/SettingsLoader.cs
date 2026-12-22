using System;
using System.IO;

namespace BinaryAssetBuilder.Core
{
	public class SettingsLoader
	{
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
				if (configuration.AppendPostfixToStream && configuration.StreamPostfix == null && !string.IsNullOrEmpty(configuration.Postfix))
				{
					settings.StreamPostfix = "_" + configuration.Postfix;
				}
				else if (configuration.StreamPostfix == null)
				{
					settings.StreamPostfix = "";
				}
				else
				{
					settings.StreamPostfix = configuration.StreamPostfix;
				}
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
			if (settings.MonitorPaths != null)
			{
				settings.ProcessedMonitorPaths = ProcessPaths(settings.MonitorPaths);
			}
		}

		public static void PostProcessSettings(string anchorPath)
		{
			Settings settings = Settings.Current;
			if (Path.GetFileName(anchorPath) == "running")
			{
				anchorPath = Path.GetDirectoryName(anchorPath);
			}
			if (!Path.IsPathRooted(settings.DataRoot))
			{
				settings.DataRoot = Path.GetFullPath(Path.Combine(anchorPath, settings.DataRoot));
			}
			if (!Path.IsPathRooted(settings.SchemaPath))
			{
				settings.SchemaPath = Path.GetFullPath(Path.Combine(anchorPath, settings.SchemaPath));
			}
			if (string.IsNullOrEmpty(settings.OutputDirectory))
			{
				settings.OutputDirectory = Path.GetDirectoryName(settings.InputPath);
			}
			if (string.IsNullOrEmpty(settings.IntermediateOutputDirectory) || !settings.LinkedStreams)
			{
				settings.IntermediateOutputDirectory = settings.OutputDirectory;
			}
			if (settings.BuildCache && string.IsNullOrEmpty(settings.BuildCacheDirectory))
			{
				settings.BuildCacheDirectory = Path.Combine(settings.OutputDirectory, "cache");
			}
			if (settings.SessionCache && string.IsNullOrEmpty(settings.SessionCacheDirectory))
			{
				settings.SessionCacheDirectory = settings.OutputDirectory;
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
					paths[i] = ShPath.Canonicalize(Path.Combine(Settings.Current.DataRoot, paths[i]));
				}
			}
			return paths;
		}
	}
}
