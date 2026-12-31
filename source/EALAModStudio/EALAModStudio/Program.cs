using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;
using EALABuild;

namespace EALAModStudio
{
	static class Program
	{
		private const string DefaultScript = "defaultscript.cs";

		private static string _script = DefaultScript;

		private static string _mod;

		private static string _map;

		private static string _gameFolder;

		private static bool _help;

		private static readonly Dictionary<string, string> _options = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);

		[STAThread]
		private static int Main(string[] args)
		{
			// Names in manifests are in the code page of Windows.
			Encoding.RegisterProvider(CodePagesEncodingProvider.Instance);
			try
			{
				ParseArguments(args);
				// Everything is named from the SDK's folder, which is where this program lies.
				if (File.Exists(Path.Combine(AppContext.BaseDirectory, StaticPaths.BinaryAssetBuilderPath)))
				{
					Environment.CurrentDirectory = AppContext.BaseDirectory;
				}
				if (_gameFolder != null)
				{
					GameInfo.Current.InstallPath = _gameFolder;
				}
				if (_help)
				{
					PrintHelp();
					return 0;
				}
				if (_mod != null || _map != null)
				{
					return Build() ? 0 : 1;
				}
			}
			catch (Exception e)
			{
				Console.WriteLine("Critical: {0}", e.Message);
				return 1;
			}

			HideOwnConsole();
			Application.SetHighDpiMode(HighDpiMode.SystemAware);
			Application.EnableVisualStyles();
			Application.SetCompatibleTextRenderingDefault(false);
			Application.Run(new ModStudioUI(_script));
			return 0;
		}

		private static void ParseArguments(string[] args)
		{
			for (int i = 0; i < args.Length; i++)
			{
				string option = args[i].TrimStart('-', '/').ToLowerInvariant();
				switch (option)
				{
				case "?":
				case "h":
				case "help":
					_help = true;
					break;
				case "script":
					_script = GetValue(args, ref i);
					if (File.Exists(_script))
					{
						_script = Path.GetFullPath(_script);
					}
					break;
				case "mod":
					_mod = GetValue(args, ref i);
					break;
				case "map":
					_map = GetValue(args, ref i);
					break;
				case "game":
					_gameFolder = Path.GetFullPath(GetValue(args, ref i));
					if (!Directory.Exists(_gameFolder))
					{
						throw new DirectoryNotFoundException(string.Format("Folder {0} not found.", _gameFolder));
					}
					break;
				case "with":
					foreach (string key in GetValue(args, ref i).Split(',', StringSplitOptions.RemoveEmptyEntries))
					{
						_options[key.Trim()] = "true";
					}
					break;
				case "without":
					foreach (string key in GetValue(args, ref i).Split(',', StringSplitOptions.RemoveEmptyEntries))
					{
						_options[key.Trim()] = "false";
					}
					break;
				case "set":
					string setting = GetValue(args, ref i);
					int separator = setting.IndexOf('=');
					if (separator < 1)
					{
						throw new ArgumentException(string.Format("'{0}' is not of the form key=value.", setting));
					}
					_options[setting.Substring(0, separator).Trim()] = setting.Substring(separator + 1);
					break;
				default:
					throw new ArgumentException(string.Format("Unknown option '{0}'. See -help for more information.", args[i]));
				}
			}
			if (_mod != null && _map != null)
			{
				throw new ArgumentException("Build either a mod or a map.");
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

		private static bool Build()
		{
			EALABuildScript script = ScriptLoader.Load(_script);
			BuildRunner runner = new BuildRunner(script, new ConsoleLog());
			Console.CancelKeyPress += (sender, e) =>
			{
				e.Cancel = true;
				runner.Cancel();
			};
			BuildType type = _mod != null ? BuildType.ModBuild : BuildType.MapBuild;
			List<GUIElementData> data = _mod != null ? script.GetModBuildGUIData() : script.GetMapBuildGUIData();
			if (data == null)
			{
				throw new NotSupportedException(string.Format("{0} does not build maps.", _script));
			}
			return runner.Build(type, _mod ?? _map, BuildOptions.Create(data, _options));
		}

		private static void PrintHelp()
		{
			Console.WriteLine("Builds mods and maps for {0}. Without -mod or -map it opens its window.", GameInfo.Current.Title);
			Console.WriteLine();
			Console.WriteLine("Usage: EALAModStudio [-mod <name> | -map <name>] [options]");
			Console.WriteLine();
			Console.WriteLine("  -mod <name>          build Mods\\<name>");
			Console.WriteLine("  -map <name>          build a map from the game's folder of maps");
			Console.WriteLine("  -with <steps>        run these steps too, for example -with civilian");
			Console.WriteLine("  -without <steps>     leave out these steps, for example -without lowlod,skudef");
			Console.WriteLine("  -set <key>=<value>   set another option, for example -set gameversion={0}", GameInfo.Current.DefaultVersion);
			Console.WriteLine("  -game <folder>       where the game is installed, if it is not found by itself");
			Console.WriteLine("  -script <file>       build script to use instead of {0}", DefaultScript);
			if (!File.Exists(_script))
			{
				return;
			}
			EALABuildScript script = ScriptLoader.Load(_script);
			new BuildRunner(script, new ConsoleLog());
			PrintOptions("mod", script.GetModBuildGUIData());
			PrintOptions("map", script.GetMapBuildGUIData());
		}

		private static void PrintOptions(string target, List<GUIElementData> data)
		{
			if (data == null)
			{
				return;
			}
			Console.WriteLine();
			Console.WriteLine("Steps and options of a {0}:", target);
			string label = "";
			foreach (GUIElementData element in data)
			{
				if (element.ControlType == GUIElementData.CheckBoxType)
				{
					Console.WriteLine("  {0,-20} {1}{2}", element.DataKey, element.LabelString, element.IsChecked ? "" : " (only with -with)");
				}
				else if (element.ControlType == GUIElementData.LabelType)
				{
					label = element.LabelString;
				}
				else
				{
					Console.WriteLine("  {0,-20} {1}{2}", element.DataKey, label, element.LabelString == "" ? "" : ", " + element.LabelString + " if not set");
				}
			}
		}

		// Windows before 11 24H2 opens a console for a program that is started from the Explorer.
		private static void HideOwnConsole()
		{
			if (GetConsoleProcessList(new uint[2], 2) == 1)
			{
				FreeConsole();
			}
		}

		[DllImport("kernel32.dll")]
		private static extern uint GetConsoleProcessList([Out] uint[] processes, uint count);

		[DllImport("kernel32.dll")]
		private static extern bool FreeConsole();
	}
}
