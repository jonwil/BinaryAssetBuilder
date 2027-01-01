using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Threading;
using BinaryAssetBuilder;
using EALAModStudio;

namespace EALABuild
{
	// Runs the steps a build script asks for, one after the other, and tells the script how each one went.
	public class BuildRunner : EALABuildGUI
	{
		private class Step
		{
			public int Id;

			public StepType Type;

			public object Arguments;
		}

		// Ends a step that cannot go on.
		private class StepFailedException : Exception
		{
			public StepFailedException(string message)
				: base(message)
			{
			}
		}

		private const int MaximumProgramPath = 259;

		private readonly IBuildLog _log;

		private readonly EALABuildScript _script;

		private readonly Queue<Step> _steps = new Queue<Step>();

		private readonly object _processLock = new object();

		private Process _process;

		private BuilderWorker _worker;

		private volatile bool _isCancelled;

		private bool _isComplete;

		// What the programs have reported. They go on after most errors.
		private int _errorCount;

		private int _warningCount;

		private Stopwatch _buildTime;

		public BuildRunner(EALABuildScript script, IBuildLog log)
		{
			_script = script;
			_log = log;
			BuildHelper.setBuildGUI(this);
			BuildHelper.setUserDataLeafName(GameInfo.Current.UserDataLeafName);
			_script.initialize();
		}

		public Color CriticalColor { get; private set; }

		public Color ErrorColor { get; private set; }

		public Color WarningColor { get; private set; }

		// Builds the mod or map and returns whether every step succeeded.
		public bool Build(BuildType type, string target, Dictionary<string, object> options)
		{
			FileStream buildLock = null;
			_buildTime = Stopwatch.StartNew();
			_steps.Clear();
			_isCancelled = false;
			_isComplete = false;
			_errorCount = 0;
			_warningCount = 0;
			try
			{
				if (target != Path.GetFileName(target) || target.Trim('.', ' ') == "")
				{
					throw new ArgumentException(string.Format("'{0}' is not the name of a folder.", target));
				}
				buildLock = LockBuiltMods();
				BuildHelper.StartBuild(type, target);
				StartWorker();
				_log.Write(LineType.Status, string.Format("Building {0} {1} for {2}", type == BuildType.ModBuild ? "mod" : "map", target, GameInfo.Current.Title));
				if (type == BuildType.ModBuild)
				{
					_script.buildMod(target, options);
				}
				else
				{
					_script.buildMap(target, options);
				}
				while (_steps.Count > 0 && !_isCancelled)
				{
					Run(_steps.Dequeue());
				}
				if (_isCancelled)
				{
					_script.onBuildStopped();
				}
			}
			catch (Exception e)
			{
				_log.Write(LineType.Critical, "Critical: " + e.Message);
			}
			finally
			{
				StopWorker();
				buildLock?.Dispose();
			}
			if (_isCancelled)
			{
				_log.Write(LineType.Critical, "Build stopped");
			}
			return _isComplete && !_isCancelled;
		}

		// Stops the program that runs at the moment and starts no other step.
		public void Cancel()
		{
			_isCancelled = true;
			lock (_processLock)
			{
				if (_process != null)
				{
					BuilderWorker.Kill(_process);
				}
				if (_worker != null)
				{
					_worker.Kill();
				}
			}
		}

		// All builds share the streams and caches in BuiltMods.
		private static FileStream LockBuiltMods()
		{
			const int SharingViolation = 32;
			Directory.CreateDirectory(StaticPaths.BuiltModsPath);
			try
			{
				return new FileStream(Path.Combine(StaticPaths.BuiltModsPath, "EALAModStudio.lock"), FileMode.OpenOrCreate, FileAccess.Write, FileShare.None, 1, FileOptions.DeleteOnClose);
			}
			catch (IOException e) when ((e.HResult & 0xffff) == SharingViolation)
			{
				throw new IOException("Another build is running in " + StaticPaths.BuiltModsPath + ". Wait until it has ended.");
			}
		}

		public void runBuildStep(int stepId, StepType typeOfStep, object args)
		{
			_steps.Enqueue(new Step { Id = stepId, Type = typeOfStep, Arguments = args });
		}

		public void displayLine(string text)
		{
			_log.Write(LineType.Text, text);
		}

		public void resetBuildLog()
		{
			_log.Clear();
		}

		public void onBuildComplete()
		{
			_isComplete = true;
			if (_errorCount > 0)
			{
				_log.Write(LineType.Notice, string.Format("Build Completed, but with {0}{1}. What they are about can be missing in the result.",
					GetCount(_errorCount, "error"), _warningCount > 0 ? " and " + GetCount(_warningCount, "warning") : ""));
			}
			else
			{
				_log.Write(LineType.Status, "Build Completed" + (_warningCount > 0 ? " with " + GetCount(_warningCount, "warning") : ""));
			}
			if (BuildHelper.EnableBenchmarking)
			{
				_log.Write(LineType.Status, "Build time taken: " + _buildTime.Elapsed);
			}
		}

