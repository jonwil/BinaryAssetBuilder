using System;
using System.Collections.Generic;
using System.Configuration;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.Remoting;
using System.Runtime.Remoting.Channels;
using System.Runtime.Remoting.Channels.Ipc;
using System.Runtime.Remoting.Lifetime;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using BinaryAssetBuilder.Core;
using BinaryAssetBuilder.Remote;
using EALA.Metrics;

namespace BinaryAssetBuilder
{
	static class Program
	{
		// What a client process calls through the IPC channel of the resident instance.
		class ServerCommandHandler : MarshalByRefObject, IServerCommand
		{
			private TextWriter _originalConsole;

			public ServerCommandHandler()
			{
			}

			public virtual ServerState State
			{
				get
				{
					return ResidentInstance.State;
				}
			}

			public virtual void StartBuild(string[] args)
			{
				_theResidentServer.StartBuild(args);
			}

			public virtual void EndBuild()
			{
				if (_originalConsole != null)
				{
					Console.SetOut(_originalConsole);
					_originalConsole = null;
				}
			}

			public virtual void RedirectConsoleOutput()
			{
				IClientCommand client = (IClientCommand)Activator.GetObject(typeof(IClientCommand), "ipc://BinaryAssetBuilderClientChannel/ClientCommand");
				if (_originalConsole == null)
				{
					_originalConsole = Console.Out;
					TextWriter clientOutput = client.OutputHandle;
					ILease lease = (ILease)RemotingServices.GetLifetimeService(clientOutput);
					lease.Renew(TimeSpan.FromDays(31.0));
					Console.SetOut(clientOutput);
				}
				else
				{
					client.OutputHandle.WriteLine("BabServer: BinaryAssetBuilder Server instance appears to be bungled, please manually exit it from the system tray and rebuild.");
				}
			}

			public override object InitializeLifetimeService()
			{
				return null;
			}
		}

		// The one BinaryAssetBuilder process allowed at a time; when resident, it stays and builds for its clients.
		public class ResidentInstance : IDisposable
		{
			private Mutex _processSync;

			private bool _owned;

			private IpcChannel _ipcChannel;

			private BinaryAssetBuilder _bab;

			private Thread _babThread;

			private readonly object _buildLock = new object();

			private Mutex _ResidentBabReadyMutex;

			private static ServerState _state;

			private static SessionCache _theSessionCache;

			private static PathMonitor _thePathMonitor;

			public static SessionCache TheSessionCache
			{
				get
				{
					return _theSessionCache;
				}
			}

			public static PathMonitor ThePathMonitor
			{
				get
				{
					return _thePathMonitor;
				}
			}

			public ResidentInstance()
			{
				_processSync = new Mutex(true, Assembly.GetExecutingAssembly().GetName().Name, out _owned);
			}

			~ResidentInstance()
			{
				try
				{
					Release();
				}
				catch
				{
				}
			}

			public bool IsFirstInstance
			{
				get
				{
					return _owned;
				}
			}

			public static ServerState State
			{
				get
				{
					return _state;
				}
			}

			private void Release()
			{
				if (_owned)
				{
					_processSync.ReleaseMutex();
					_owned = false;
					ChannelServices.UnregisterChannel(_ipcChannel);
					_ipcChannel = null;
				}
			}

			public void Dispose()
			{
				Release();
				GC.SuppressFinalize(this);
			}

			public void CreateRemotingObjects()
			{
				_ipcChannel = new IpcChannel("BinaryAssetBuilderChannel");
				ChannelServices.RegisterChannel(_ipcChannel, false);
				RemotingConfiguration.RegisterWellKnownServiceType(typeof(ServerCommandHandler), "ServerCommand", WellKnownObjectMode.Singleton);
			}

			public void Initialize()
			{
				_state = ServerState.Loading;
				// Only a resident instance builds more than once and needs to see what changes in between.
				bool monitored = Settings.Current.Resident && Settings.Current.ProcessedMonitorPaths != null;
				_thePathMonitor = new PathMonitor(monitored ? Settings.Current.ProcessedMonitorPaths : new string[0]);
				_theSessionCache = new SessionCache();
				_bab = new BinaryAssetBuilder();
				_bab.Cache = TheSessionCache;
				_bab.Monitor = ThePathMonitor;
				if (Settings.Current.Resident)
				{
					CreateRemotingObjects();
					_ResidentBabReadyMutex = new Mutex(true, "BinaryAssetBuilderResidentReady");
				}
				_state = ServerState.Ready;
			}

