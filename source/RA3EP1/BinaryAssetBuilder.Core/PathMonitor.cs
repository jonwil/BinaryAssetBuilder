using System;
using System.Collections.Generic;
using System.IO;
using System.Threading;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	public class PathMonitor
	{
		private static Tracer _Tracer = Tracer.GetTracer("PathMonitor", "Monitors paths for file changes");

		public static readonly int EventLimit = 20;

		private List<FileSystemWatcher> _Watchers;

		private List<string> _ChangedFiles;

		private int _NumEvents;

		private bool _UnrecoverableErrorOccured;

		public PathMonitor(string[] pathsToMonitor)
		{
			_ChangedFiles = new List<string>();
			_Watchers = new List<FileSystemWatcher>(pathsToMonitor.Length);
			_NumEvents = 0;
			_UnrecoverableErrorOccured = false;
			for (int i = 0; i < pathsToMonitor.Length; i++)
			{
				string path = pathsToMonitor[i];
				FileSystemWatcher watcher = new FileSystemWatcher(path);
				watcher.IncludeSubdirectories = true;
				watcher.Changed += OnChanged;
				watcher.Created += OnChanged;
				watcher.Deleted += OnChanged;
				watcher.Renamed += OnRenamed;
				watcher.Error += OnError;
				watcher.NotifyFilter = NotifyFilters.FileName | NotifyFilters.Size | NotifyFilters.LastWrite;
				watcher.EnableRaisingEvents = true;
				_Watchers.Add(watcher);
			}
		}

		private void OnChanged(object source, FileSystemEventArgs e)
		{
			lock (_ChangedFiles)
			{
				_NumEvents++;
				_ChangedFiles.Add(e.FullPath);
			}
		}

		private void OnRenamed(object source, RenamedEventArgs e)
		{
			lock (_ChangedFiles)
			{
				_NumEvents++;
				_ChangedFiles.Add(e.OldFullPath);
				_ChangedFiles.Add(e.FullPath);
			}
		}

		private void OnError(object source, ErrorEventArgs e)
		{
			_UnrecoverableErrorOccured = true;
		}

		private void Flush()
		{
			foreach (FileSystemWatcher watcher in _Watchers)
			{
				FileSystemUtils.FlushVolume(watcher.Path[0]);
			}
		}

		public void Reset()
		{
			lock (_ChangedFiles)
			{
				_NumEvents = 0;
				_ChangedFiles.Clear();
			}
		}

		public bool IsResultTrustable()
		{
			return !_UnrecoverableErrorOccured && _NumEvents < EventLimit;
		}

		public List<string> GetChangedFiles()
		{
			try
			{
				Flush();
			}
			catch (Exception ex)
			{
				_Tracer.TraceWarning("BinaryAssetBuilder was unsuccessful at flushing a monitored disk volume.\n  It is likely that another application has an open handle to this volume - please close this application or move your repository to another drive.  Path monitoring will be disabled.\n" + ex.Message);
				return new List<string>();
			}
			Thread.Sleep(100);
			lock (_ChangedFiles)
			{
				return new List<string>(_ChangedFiles);
			}
		}
	}
}
