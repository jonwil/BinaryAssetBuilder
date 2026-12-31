using System;
using System.Collections.Generic;
using System.Runtime.ExceptionServices;
using System.Runtime.InteropServices;
using System.Threading;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	// The slow part of a compilation. A plugin that returns it with its buffer has read everything it needs from the build,
	// so it can run in another thread. The buffer is filled when it is done.
	public abstract class AssetCompletion : IDisposable
	{
		private object _Key;

		private long _MemorySize;

		private long _WorkingMemorySize;

		// Those with the same key never run at the same time, because they share something that only one thread can use.
		public object Key
		{
			get
			{
				return _Key;
			}
			set
			{
				_Key = value;
			}
		}

		// About how much memory it takes until its result is used.
		public long MemorySize
		{
			get
			{
				return _MemorySize;
			}
			set
			{
				_MemorySize = value;
			}
		}

		// About how much it takes on top of that while it runs.
		public long WorkingMemorySize
		{
			get
			{
				return _WorkingMemorySize;
			}
			set
			{
				_WorkingMemorySize = value;
			}
		}

		// After an error it is called a second time.
		public abstract void Run();

		public void Dispose()
		{
			Dispose(true);
			GC.SuppressFinalize(this);
		}

		protected virtual void Dispose(bool disposing)
		{
		}
	}

	// Has a plugin process an instance in another thread, with whatever it leaves for later.
	class InstanceCompletion : AssetCompletion
	{
		private readonly IConcurrentAssetBuilderPlugin _Plugin;

		private readonly AssetBuffer _Buffer;

		private InstanceDeclaration _Instance;

		public InstanceCompletion(IConcurrentAssetBuilderPlugin plugin, InstanceDeclaration instance, AssetBuffer buffer)
		{
			_Plugin = plugin;
			_Instance = instance.Copy();
			_Buffer = buffer;
			// The instance keeps the XML of its document in memory.
			MemorySize = instance.Document.XmlSize / instance.Document.SelfInstances.Count;
			WorkingMemorySize = MemorySize;
		}

		public override void Run()
		{
			AssetBuffer result = _Plugin.ProcessInstance(_Instance);
			if (result != null)
			{
				using (result.Completion)
				{
					if (result.Completion != null)
					{
						result.Completion.Run();
					}
				}
				_Buffer.InstanceData = result.InstanceData;
				_Buffer.RelocationData = result.RelocationData;
				_Buffer.ImportsData = result.ImportsData;
			}
			_Instance = null;
		}
	}

	// Compiles assets in other threads while the build goes on. The results are used in the order
	// of the build, and so are messages and errors: everything comes out as if one asset was compiled after another.
	// Only a build that fails can leave some finished assets from after the error in the output, for the next build to use.
	// The public methods are for the thread of the build.
	public class AssetCompiler
	{
		private class Compilation
		{
			public InstanceHandle Handle;

			public AssetCompletion Completion;

			public Action<TimeSpan> Finished;

			public FloatingPointSettings FloatingPointSettings;

			public bool Started;

			public bool Done;

			public Exception Error;

			public TimeSpan Time;

			public List<Action> Messages;

			// What the build had to say after it, which waits for the messages of this one.
			public List<Action> LaterMessages = new List<Action>();
		}

		[StructLayout(LayoutKind.Sequential)]
		private struct MemoryStatus
		{
			public int Length;
			public int MemoryLoad;
			public long TotalPhysical;
			public long AvailablePhysical;
			public long TotalPageFile;
			public long AvailablePageFile;
			public long TotalVirtual;
			public long AvailableVirtual;
			public long AvailableExtendedVirtual;
		}

		private const int MaximumPending = 256;

		private const long MaximumMemorySize = 0x10000000;

		private const long MaximumWorkingMemorySize = 0x38000000;

		private static readonly int _ThreadCount = Math.Min(Environment.ProcessorCount - 1, 16);

		private readonly object _Lock = new object();

		private readonly List<Compilation> _Pending = new List<Compilation>();

		private readonly HashSet<string> _PendingFiles = new HashSet<string>();

		private readonly HashSet<object> _UsedKeys = new HashSet<object>();

		private long _PendingMemorySize;

		private long _RunningMemorySize;

		private int _RunningThreads;

		// Those that wait for work and have not been woken for it yet
		private int _IdleThreads;

		// The one the thread of the build waits for
		private Compilation _Awaited;

		// Whether there is one that cannot start before another is done
		private bool _HasBlocked;

		private bool _Stopping;

		[DllImport("kernel32.dll")]
		private static extern bool GlobalMemoryStatusEx(ref MemoryStatus status);

		// Has the plugin compile an asset. If the plugin leaves the slow part for later, the buffer has a completion to be added here.
		public AssetBuffer Compile(IAssetBuilderPlugin plugin, InstanceDeclaration instance)
		{
			FinishCompleted();
			IConcurrentAssetBuilderPlugin concurrentPlugin = plugin as IConcurrentAssetBuilderPlugin;
			if (concurrentPlugin != null && _ThreadCount > 0)
			{
				AssetBuffer instanceBuffer = new AssetBuffer();
				instanceBuffer.Completion = new InstanceCompletion(concurrentPlugin, instance, instanceBuffer);
				return instanceBuffer;
			}
			if (_Pending.Count > 0)
			{
				List<Action> messages = new List<Action>();
				List<Action> laterMessages = Tracer.Capture(messages);
				try
				{
					AssetBuffer buffer = plugin.ProcessInstance(instance);
					laterMessages.AddRange(messages);
					return buffer;
				}
				catch (Exception)
				{
					// The assets before it come first, with errors of their own. And it may only have lacked the memory they use.
				}
				finally
				{
					Tracer.Capture(laterMessages);
				}
				Finish();
			}
			try
			{
				return plugin.ProcessInstance(instance);
			}
			catch (Exception e)
			{
				ThrowIfMemoryError(e, instance.Handle);
				throw;
			}
		}

		// The exceptions of the C++ library arrive as SEHException. The plugins throw no others that have no message.
		private static void ThrowIfMemoryError(Exception e, InstanceHandle handle)
		{
			if (e is OutOfMemoryException || e is SEHException)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "{0} could not be compiled. It needs more memory than there is.", handle.FullName);
			}
		}

		// The last argument is called in the thread of the build, with the time the completion took.
		public void Add(InstanceHandle handle, AssetCompletion completion, Action<TimeSpan> finished)
		{
			FinishCompleted();
			while (_Pending.Count > 0 && (_Pending.Count >= MaximumPending || _PendingMemorySize + completion.MemorySize > MaximumMemorySize))
			{
				FinishFirst();
			}
			Compilation compilation = new Compilation();
			compilation.Handle = handle;
			compilation.Completion = completion;
			compilation.Finished = finished;
			compilation.FloatingPointSettings = new FloatingPointSettings();
			_PendingMemorySize += completion.MemorySize;
			Tracer.Capture(compilation.LaterMessages);
			_PendingFiles.Add(handle.FileBase);
			lock (_Lock)
			{
				_Pending.Add(compilation);
				if (_IdleThreads > 0)
				{
					_IdleThreads--;
					Monitor.Pulse(_Lock);
				}
				else if (_RunningThreads < _ThreadCount)
				{
					StartThread();
				}
			}
			if (completion.WorkingMemorySize > GetWorkingMemoryLimit())
			{
				// The build does not go on beside such a big one.
				Finish();
			}
		}

		private void StartThread()
		{
			try
			{
				Thread thread = new Thread(RunPending);
				thread.IsBackground = true;
				thread.Start();
				_RunningThreads++;
			}
			catch (Exception e) when (e is OutOfMemoryException || e is ThreadStartException)
			{
				// Without memory for another thread, the ones there are do the work. The thread of the build can do it all.
			}
		}

		public bool IsPending(InstanceHandle handle)
		{
			return _PendingFiles.Count > 0 && _PendingFiles.Contains(handle.FileBase);
		}

		public void Finish(InstanceHandle handle)
		{
			while (IsPending(handle))
			{
				FinishFirst();
			}
		}

		public void Finish()
		{
			while (_Pending.Count > 0)
			{
				FinishFirst();
			}
			Stop();
		}

		private void FinishCompleted()
		{
			while (_Pending.Count > 0)
			{
				lock (_Lock)
				{
					if (!_Pending[0].Done)
					{
						return;
					}
				}
				FinishFirst();
			}
		}

		private void FinishFirst()
		{
			Compilation compilation = _Pending[0];
			try
			{
				RunUntilDone(compilation);
				if (compilation.Error != null)
				{
					// It may only have lacked the memory the others use.
					Stop();
					compilation.Started = false;
					compilation.Done = false;
					compilation.Error = null;
					Run(StartNext());
				}
				List<Action> laterMessages = Tracer.Capture(null);
				lock (_Lock)
				{
					_Pending.RemoveAt(0);
				}
				_PendingFiles.Remove(compilation.Handle.FileBase);
				_PendingMemorySize -= compilation.Completion.MemorySize;
				using (compilation.Completion)
				{
					compilation.Messages.ForEach(message => message());
					if (compilation.Error != null)
					{
						ThrowIfMemoryError(compilation.Error, compilation.Handle);
						ExceptionDispatchInfo.Capture(compilation.Error).Throw();
					}
					compilation.Finished(compilation.Time);
				}
				compilation.LaterMessages.ForEach(message => message());
				if (_Pending.Count > 0)
				{
					Tracer.Capture(laterMessages);
				}
			}
			catch
			{
				// The build ends here, so what comes after this asset is dropped.
				Stop();
				_Pending.ForEach(pending => pending.Completion.Dispose());
				_Pending.Clear();
				_PendingFiles.Clear();
				_PendingMemorySize = 0;
				Tracer.Capture(null);
				throw;
			}
		}

		// The thread of the build does its share meanwhile.
		private void RunUntilDone(Compilation compilation)
		{
			while (true)
			{
				Compilation next;
				lock (_Lock)
				{
					while ((next = compilation.Done ? null : StartNext()) == null)
					{
						if (compilation.Done)
						{
							return;
						}
						_Awaited = compilation;
						Monitor.Wait(_Lock);
						_Awaited = null;
					}
				}
				Run(next);
			}
		}

		private void WakeAll()
		{
			_IdleThreads = 0;
			_HasBlocked = false;
			Monitor.PulseAll(_Lock);
		}

		// Returns when no other thread is running.
		private void Stop()
		{
			lock (_Lock)
			{
				_Stopping = true;
				WakeAll();
				while (_RunningThreads > 0)
				{
					Monitor.Wait(_Lock);
				}
				_Stopping = false;
			}
		}

		private Compilation StartNext()
		{
			if (_Stopping)
			{
				return null;
			}
			foreach (Compilation compilation in _Pending)
			{
				AssetCompletion completion = compilation.Completion;
				if (compilation.Started)
				{
					continue;
				}
				if (completion.Key != null && _UsedKeys.Contains(completion.Key))
				{
					_HasBlocked = true;
					continue;
				}
				if (_RunningMemorySize > 0 && _RunningMemorySize + completion.WorkingMemorySize > GetWorkingMemoryLimit())
				{
					_HasBlocked = true;
					return null;
				}
				if (completion.Key != null)
				{
					_UsedKeys.Add(completion.Key);
				}
				_RunningMemorySize += completion.WorkingMemorySize;
				compilation.Started = true;
				return compilation;
			}
			return null;
		}

		private void RunPending()
		{
			while (true)
			{
				Compilation compilation;
				lock (_Lock)
				{
					while ((compilation = StartNext()) == null)
					{
						if (_Stopping)
						{
							_RunningThreads--;
							WakeAll();
							return;
						}
						_IdleThreads++;
						Monitor.Wait(_Lock);
					}
				}
				Run(compilation);
			}
		}

		private void Run(Compilation compilation)
		{
			compilation.Messages = new List<Action>();
			List<Action> laterMessages = Tracer.Capture(compilation.Messages);
			FloatingPointSettings floatingPointSettings = new FloatingPointSettings();
			DateTime start = DateTime.Now;
			try
			{
				compilation.FloatingPointSettings.Apply();
				compilation.Completion.Run();
			}
			catch (Exception e)
			{
				compilation.Error = e;
			}
			floatingPointSettings.Apply();
			compilation.Time = DateTime.Now - start;
			Tracer.Capture(laterMessages);
			lock (_Lock)
			{
				compilation.Done = true;
				_RunningMemorySize -= compilation.Completion.WorkingMemorySize;
				if (compilation.Completion.Key != null)
				{
					_UsedKeys.Remove(compilation.Completion.Key);
				}
				if (_HasBlocked || compilation == _Awaited)
				{
					WakeAll();
				}
			}
		}

		// This is a 32-bit program, so the address space is often what runs out first.
		private static long GetWorkingMemoryLimit()
		{
			MemoryStatus status = new MemoryStatus();
			status.Length = Marshal.SizeOf<MemoryStatus>();
			GlobalMemoryStatusEx(ref status);
			return Math.Min(MaximumWorkingMemorySize, Math.Min(status.AvailableVirtual, status.AvailablePhysical) / 2);
		}
	}
}