		private static string GetCount(int count, string name)
		{
			return count + " " + name + (count == 1 ? "" : "s");
		}

		public void setColors(Color critical, Color error, Color warning)
		{
			CriticalColor = critical;
			ErrorColor = error;
			WarningColor = warning;
		}

		public EALABuildScript getScriptInterface()
		{
			return _script;
		}

		private void Run(Step step)
		{
			Stopwatch time = Stopwatch.StartNew();
			bool succeeded = false;
			try
			{
				Execute(step);
				succeeded = true;
			}
			catch (Exception e) when (e is StepFailedException || e is IOException || e is UnauthorizedAccessException || e is ArgumentException || e is NotSupportedException || e is System.ComponentModel.Win32Exception)
			{
				_log.Write(LineType.Critical, e.Message);
			}
			if (_isCancelled)
			{
				return;
			}
			if (!succeeded)
			{
				_script.onStepFailure(step.Id);
				return;
			}
			if (BuildHelper.EnableBenchmarking)
			{
				_log.Write(LineType.Status, "Step time taken: " + time.Elapsed);
			}
			_script.onStepSuccess(step.Id);
		}

		private void Execute(Step step)
		{
			switch (step.Arguments)
			{
			case RunExecutableArguments arguments when step.Type == StepType.RunExecutable:
				RunExecutable(arguments);
				break;
			case CopyFileListArguments arguments when step.Type == StepType.CopyFileList:
				CopyFileList(arguments);
				break;
			case CopyFileArguments arguments when step.Type == StepType.CopyFile:
				CopyFiles(arguments);
				break;
			case DeleteFileListArguments arguments when step.Type == StepType.DeleteFileList:
				foreach (string file in arguments.FileList)
				{
					DeleteFile(file, arguments);
				}
				if (Directory.Exists(arguments.EmptyFolder))
				{
					Try(arguments.RaiseErrors, () => DeleteEmptyFolder(arguments.EmptyFolder));
				}
				break;
			case DeleteFileArguments arguments when step.Type == StepType.DeleteFiles:
				DeleteFiles(arguments);
				break;
			case CreateDirectoryArguments arguments when step.Type == StepType.CreateDirectory:
				Directory.CreateDirectory(arguments.Path);
				break;
			case WriteFileArguments arguments when step.Type == StepType.WriteFile:
				CreateFolderOf(arguments.Path);
				using (FileReplacer replacer = new FileReplacer())
				{
					File.WriteAllText(replacer.Add(arguments.Path), arguments.Content, arguments.Encoding);
					replacer.Replace();
				}
				displayLine("File written: " + arguments.Path);
				break;
			default:
				throw new StepFailedException(string.Format("Invalid arguments for step {0}, {1}", step.Id, step.Type));
			}
		}

		private static void CheckPathLength(string fileName)
		{
			int length = Path.GetFullPath(fileName).Length;
			if (length > MaximumProgramPath)
			{
				throw new StepFailedException(string.Format("{0} cannot be started, as its path has {1} characters. Windows allows {2}. Move the Mod SDK to a folder with a shorter path.", Path.GetFileName(fileName), length, MaximumProgramPath));
			}
		}

		private void RunExecutable(RunExecutableArguments arguments)
		{
			if (!File.Exists(arguments.FileName))
			{
				throw new StepFailedException("Failed to find executable: " + arguments.FileName);
			}
			CheckPathLength(arguments.FileName);
			bool hasCritical = false;
			Action<string> writeLine = line =>
			{
				LineType type = GetLineType(line);
				hasCritical |= type == LineType.Critical;
				if (type == LineType.Error)
				{
					Interlocked.Increment(ref _errorCount);
				}
				else if (type == LineType.Warning)
				{
					Interlocked.Increment(ref _warningCount);
				}
				_log.Write(type, line);
			};
			int exitCode = CanUseWorker(arguments) ? RunWorker(arguments, writeLine) : RunProcess(arguments, writeLine);
			if (!_isCancelled && (hasCritical || exitCode != 0))
			{
				throw new StepFailedException(string.Format("{0} failed with exit code {1}", Path.GetFileName(arguments.FileName), exitCode));
			}
		}