			public bool SetupSettings(string[] args)
			{
				Settings configured = ConfigurationManager.GetSection("assetbuilder") as Settings;
				if (args.Length > 0 && args[0] == "/?")
				{
					CommandLineOptionProcessor helpProcessor = new CommandLineOptionProcessor(configured ?? new Settings());
					Console.WriteLine(BinaryAssetBuilder.GetApplicationVersionString());
					Console.WriteLine("Usage: BinaryAssetBuilder {0}\n", helpProcessor.GetCommandLineHintText());
					Console.WriteLine(helpProcessor.GetCommandLineHelpText(Console.LargestWindowWidth));
					return false;
				}
				if (configured == null)
				{
					throw new ApplicationException("BinaryAssetBuilder configuration not found.");
				}
				Settings.Current = (Settings)configured.Clone();
				if (args.Length != 0)
				{
					CommandLineOptionProcessor optionProcessor = new CommandLineOptionProcessor(Settings.Current);
					string[] messages;
					if (!optionProcessor.ProcessOptions(args, out messages))
					{
						Console.WriteLine(string.Join("\n", messages));
						return false;
					}
				}
				SettingsLoader.PostProcessSettings(Path.GetDirectoryName(Application.ExecutablePath));
				StringBuilder commandLine = new StringBuilder();
				foreach (string arg in args)
				{
					commandLine.AppendFormat("{0} ", arg);
				}
				Console.WriteLine("Command Line: {0}", commandLine.ToString());
				return true;
			}

			public void StartBuild(string[] args)
			{
				lock (_buildLock)
				{
					// The settings and the session cache are shared, so a build waits for the one before.
					if (_babThread != null)
					{
						_babThread.Join();
					}
					if (SetupSettings(args))
					{
						_babThread = new Thread(_bab.Run);
						_babThread.Name = "BabBuildThread";
						_babThread.CurrentCulture = CultureInfo.InvariantCulture;
						_babThread.Start();
					}
				}
			}
		}

		private static ResidentInstance _theResidentServer;

		public static SystemTrayForm _systemTrayForm;

		[STAThread]
		private static void Main(string[] args)
		{
			// Numbers and case conversions must not depend on the language of Windows.
			Thread.CurrentThread.CurrentCulture = CultureInfo.InvariantCulture;
			try
			{
				using (ResidentInstance residentServer = new ResidentInstance())
				{
					if (!residentServer.IsFirstInstance)
					{
						Console.WriteLine("Error: Another BinaryAssetBuilder is running. Nothing was built.");
						Environment.ExitCode = -1;
						return;
					}
					Application.EnableVisualStyles();
					Application.SetCompatibleTextRenderingDefault(false);
					_theResidentServer = residentServer;
					if (!residentServer.SetupSettings(args))
					{
						bool showedHelp = args.Length > 0 && args[0] == "/?";
						Environment.ExitCode = showedHelp ? 0 : -1;
						return;
					}
					residentServer.Initialize();
					if (Settings.Current.Resident)
					{
						_systemTrayForm = new SystemTrayForm();
						_systemTrayForm.Hide();
						Application.Run(_systemTrayForm);
					}
					else
					{
						residentServer.StartBuild(args);
					}
				}
			}
			catch (Exception e)
			{
				Console.WriteLine((e is BinaryAssetBuilderException) ? "Error: " + e.Message : e.ToString());
				Environment.ExitCode = -1;
			}
		}
	}

	public class OutputMetricsListner : IMetricsListener
	{
		private List<string> m_ConsoleBuffer = new List<string>();

		private static Tracer _Tracer = Tracer.GetTracer("BinaryAssetBuilder", "Metrics");

		public OutputMetricsListner()
		{
		}

		public void Open()
		{
		}

		public void Close()
		{
			foreach (string line in m_ConsoleBuffer)
			{
				_Tracer.Message(line);
			}
			m_ConsoleBuffer.Clear();
		}

		public void SubmitMetrics(Metric m)
		{
			m_ConsoleBuffer.Add(m.ToString());
		}
	}
}
