using System;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace EALABuild
{
	// A BinaryAssetBuilder that stays loaded for all the steps of a build, as loading it takes longer than most of them do.
	// It gets the arguments of a step as a line, and ends its output with a line that begins with Done.
	sealed class BuilderWorker : IDisposable
	{
		private const char Done = '\u0001';

		// It is a 32-bit program, so what earlier steps left in its memory must not get too much.
		private const long MemoryLimit = 512 * 1024 * 1024;

		private readonly Process _process = new Process();

		private readonly AutoResetEvent _finished = new AutoResetEvent(false);

		private Action<string> _writeLine;

		private int? _exitCode;

		public BuilderWorker(string file, string directory)
		{
			WorkingDirectory = directory;
			_process.StartInfo.FileName = file;
			_process.StartInfo.Arguments = "/worker";
			_process.StartInfo.WorkingDirectory = directory;
			_process.StartInfo.UseShellExecute = false;
			_process.StartInfo.CreateNoWindow = true;
			_process.StartInfo.RedirectStandardInput = true;
			_process.StartInfo.RedirectStandardOutput = true;
			_process.StartInfo.RedirectStandardError = true;
			_process.StartInfo.StandardInputEncoding = new UTF8Encoding(false);
			_process.StartInfo.StandardOutputEncoding = Encoding.UTF8;
			_process.OutputDataReceived += (sender, e) => ReadLine(e.Data);
			_process.ErrorDataReceived += (sender, e) => WriteLine(e.Data);
			_process.Start();
			_process.BeginOutputReadLine();
			_process.BeginErrorReadLine();
		}

		public string WorkingDirectory { get; }

		// Whether it can do another step
		public bool IsUsable
		{
			get
			{
				_process.Refresh();
				return !_process.HasExited && _process.PrivateMemorySize64 < MemoryLimit;
			}
		}

		// Does a step and returns its exit code.
		public int Run(string[] arguments, Action<string> writeLine)
		{
			_writeLine = writeLine;
			_exitCode = null;
			try
			{
				_process.StandardInput.WriteLine(string.Join('\t', arguments));
				_process.StandardInput.Flush();
			}
			catch (IOException)
			{
				// It has ended, which the end of its output tells.
			}
			_finished.WaitOne();
			if (_exitCode == null)
			{
				_process.WaitForExit();
				_exitCode = _process.ExitCode != 0 ? _process.ExitCode : -1;
			}
			return _exitCode.Value;
		}

		public void Kill()
		{
			Kill(_process);
		}

		// Ends a program and those it has started.
		public static void Kill(Process process)
		{
			try
			{
				process.Kill(true);
			}
			catch (Exception e) when (e is InvalidOperationException || e is System.ComponentModel.Win32Exception || e is AggregateException)
			{
				// It has ended by itself, or is about to.
			}
		}

		public void Dispose()
		{
			Kill();
			// With a time limit this does not wait for the last lines, which the log may be holding up.
			_process.WaitForExit(10000);
			_process.Dispose();
		}

		private void ReadLine(string line)
		{
			if (line == null)
			{
				_finished.Set();
			}
			else if (line.Length > 0 && line[0] == Done)
			{
				_exitCode = int.Parse(line.Substring(1));
				_finished.Set();
			}
			else
			{
				WriteLine(line);
			}
		}

		private void WriteLine(string line)
		{
			Action<string> writeLine = _writeLine;
			if (line != null && writeLine != null)
			{
				writeLine(line);
			}
		}

		// Splits a command line the way a program gets it.
		public static string[] SplitArguments(string arguments)
		{
			// The first one would be the program, for which other rules apply.
			IntPtr list = CommandLineToArgvW("x " + arguments, out int count);
			if (list == IntPtr.Zero)
			{
				throw new System.ComponentModel.Win32Exception();
			}
			try
			{
				string[] result = new string[count - 1];
				for (int i = 0; i < result.Length; i++)
				{
					result[i] = Marshal.PtrToStringUni(Marshal.ReadIntPtr(list, (i + 1) * IntPtr.Size));
				}
				return result;
			}
			finally
			{
				LocalFree(list);
			}
		}

		[DllImport("shell32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
		private static extern IntPtr CommandLineToArgvW(string commandLine, out int count);

		[DllImport("kernel32.dll")]
		private static extern IntPtr LocalFree(IntPtr memory);
	}
}