		private int RunProcess(RunExecutableArguments arguments, Action<string> writeLine)
		{
			using (Process process = new Process())
			{
				process.StartInfo.FileName = Path.GetFullPath(arguments.FileName);
				process.StartInfo.Arguments = arguments.Arguments;
				process.StartInfo.WorkingDirectory = StaticPaths.CurrentDirectory;
				process.StartInfo.UseShellExecute = arguments.CreateWindow && !arguments.RedirectOutput;
				process.StartInfo.CreateNoWindow = !arguments.CreateWindow;
				if (arguments.RedirectOutput)
				{
					process.StartInfo.RedirectStandardOutput = true;
					process.StartInfo.RedirectStandardError = true;
					DataReceivedEventHandler receive = (sender, e) =>
					{
						if (e.Data != null)
						{
							writeLine(e.Data);
						}
					};
					process.OutputDataReceived += receive;
					process.ErrorDataReceived += receive;
				}
				lock (_processLock)
				{
					if (_isCancelled)
					{
						return -1;
					}
					process.Start();
					_process = process;
				}
				if (arguments.RedirectOutput)
				{
					process.BeginOutputReadLine();
					process.BeginErrorReadLine();
				}
				process.WaitForExit();
				lock (_processLock)
				{
					_process = null;
				}
				return process.ExitCode;
			}
		}

		private static bool CanUseWorker(RunExecutableArguments arguments)
		{
			return Path.GetFullPath(arguments.FileName).Equals(Path.GetFullPath(StaticPaths.BinaryAssetBuilderPath), StringComparison.OrdinalIgnoreCase) &&
				arguments.RedirectOutput && !arguments.CreateWindow && !string.IsNullOrWhiteSpace(arguments.Arguments) && arguments.Arguments.IndexOfAny(new char[] { '\t', '\r', '\n' }) < 0;
		}

		private int RunWorker(RunExecutableArguments arguments, Action<string> writeLine)
		{
			if (_worker != null && (!_worker.IsUsable || _worker.WorkingDirectory != StaticPaths.CurrentDirectory))
			{
				StopWorker();
			}
			StartWorker();
			BuilderWorker worker = _worker;
			int exitCode = worker == null ? -1 : worker.Run(BuilderWorker.SplitArguments(arguments.Arguments), writeLine);
			if (exitCode != 0)
			{
				// It ends after a failed build. A script can go on with another step, which needs a new one.
				StopWorker();
			}
			return exitCode;
		}

		// Called at the start of a build, so that it loads while the first steps run.
		private void StartWorker()
		{
			lock (_processLock)
			{
				if (_worker == null && !_isCancelled && File.Exists(StaticPaths.BinaryAssetBuilderPath))
				{
					CheckPathLength(StaticPaths.BinaryAssetBuilderPath);
					_worker = new BuilderWorker(Path.GetFullPath(StaticPaths.BinaryAssetBuilderPath), StaticPaths.CurrentDirectory);
				}
			}
		}

		private void StopWorker()
		{
			BuilderWorker worker;
			lock (_processLock)
			{
				worker = _worker;
				_worker = null;
			}
			if (worker != null)
			{
				worker.Dispose();
			}
		}

		private static LineType GetLineType(string line)
		{
			if (line.Contains("Critical:"))
			{
				return LineType.Critical;
			}
			if (line.Contains("Error:"))
			{
				return LineType.Error;
			}
			return line.Contains("Warning:") ? LineType.Warning : LineType.Text;
		}

		private void CopyFiles(CopyFileArguments arguments)
		{
			if (!arguments.Recursive && string.IsNullOrEmpty(arguments.Filter))
			{
				CopyFile(arguments.TargetFiles, arguments.DestinationPath, arguments);
				return;
			}
			if (!Directory.Exists(arguments.TargetFiles))
			{
				Report("Invalid directory specified: " + arguments.TargetFiles, arguments.RaiseErrors);
				return;
			}
			foreach (string file in GetFiles(arguments.TargetFiles, arguments.Filter, arguments.Recursive))
			{
				CopyFile(file, Path.Combine(arguments.DestinationPath, Path.GetRelativePath(arguments.TargetFiles, file)), arguments);
			}
		}

		private void CopyFileList(CopyFileListArguments arguments)
		{
			string[] names = arguments.TargetNames ?? Array.ConvertAll(arguments.FileList, Path.GetFileName);
			string[] destinations = Array.ConvertAll(names, name => Path.Combine(arguments.DestinationPath, name));
			if (arguments.RaiseErrors && arguments.Overwrite)
			{
				Array.ForEach(destinations, CreateFolderOf);
				Copy(arguments.FileList, destinations);
				return;
			}
			for (int i = 0; i < destinations.Length; i++)
			{
				CopyFile(arguments.FileList[i], destinations[i], arguments);
			}
		}

