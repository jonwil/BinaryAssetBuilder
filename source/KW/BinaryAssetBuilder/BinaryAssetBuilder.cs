using System;
using System.Configuration;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder
{
	class BinaryAssetBuilder
	{
		private static Tracer _Tracer;

		private static bool _PauseOnError;

		private static GUIBuildOutput _BuildWindow;

		private static Thread _WorkThread;

		private int _RunResult;

		public static string GetApplicationVersionString()
		{
			Assembly assembly = Assembly.GetEntryAssembly();
			object[] attributes = null;
			string title = "";
			attributes = assembly.GetCustomAttributes(typeof(AssemblyTitleAttribute), true);
			if (attributes.Length != 0)
			{
				title = (attributes[0] as AssemblyTitleAttribute).Title;
			}
			string version = assembly.GetName().Version.ToString(3);
			string copyright = "";
			attributes = assembly.GetCustomAttributes(typeof(AssemblyCopyrightAttribute), true);
			if (attributes.Length != 0)
			{
				copyright = (attributes[0] as AssemblyCopyrightAttribute).Copyright;
			}
			return string.Format("{0} {1}\n{2}\n", title, version, copyright);
		}

		public BinaryAssetBuilder()
		{
		}

		public void ConsoleTraceWriter(string source, TraceEventType eventType, string message)
		{
			if (eventType == TraceEventType.Information || eventType == TraceEventType.Verbose)
			{
				Console.WriteLine(message);
			}
			else
			{
				Console.WriteLine("{0}: {1}", eventType, message);
			}
		}

		public void GuiTraceWriter(string source, TraceEventType eventType, string message)
		{
			_BuildWindow.Write(source, eventType, message);
			if (eventType == TraceEventType.Information || eventType == TraceEventType.Verbose)
			{
				Console.WriteLine(message);
			}
			else
			{
				Console.WriteLine("{0}: {1}", eventType, message);
			}
		}

		public void DoBuildData()
		{
			try
			{
				MetricManager.OpenSession();
				_Tracer.Message("BinaryAssetBuilder started");
				PluginRegistry plugins = new PluginRegistry(Settings.Current.Plugins, Settings.Current.TargetPlatform);
				VerifierPluginRegistry verifierPlugins = new VerifierPluginRegistry(Settings.Current.VerifierPlugins, Settings.Current.TargetPlatform);
				DocumentProcessor processor = new DocumentProcessor(Settings.Current, plugins, verifierPlugins);
				processor.ProcessDocument(Settings.Current.InputPath, true, true);
				DocumentProcessor stringHashesProcessor = new DocumentProcessor(Settings.Current, plugins, verifierPlugins);
				stringHashesProcessor.ProcessDocument(Path.Combine(Settings.Current.IntermediateOutputDirectory, HashProvider.StringHashesFile), true, false);
				_Tracer.Message("BinaryAssetBuilder complete");
				MetricManager.CloseSession();
			}
			catch (Exception e)
			{
				BinaryAssetBuilderException buildError = e as BinaryAssetBuilderException;
				if (buildError != null)
				{
					buildError.Trace(_Tracer);
				}
				else
				{
					_Tracer.TraceException("{0} \n\n   This is an internal error or potentially a bug.", e);
				}
				if (_PauseOnError)
				{
					if (_BuildWindow == null)
					{
						Console.WriteLine("\nPress ENTER to exit\n");
						Console.ReadLine();
					}
					else
					{
						Thread.Sleep(10000);
					}
				}
				_RunResult = -1;
				if (_BuildWindow != null)
				{
					_BuildWindow.SaveAndOpenText();
				}
			}
			finally
			{
				if (_BuildWindow != null)
				{
					_BuildWindow.DiffThreadClose();
				}
			}
		}

		public void PostProcessSettings()
		{
			Settings settings = Settings.Current;
			string applicationDirectory = Path.GetDirectoryName(GetType().Assembly.ManifestModule.FullyQualifiedName);
			if (string.IsNullOrEmpty(settings.DataRoot))
			{
				throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "Data root not set in application configuration file.");
			}
			settings.DataRoot = Path.GetFullPath(Path.Combine(applicationDirectory, settings.DataRoot));
			if (!string.IsNullOrEmpty(settings.InputPath))
			{
				settings.InputPath = Path.GetFullPath(settings.InputPath);
			}
			if (!Path.IsPathRooted(settings.SchemaPath))
			{
				settings.SchemaPath = Path.GetFullPath(Path.Combine(applicationDirectory, settings.SchemaPath));
			}
			if (string.IsNullOrEmpty(settings.OutputDirectory))
			{
				settings.OutputDirectory = Path.GetDirectoryName(settings.InputPath);
			}
			if (string.IsNullOrEmpty(settings.IntermediateOutputDirectory) || !settings.LinkedStreams)
			{
				settings.IntermediateOutputDirectory = settings.OutputDirectory;
			}
			settings.SessionCache = settings.CacheLevel > 1;
			settings.BuildCache = settings.CacheLevel > 0;
			if (settings.BuildCache && string.IsNullOrEmpty(settings.BuildCacheDirectory))
			{
				settings.BuildCacheDirectory = Path.Combine(settings.OutputDirectory, "cache");
			}
			if (settings.SessionCache && string.IsNullOrEmpty(settings.SessionCacheDirectory))
			{
				settings.SessionCacheDirectory = settings.OutputDirectory;
			}
			settings.BigEndian = settings.TargetPlatform != TargetPlatform.Win32;
			string artPaths = null;
			string dataPaths = null;
			string audioPaths = null;
			if (!string.IsNullOrEmpty(settings.BuildConfigurationName))
			{
				BuildConfiguration configuration = null;
				foreach (BuildConfiguration candidate in settings.BuildConfigurations)
				{
					if (candidate.Name.Equals(settings.BuildConfigurationName, StringComparison.InvariantCultureIgnoreCase))
					{
						configuration = candidate;
						break;
					}
				}
				if (configuration == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "Invalid build configuration '{0}' specified.", settings.BuildConfigurationName);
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
				if (string.IsNullOrEmpty(artPaths) && string.IsNullOrEmpty(dataPaths) && string.IsNullOrEmpty(audioPaths) && string.IsNullOrEmpty(settings.Postfix))
				{
					throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "No search paths or postfix for configuration {0} specified.", settings.BuildConfigurationName);
				}
			}
			else
			{
				settings.Postfix = null;
			}
			if (artPaths == null)
			{
				artPaths = Settings.Current.DefaultArtPaths;
			}
			if (audioPaths == null)
			{
				audioPaths = Settings.Current.DefaultAudioPaths;
			}
			if (dataPaths == null)
			{
				dataPaths = Settings.Current.DefaultDataPaths;
			}
			if (string.IsNullOrEmpty(artPaths) || string.IsNullOrEmpty(dataPaths) || string.IsNullOrEmpty(audioPaths))
			{
				throw new BinaryAssetBuilderException(ErrorCode.InvalidArgument, "No search paths for selected configuration specified.");
			}
			settings.ArtPaths = ProcessPaths(artPaths);
			settings.DataPaths = ProcessPaths(dataPaths);
			settings.AudioPaths = ProcessPaths(audioPaths);
		}

		private string[] ProcessPaths(string combinedPaths)
		{
			string[] paths = combinedPaths.Split(new char[] { ';' }, StringSplitOptions.RemoveEmptyEntries);
			for (int i = 0; i < paths.Length; i++)
			{
				if (paths[i] != "*")
				{
					paths[i] = ShPath.Canonicalize(Path.Combine(Settings.Current.DataRoot, paths[i]).Replace('/', '\\'));
				}
			}
			return paths;
		}

		public void Run(string[] args)
		{
			StringBuilder commandLine = new StringBuilder();
			foreach (string arg in args)
			{
				commandLine.AppendFormat("{0} ", arg);
			}
			Console.WriteLine("Command Line: {0}", commandLine.ToString());
			Tracer.TraceWrite = ConsoleTraceWriter;
			Settings.Current = ConfigurationManager.GetSection("assetbuilder") as Settings;
			if (Settings.Current == null)
			{
				throw new ApplicationException("BinaryAssetBuilder configuration not found.");
			}
			CommandLineOptionProcessor optionProcessor = new CommandLineOptionProcessor(Settings.Current);
			if (args.Length == 0 || (args.Length > 0 && args[0] == "/?"))
			{
				Console.WriteLine(GetApplicationVersionString());
				Console.WriteLine("Usage: BinaryAssetBuilder {0}\n", optionProcessor.GetCommandLineHintText());
				Console.WriteLine(optionProcessor.GetCommandLineHelpText(Console.LargestWindowWidth));
				return;
			}
			string[] messages;
			if (!optionProcessor.ProcessOptions(args, out messages))
			{
				Console.WriteLine(string.Join("\n", messages));
				_RunResult = -1;
				return;
			}
			PostProcessSettings();
			if (Settings.Current.GuiMode)
			{
				_BuildWindow = new GUIBuildOutput();
				_BuildWindow.Show();
				Tracer.TraceWrite = GuiTraceWriter;
			}
			Tracer.DefaultTraceLevel = Settings.Current.TraceLevel;
			_Tracer = Tracer.GetTracer("BinaryAssetBuilder", "Main executable");
			_Tracer.TraceInfo("Command Line: {0}", commandLine.ToString());
			_PauseOnError = Settings.Current.PauseOnError;
			if (_BuildWindow != null)
			{
				_WorkThread = new Thread(DoBuildData);
				_WorkThread.CurrentCulture = CultureInfo.InvariantCulture;
				_WorkThread.Start();
				Application.Run(_BuildWindow);
			}
			else
			{
				DoBuildData();
			}
		}

		[STAThread]
		private static int Main(string[] args)
		{
			BinaryAssetBuilder builder = null;
			// Numbers and case conversions must not depend on the language of Windows.
			Thread.CurrentThread.CurrentCulture = CultureInfo.InvariantCulture;
			try
			{
				builder = new BinaryAssetBuilder();
				if (builder == null)
				{
					Console.WriteLine("Critical failure: BinaryAssetBuilder object could not be instantiated.");
					return -1;
				}
				builder.Run(args);
			}
			catch (Exception e)
			{
				if (_Tracer != null)
				{
					_Tracer.TraceException("{0} \n\n   This is an internal error or potentially a bug.", e);
				}
				else
				{
					Console.WriteLine("{0} \n\n   This is an internal error or potentially a bug.", e);
				}
				if (_PauseOnError)
				{
					if (_BuildWindow == null)
					{
						Console.WriteLine("\nPress ENTER to exit\n");
						Console.ReadLine();
					}
					else
					{
						Thread.Sleep(10000);
					}
				}
				return -1;
			}
			return builder._RunResult;
		}
	}
}
