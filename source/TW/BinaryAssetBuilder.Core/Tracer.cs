using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Reflection;
using System.Text;
using System.Threading;

namespace BinaryAssetBuilder.Core
{
	public delegate void TraceWriteHandler(string source, TraceEventType eventType, string message);

	[Flags]
	public enum TraceKind
	{
		None = 0,
		Exception = 1,
		Assert = 2,
		Error = 4,
		Warning = 8,
		Message = 0x10,
		Info = 0x20,
		Note = 0x100,
		Method = 0x200,
		Scope = 0x400,
		Constructor = 0x800,
		Property = 0x1000,
		Data = 0x2000,
		All = 0xFFFF
	}

	public class Tracer
	{
		private class InternalTraceSource : TraceSource
		{
			public InternalTraceSource(string name)
				: base(name)
			{
			}

			protected override string[] GetSupportedAttributes()
			{
				return new string[] { "mask" };
			}
		}

		private class InternalScopedTrace : IDisposable
		{
			private Tracer _Tracer;

			private string _Text;

			public InternalScopedTrace(Tracer tracer, string text)
			{
				_Text = text;
				_Tracer = tracer;
				_Tracer.Output(TraceEventType.Verbose, "Entering: {0}", _Text);
				IndentLevel++;
			}

			public void Dispose()
			{
				IndentLevel--;
				_Tracer.Output(TraceEventType.Verbose, "Leaving: {0}", _Text);
			}
		}

		public static TraceKind[] VerbosityLevels;

		private static Dictionary<string, Tracer> _Tracers;

		public static TraceWriteHandler TraceWrite;

		public static int DefaultTraceLevel;

		private static LocalDataStoreSlot _IndentLevelStore;

		private TraceSource _TraceSource;

		private string _Name;

		private string _Description;

		private TraceKind _TraceMask;

		private bool _TraceEnabled;

		static Tracer()
		{
			VerbosityLevels = new TraceKind[]
			{
				TraceKind.None,
				TraceKind.Exception | TraceKind.Assert | TraceKind.Error | TraceKind.Warning | TraceKind.Message,
				TraceKind.Exception | TraceKind.Assert | TraceKind.Error | TraceKind.Warning | TraceKind.Message,
				(TraceKind)255,
				(TraceKind)255,
				(TraceKind)255,
				(TraceKind)511,
				(TraceKind)511,
				(TraceKind)511,
				TraceKind.All
			};
			_Tracers = new Dictionary<string, Tracer>();
			DefaultTraceLevel = 1;
			_IndentLevelStore = Thread.AllocateDataSlot();
		}

		public static Tracer GetTracer(string name, string description)
		{
			Tracer tracer = null;
			if (!_Tracers.TryGetValue(name, out tracer))
			{
				tracer = new Tracer(name, description);
				_Tracers.Add(name, tracer);
			}
			return tracer;
		}

		private static void OnWrite(string source, TraceEventType type, string message)
		{
			if (TraceWrite != null)
			{
				TraceWrite(source, type, message);
			}
		}

		private static int IndentLevel
		{
			get
			{
				int result = 0;
				object data = Thread.GetData(_IndentLevelStore);
				if (data == null)
				{
					Thread.SetData(_IndentLevelStore, 0);
				}
				else
				{
					result = (int)data;
				}
				return result;
			}
			set
			{
				Thread.SetData(_IndentLevelStore, value);
			}
		}

		private TraceKind Options
		{
			get
			{
				return _TraceMask;
			}
		}

		private TraceSource TraceSource
		{
			get
			{
				if (_TraceSource == null)
				{
					_TraceSource = new InternalTraceSource(_Name);
				}
				return _TraceSource;
			}
		}

		private void Output(TraceEventType type, string format, params object[] args)
		{
			// Text without arguments can hold braces of its own.
			string message = (args == null || args.Length == 0) ? format : string.Format(format, args);
			if (_TraceEnabled)
			{
				message = new string(' ', IndentLevel * Trace.IndentSize) + message;
			}
			OnWrite(TraceSource.Name, type, message);
		}

		private Tracer(string name, string description)
		{
			_Name = name;
			_Description = description;
			_TraceMask = VerbosityLevels[DefaultTraceLevel];
			_TraceEnabled = false;
			string enableTrace = Environment.GetEnvironmentVariable("BabEnableTrace");
			_TraceEnabled = string.Equals(enableTrace, "True", StringComparison.InvariantCultureIgnoreCase);
			if (_TraceEnabled)
			{
				string mask = TraceSource.Attributes["mask"];
				if (mask != null)
				{
					_TraceMask = (TraceKind)Enum.Parse(typeof(TraceKind), mask, true);
				}
			}
		}

		private static string GetCallingMethodInfo(string additionalInfo)
		{
			StackFrame frame = new StackFrame(2);
			MethodBase method = frame.GetMethod();
			return string.Format("{0}.{1}({2})", method.DeclaringType.Name, method.Name, additionalInfo);
		}

		public IDisposable TraceMethod()
		{
			if ((_TraceMask & TraceKind.Method) == 0)
			{
				return null;
			}
			return new InternalScopedTrace(this, GetCallingMethodInfo(string.Empty));
		}

		public IDisposable TraceMethod(string format, params object[] args)
		{
			if ((_TraceMask & TraceKind.Method) == 0)
			{
				return null;
			}
			return new InternalScopedTrace(this, GetCallingMethodInfo(string.Format(format, args)));
		}

		public void Message(string format, params object[] args)
		{
			if ((_TraceMask & TraceKind.Message) != TraceKind.None)
			{
				Output(TraceEventType.Information, format, args);
			}
		}

		public void TraceData(string format, params object[] args)
		{
			if ((_TraceMask & TraceKind.Data) != TraceKind.None)
			{
				Output(TraceEventType.Verbose, format, args);
			}
		}

		public void TraceInfo(string format, params object[] args)
		{
			if ((_TraceMask & TraceKind.Info) != TraceKind.None)
			{
				Output(TraceEventType.Information, format, args);
			}
		}

		public void TraceNote(string format, params object[] args)
		{
			if ((_TraceMask & TraceKind.Note) != TraceKind.None)
			{
				Output(TraceEventType.Verbose, format, args);
			}
		}

		public void TraceError(string format, params object[] args)
		{
			if ((_TraceMask & TraceKind.Error) != TraceKind.None)
			{
				Output(TraceEventType.Error, format, args);
			}
		}

		public void TraceWarning(string format, params object[] args)
		{
			if ((_TraceMask & TraceKind.Warning) != TraceKind.None)
			{
				Output(TraceEventType.Warning, format, args);
			}
		}

		public void TraceException(string format, params object[] args)
		{
			if ((_TraceMask & TraceKind.Exception) != TraceKind.None)
			{
				Output(TraceEventType.Critical, format, args);
			}
		}
	}
}