		private void CopyFile(string file, string destination, CopyFileArguments arguments)
		{
			if (!File.Exists(file))
			{
				Report("No file found: " + file, arguments.RaiseErrors);
				return;
			}
			if (!arguments.Overwrite && File.Exists(destination))
			{
				Report("Destination file exists and cannot be overwritten: " + destination, arguments.RaiseErrors);
				return;
			}
			Try(arguments.RaiseErrors, () =>
			{
				CreateFolderOf(destination);
				Copy(new string[] { file }, new string[] { destination });
			});
		}

		// Whatever ends the build meanwhile, there is never a part of a file at a destination. The copy of a read-only file is not read-only.
		private void Copy(string[] files, string[] destinations)
		{
			List<FileStream> sources = new List<FileStream>();
			byte[] block = new byte[0x100000];
			using (FileReplacer replacer = new FileReplacer())
			{
				try
				{
					for (int i = 0; i < files.Length; i++)
					{
						string copy = replacer.Add(destinations[i]);
						// Links can make both names the same file. An open one cannot be replaced, so it does not pass for a copy.
						FileStream source = new FileStream(files[i], FileMode.Open, FileAccess.Read, FileShare.ReadWrite, 1, FileOptions.SequentialScan);
						sources.Add(source);
						using (FileStream target = new FileStream(copy, FileMode.Create, FileAccess.Write, FileShare.None, 1))
						{
							int count;
							while (!_isCancelled && (count = source.Read(block, 0, block.Length)) > 0)
							{
								target.Write(block, 0, count);
							}
						}
						File.SetLastWriteTimeUtc(copy, File.GetLastWriteTimeUtc(files[i]));
					}
					if (_isCancelled)
					{
						return;
					}
					replacer.Replace();
				}
				finally
				{
					sources.ForEach(source => source.Dispose());
				}
			}
			for (int i = 0; i < files.Length; i++)
			{
				displayLine("File copied: " + files[i] + " to " + destinations[i]);
			}
		}

		private void DeleteFiles(DeleteFileArguments arguments)
		{
			if (!string.IsNullOrEmpty(arguments.Filter))
			{
				if (!Directory.Exists(arguments.Path))
				{
					Report("Invalid folder: " + arguments.Path, arguments.RaiseErrors);
					return;
				}
				foreach (string file in GetFiles(arguments.Path, arguments.Filter, arguments.Recursive))
				{
					DeleteFile(file, arguments);
				}
			}
			else if (arguments.Recursive)
			{
				if (!Directory.Exists(arguments.Path))
				{
					Report("Invalid directory specified: " + arguments.Path, arguments.RaiseErrors);
					return;
				}
				Try(arguments.RaiseErrors, () =>
				{
					Directory.Delete(arguments.Path, true);
					displayLine("Deleted folder: " + arguments.Path);
				});
			}
			else if (File.Exists(arguments.Path))
			{
				DeleteFile(arguments.Path, arguments);
			}
			else
			{
				Report("No file found: " + arguments.Path, arguments.RaiseErrors);
			}
		}

		private void DeleteFile(string file, DeleteFileArguments arguments)
		{
			Try(arguments.RaiseErrors, () =>
			{
				File.Delete(file);
				displayLine("Deleted file: " + file);
			});
		}

		// Returns whether the folder is gone. What a link leads to is not looked at.
		private static bool DeleteEmptyFolder(string folder)
		{
			if ((File.GetAttributes(folder) & FileAttributes.ReparsePoint) != 0)
			{
				return false;
			}
			bool isEmpty = Directory.GetFiles(folder).Length == 0;
			foreach (string child in Directory.GetDirectories(folder))
			{
				isEmpty &= DeleteEmptyFolder(child);
			}
			if (isEmpty)
			{
				Directory.Delete(folder);
			}
			return isEmpty;
		}

		private static string[] GetFiles(string folder, string filter, bool isRecursive)
		{
			return Directory.GetFiles(folder, string.IsNullOrEmpty(filter) ? "*" : filter, isRecursive ? SearchOption.AllDirectories : SearchOption.TopDirectoryOnly);
		}

		private static void CreateFolderOf(string file)
		{
			string folder = Path.GetDirectoryName(file);
			if (!string.IsNullOrEmpty(folder))
			{
				Directory.CreateDirectory(folder);
			}
		}

		private void Try(bool raiseErrors, Action action)
		{
			try
			{
				action();
			}
			catch (Exception e) when (e is IOException || e is UnauthorizedAccessException)
			{
				Report(e.Message, raiseErrors);
			}
		}

		private void Report(string message, bool isFailure)
		{
			if (isFailure)
			{
				throw new StepFailedException(message);
			}
			displayLine(message);
		}
	}
}
