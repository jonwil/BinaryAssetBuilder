using System;
using System.Collections.Generic;
using System.IO;
using System.Threading;
using System.Threading.Tasks;
using Microsoft.Win32.SafeHandles;

namespace BinaryAssetBuilder.Core
{
	// Writes asset files while the next assets are compiled. A virus scanner looks at every new file,
	// so writing thousands of small ones takes longer than making them.
	public class AssetWriter
	{
		private const long MaximumQueuedSize = 0x4000000;

		private static readonly int _ThreadCount = Math.Clamp(Environment.ProcessorCount, 2, 8);

		private static Tracer _Tracer = Tracer.GetTracer("AssetWriter", "Writes asset files");

		private readonly object _Lock = new object();

		private readonly Queue<Action> _Queue = new Queue<Action>();

		private long _QueuedSize;

		private int _RunningThreads;

		private Exception _Error;

		private readonly List<string> _Messages = new List<string>();

		// The file gets its name once it is complete. The other work, such as copying it to the cache, comes after that.
		// The error message is that of the exception the next call throws if the file cannot be written.
		public void Write(string path, byte[][] data, string errorMessage, Action afterwards)
		{
			long size = 0;
			foreach (byte[] part in data)
			{
				size += part.Length;
			}
			lock (_Lock)
			{
				while (_QueuedSize > 0 && _QueuedSize + size > MaximumQueuedSize && _Error == null)
				{
					Monitor.Wait(_Lock);
				}
				ThrowError();
				_QueuedSize += size;
				_Queue.Enqueue(() =>
				{
					try
					{
						WriteFile(path, data);
						if (afterwards != null)
						{
							afterwards();
						}
					}
					catch (Exception e)
					{
						lock (_Lock)
						{
							_Error = _Error ?? new BinaryAssetBuilderException(e, ErrorCode.InternalError, errorMessage);
						}
					}
					lock (_Lock)
					{
						_QueuedSize -= size;
						Monitor.PulseAll(_Lock);
					}
				});
				if (_RunningThreads < _ThreadCount)
				{
					_RunningThreads++;
					Task.Run(WriteQueued);
				}
			}
		}

		// Returns when all files are written. Everything that reads them has to call this first.
		public void Finish()
		{
			Wait();
			lock (_Lock)
			{
				ThrowError();
				foreach (string message in _Messages)
				{
					_Tracer.Message(message);
				}
				_Messages.Clear();
			}
		}

		// For the threads that write. The log gets its lines from the thread of the build only.
		public void AddMessage(string message)
		{
			lock (_Lock)
			{
				_Messages.Add(message);
			}
		}

		// The same after an error of the build, which is the one to report.
		public void Wait()
		{
			lock (_Lock)
			{
				while (_RunningThreads > 0)
				{
					Monitor.Wait(_Lock);
				}
			}
		}

		private void ThrowError()
		{
			if (_Error != null)
			{
				Exception error = _Error;
				_Error = null;
				throw error;
			}
		}

		private void WriteQueued()
		{
			while (true)
			{
				Action write;
				lock (_Lock)
				{
					if (_Queue.Count == 0)
					{
						_RunningThreads--;
						Monitor.PulseAll(_Lock);
						return;
					}
					write = _Queue.Dequeue();
				}
				write();
			}
		}

		private static void WriteFile(string path, byte[][] data)
		{
			string tempPath = path + ".tmp";
			using (SafeFileHandle output = File.OpenHandle(tempPath, FileMode.Create, FileAccess.Write))
			{
				RandomAccess.Write(output, Array.ConvertAll(data, part => new ReadOnlyMemory<byte>(part)), 0);
			}
			File.Move(tempPath, path, true);
		}
	}
}
