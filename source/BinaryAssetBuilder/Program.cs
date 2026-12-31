using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;
using System.Threading;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder
{
	static class Program
	{
		private const string WorkerOption = "/worker";

		// Begins the line that ends the output of a build in a worker. The exit code follows it.
		private const string WorkerDone = "\u0001";

		private static Settings _Configuration;

		private static bool _IsWorker;

		[STAThread]
		private static int Main(string[] args)
		{
			// Numbers and case conversions must not depend on the language of Windows.
			CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;
			CultureInfo.DefaultThreadCurrentCulture = CultureInfo.InvariantCulture;
			// Text files without a mark for their encoding are in the code page of Windows.
			Encoding.RegisterProvider(CodePagesEncodingProvider.Instance);
			return args.Length == 1 && args[0] == WorkerOption ? RunBuilds() : Run(args);
		}

		// Builds what the lines of the standard input ask for, each the arguments of one build with tabs between them. EALAModStudio
		// uses this for the steps of a mod, as only the first one then has to load the program, the compilers and the schemas.
		private static int RunBuilds()
		{
			_IsWorker = true;
			UTF8Encoding encoding = new UTF8Encoding(false);
			Console.SetOut(new StreamWriter(Console.OpenStandardOutput(), encoding) { AutoFlush = true });
			StreamReader input = new StreamReader(Console.OpenStandardInput(), encoding);
			Preload();
			int exitCode = 0;
			string line;
			// Nothing is built with what a failed build may have left behind.
			while (exitCode == 0 && (line = input.ReadLine()) != null)
			{
				exitCode = Run(line.Split('\t'));
				Console.WriteLine("{0}{1}", WorkerDone, exitCode);
			}
			return exitCode;
		}

		// Loads what every build needs before the first one is asked for.
		private static void Preload()
		{
			try
			{
				Settings.Current = (Settings)GetConfiguration().Clone();
				Settings.Current.LinkedStreams = true;
				SettingsLoader.PostProcessSettings(ProgramDirectory);
				BinaryAssetBuilder.Preload();
			}
			catch (Exception)
			{
				// The build runs into the same error and reports it.
			}
		}

		private static string ProgramDirectory
		{
			get
			{
				return Path.TrimEndingDirectorySeparator(AppContext.BaseDirectory);
			}
		}

		private static Settings GetConfiguration()
		{
			if (_Configuration == null)
			{
				_Configuration = SettingsLoader.Load(Path.Combine(ProgramDirectory, "BinaryAssetBuilder.exe.config"));
			}
			return _Configuration;
		}

		private static int Run(string[] args)
		{
			List<Mutex> folders = new List<Mutex>();
			try
			{
				if (args.Length == 0 || args[0] == "/?")
				{
					CommandLineOptionProcessor help = new CommandLineOptionProcessor(GetConfiguration());
					Console.WriteLine(BinaryAssetBuilder.GetApplicationVersionString());
					Console.WriteLine("Usage: BinaryAssetBuilder {0}\n", help.GetCommandLineHintText());
					Console.WriteLine(help.GetCommandLineHelpText());
					return 0;
				}
				Settings.Current = (Settings)GetConfiguration().Clone();
				CommandLineOptionProcessor options = new CommandLineOptionProcessor(Settings.Current);
				string[] messages;
				if (!options.ProcessOptions(args, out messages))
				{
					Console.WriteLine(string.Join("\n", messages));
					return -1;
				}
				// The input of a worker is not the keyboard.
				Settings.Current.PauseOnError &= !_IsWorker;
				SettingsLoader.PostProcessSettings(ProgramDirectory);
				Console.WriteLine("Command Line: {0}", string.Join(" ", args));
				if (!TryReserveFolders(folders))
				{
					Console.WriteLine("Error: Another BinaryAssetBuilder is building into the same folder. Nothing was built.");
					return -1;
				}
				return new BinaryAssetBuilder().Run();
			}
			catch (Exception e)
			{
				Console.WriteLine((e is BinaryAssetBuilderException) ? "Error: " + e.Message + (e.InnerException != null ? "\n   " + e.InnerException.Message : "") : e.ToString());
				return -1;
			}
			finally
			{
				foreach (Mutex folder in folders)
				{
					folder.ReleaseMutex();
				}
			}
		}

		// Builds can run side by side as long as they do not write the same files.
		private static bool TryReserveFolders(List<Mutex> reserved)
		{
			HashSet<uint> names = new HashSet<uint>();
			foreach (string folder in new string[] { Settings.Current.OutputDirectory, Settings.Current.IntermediateOutputDirectory, Settings.Current.SessionCacheDirectory })
			{
				uint name = HashProvider.GetCaseInsensitiveSymbolHash(Path.TrimEndingDirectorySeparator(Path.GetFullPath(folder)));
				if (!names.Add(name))
				{
					continue;
				}
				Mutex mutex = new Mutex(false, string.Format("BinaryAssetBuilder.{0:x8}", name));
				bool acquired;
				try
				{
					acquired = mutex.WaitOne(0);
				}
				catch (AbandonedMutexException)
				{
					// The build that held it was stopped.
					acquired = true;
				}
				if (!acquired)
				{
					return false;
				}
				reserved.Add(mutex);
			}
			return true;
		}
	}
}
