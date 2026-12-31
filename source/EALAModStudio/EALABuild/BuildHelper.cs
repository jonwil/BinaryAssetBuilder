using System;
using System.Drawing;
using System.IO;
using EALAModStudio;

namespace EALABuild
{
	// What a build script uses to run its steps.
	public class BuildHelper
	{
		private static EALABuildGUI _parent;

		private static Color _criticalColor = Color.Red;

		private static Color _errorColor = Color.DarkMagenta;

		private static Color _warningColor = Color.DarkGoldenrod;

		// The step that comes next, or -1 if there is none
		public static int CurrentStep { get; private set; }

		public static int CurrentBuildSteps { get; set; }

		public static BuildType CurrentBuildType { get; set; }

		// The name of the mod or map
		public static string BuildTarget { get; set; } = "";

		public static bool AutomaticallyResetBuildHelper { get; set; } = true;

		public static bool AutomaticallyResetBuildLog { get; set; } = true;

		// Whether the time of each step is shown
		public static bool EnableBenchmarking { get; set; } = true;

		public static string UserDataLeafName { get; private set; }

		// Colours are red, green and blue from 0 to 255.
		public static int[] CriticalColor
		{
			set
			{
				_criticalColor = ToColor(value);
				_parent.setColors(_criticalColor, _errorColor, _warningColor);
			}
		}

		public static int[] ErrorColor
		{
			set
			{
				_errorColor = ToColor(value);
				_parent.setColors(_criticalColor, _errorColor, _warningColor);
			}
		}

		public static int[] WarningColor
		{
			set
			{
				_warningColor = ToColor(value);
				_parent.setColors(_criticalColor, _errorColor, _warningColor);
			}
		}

		public static void StartBuild(BuildType typeOfBuild, string target)
		{
			if (AutomaticallyResetBuildHelper)
			{
				Reset();
				CurrentBuildType = typeOfBuild;
				BuildTarget = target;
			}
			if (AutomaticallyResetBuildLog)
			{
				_parent.resetBuildLog();
			}
			// The mods of the older two games are built from their mod.xml.
			if (typeOfBuild == BuildType.ModBuild && !GameInfo.Current.IsCnC3)
			{
				ProjectFile.Write(target);
			}
		}

		public static void DisplayLine(string line)
		{
			_parent.displayLine(line);
		}

		public static void Reset()
		{
			CurrentStep = 1;
		}

		public static void RunStep(StepType typeOfStep, object args)
		{
			_parent.runBuildStep(CurrentStep++, typeOfStep, args);
		}

		public static void SkipStep()
		{
			CurrentStep++;
		}

		public static void OnBuildComplete()
		{
			_parent.onBuildComplete();
		}

		public static int GetNextExecutableStep()
		{
			while (!IsBuildComplete() && !_parent.getScriptInterface().shouldExecuteStep(CurrentStep))
			{
				CurrentStep++;
			}
			if (IsBuildComplete())
			{
				CurrentStep = -1;
			}
			return CurrentStep;
		}

		public static bool IsBuildComplete()
		{
			return CurrentStep > CurrentBuildSteps;
		}

		public static void setBuildGUI(EALABuildGUI gui)
		{
			if (gui != null && _parent == null)
			{
				_parent = gui;
				_parent.setColors(_criticalColor, _errorColor, _warningColor);
			}
		}

		public static void setUserDataLeafName(string folder)
		{
			if (folder != null && UserDataLeafName == null)
			{
				UserDataLeafName = folder;
				StaticPaths.UserDataLeaf = folder;
			}
		}

		public static string[] getFolderNames(string directory)
		{
			return Directory.Exists(directory) ? Directory.GetDirectories(directory) : null;
		}

		private static Color ToColor(int[] value)
		{
			if (value.Length != 3)
			{
				throw new ArgumentException("Invalid color argument");
			}
			return Color.FromArgb(value[0], value[1], value[2]);
		}
	}
}
