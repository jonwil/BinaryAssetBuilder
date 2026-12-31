using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using BinaryAssetBuilder.Core;
using EALA.Metrics;

namespace BinaryAssetBuilder
{
	class BinaryAssetBuilder
	{
		private static Tracer _Tracer = Tracer.GetTracer("BinaryAssetBuilder", "BinaryAssetBuilder");

		// Loading the plugins and the schemas takes time, so a process that builds more than once keeps them.
		private static Dictionary<TargetPlatform, PluginRegistry> _PluginRegistries = new Dictionary<TargetPlatform, PluginRegistry>();

		private static Task<SchemaSet> _Schemas;

		private readonly Task<SchemaSet> _BuildSchemas;

		private PluginRegistry _PluginRegistry;

		private VerifierPluginRegistry _VerifierPluginRegistry;

		private ISessionCache _cache = new SessionCache();

		public static MetricDescriptor[] _Descriptors = new MetricDescriptor[]
		{
			MetricManager.GetDescriptor("BAB.MapName", MetricType.Name, "Map name"),
			MetricManager.GetDescriptor("BAB.ProcessingTime", MetricType.Duration, "Total processing time"),
			MetricManager.GetDescriptor("BAB.FilesProcessedCount", MetricType.Count, "Number of files processed"),
			MetricManager.GetDescriptor("BAB.InstancesProcessedCount", MetricType.Count, "Number of instances processed"),
			MetricManager.GetDescriptor("BAB.InstancesCopiedFromCacheCount", MetricType.Count, "Number of instances copied from cache"),
			MetricManager.GetDescriptor("BAB.InstancesCompiledCount", MetricType.Count, "Number of instances compiled"),
			MetricManager.GetDescriptor("BAB.FilesParsedCount", MetricType.Count, "Number of files parsed"),
			MetricManager.GetDescriptor("BAB.SessionCacheSize", MetricType.Size, "Size of session cache"),
			MetricManager.GetDescriptor("BAB.MaxMemorySize", MetricType.Size, "Maximum allocated memory"),
			MetricManager.GetDescriptor("BAB.StartupTime", MetricType.Duration, "Startup time"),
			MetricManager.GetDescriptor("BAB.SessionSerialization", MetricType.Duration, "Session Serialization time"),
			MetricManager.GetDescriptor("BAB.ShutdownTime", MetricType.Duration, "Shutdown time"),
			MetricManager.GetDescriptor("BAB.DocumentProcessingTime", MetricType.Duration, "Document processing time"),
			MetricManager.GetDescriptor("BAB.NetworkCacheEnabled", MetricType.Enabled, "Network cache enabled"),
			MetricManager.GetDescriptor("BAB.SessionCacheEnabled", MetricType.Enabled, "Session cache enabled"),
			MetricManager.GetDescriptor("BAB.LinkedStreamsEnabled", MetricType.Enabled, "Linked streams enabled"),
			MetricManager.GetDescriptor("BAB.InstanceProcessingTime", MetricType.Duration, "Instance Processing Time"),
			MetricManager.GetDescriptor("BAB.OutputPrepTime", MetricType.Duration, "Output Preparation Time"),
			MetricManager.GetDescriptor("BAB.PrepSourceTime", MetricType.Duration, "Prepare Sources Time"),
			MetricManager.GetDescriptor("BAB.ProcIncludesTime", MetricType.Duration, "Include Processing Time"),
			MetricManager.GetDescriptor("BAB.ValidateTime", MetricType.Duration, "Validation Time"),
			MetricManager.GetDescriptor("BAB.BuildSuccessful", MetricType.Success, "Build completed successfully")
		};

		private DateTime _StartTime = DateTime.Now;

		public static GUIBuildOutput _BuildWindow = null;

		private int _RunResult;

		private TimeSpan _CacheSerializationTime;

		public static string GetApplicationVersionString()
		{
			Assembly assembly = Assembly.GetEntryAssembly();
			object[] attributes = null;
			string title = "";
			attributes = assembly.GetCustomAttributes(typeof(AssemblyTitleAttribute), true);
			if (attributes.Length != 0)
			{
				title = (attributes[0] as AssemblyTitleAttribute).Title;
			}
			string version = assembly.GetName().Version.ToString(3);
			string copyright = "";
			attributes = assembly.GetCustomAttributes(typeof(AssemblyCopyrightAttribute), true);
			if (attributes.Length != 0)
			{
				copyright = (attributes[0] as AssemblyCopyrightAttribute).Copyright;
			}
			return string.Format("{0} {1}\n{2}\n", title, version, copyright);
		}

		public BinaryAssetBuilder()
		{
			_BuildSchemas = LoadSchemas();
			TargetPlatform platform = Settings.Current.TargetPlatform;
			if (!_PluginRegistries.TryGetValue(platform, out _PluginRegistry))
			{
				_PluginRegistry = new PluginRegistry(Settings.Current.Plugins, platform);
				_PluginRegistries.Add(platform, _PluginRegistry);
			}
			// These remember what they have seen in a build, so the next one needs new ones.
			_VerifierPluginRegistry = new VerifierPluginRegistry(Settings.Current.VerifierPlugins, platform);
		}

		// Loads the plugins and the schemas for the builds that follow.
		public static void Preload()
		{
			new BinaryAssetBuilder();
		}

		// Loads the schemas in another thread. The build does what it can without them meanwhile.
		private static Task<SchemaSet> LoadSchemas()
		{
			Settings settings = Settings.Current;
			// Linked patch streams are always sorted (see PrepareOutputInstances), which takes the dependencies.
			bool countDependencies = settings.StableSort || settings.LinkedStreams;
			if (_Schemas == null)
			{
				_Schemas = Task.Run(() => new SchemaSet(settings, countDependencies));
			}
			else
			{
				_Schemas = _Schemas.ContinueWith(delegate(Task<SchemaSet> last)
				{
					if (last.IsFaulted)
					{
						return new SchemaSet(settings, countDependencies);
					}
					last.Result.ReloadIfChanged(settings, countDependencies);
					return last.Result;
				}, TaskScheduler.Default);
			}
			return _Schemas;
		}

		// An error in the schemas comes before any other.
		private Exception GetFirstError(Exception error)
		{
			try
			{
				_BuildSchemas.GetAwaiter().GetResult();
				return error;
			}
			catch (Exception schemaError)
			{
				return schemaError;
			}
		}

		public void GuiTraceWriter(string source, TraceEventType eventType, string message)
		{
			BaseTraceWriter(source, eventType, message);
			_BuildWindow.Write(source, eventType, message);
		}

		public void BaseTraceWriter(string source, TraceEventType eventType, string message)
		{
			if (eventType == TraceEventType.Information || eventType == TraceEventType.Verbose)
			{
				Console.WriteLine("[{0}] {1}", DateTime.Now - _StartTime, message);
			}
			else
			{
				Console.WriteLine("[{0}] {1}: {2}", DateTime.Now - _StartTime, eventType, message);
			}
		}

		public void DoBuildData()
		{
			try
			{
				MetricManager.OpenSession();
				_StartTime = DateTime.Now;
				_Tracer.Message("BinaryAssetBuilder started");
				MetricManager.Enabled = false;
				DocumentProcessor.Reset();
				HashProvider.InitializeStringHashes(Game.Current.HasSingleStringHashTable ? Settings.Current.IntermediateOutputDirectory : Settings.Current.SessionCacheDirectory);
				MetricManager.Submit("BAB.SessionCacheEnabled", Settings.Current.SessionCache);
				InitializeSessionCache();
				bool success = false;
				DocumentProcessor processor = new DocumentProcessor(Settings.Current, _PluginRegistry, _VerifierPluginRegistry, _BuildSchemas);
				processor.Cache = _cache;
				processor.ProcessDocument(Settings.Current.InputPath, true, true, out success);
				MetricManager.Enabled = false;
				Settings.Current.SingleFile = true;
				Settings.Current.BuildCache = false;
				if (Settings.Current.OutputAssetReport)
				{
					AssetReport.Close();
				}
				HashProvider.FinalizeStringHashes();
				if (Settings.Current.OutputStringHashes)
				{
					BuildStringHashes();
				}
				if (Settings.Current.SessionCache && (success || Settings.Current.PartialSessionCache) && !Settings.Current.FreezeSessionCache)
				{
					DateTime saveStart = DateTime.Now;
					_cache.SaveCache(Settings.Current.CompressedSessionCache);
					_CacheSerializationTime += DateTime.Now - saveStart;
					MetricManager.Submit("BAB.SessionSerialization", _CacheSerializationTime);
				}
				_Tracer.Message("BinaryAssetBuilder complete");
				processor.OutputTypeCompileTimes();
			}
			catch (Exception e)
			{
				_RunResult = -1;
				e = GetFirstError(e);
				if (e.GetType() == typeof(BinaryAssetBuilderException))
				{
					((BinaryAssetBuilderException)e).Trace(_Tracer);
				}
				else if (e is IOException || e is UnauthorizedAccessException)
				{
					_Tracer.TraceError(e.Message);
					_Tracer.TraceData(e.ToString());
				}
				else
				{
					_Tracer.TraceError(e.ToString());
				}
				if (Settings.Current.PauseOnError && _BuildWindow == null)
				{
					Console.WriteLine("\nPress ENTER to exit\n");
					Console.ReadLine();
				}
				if (_BuildWindow != null)
				{
					_BuildWindow.SaveAndOpenText();
				}
			}
			finally
			{
				MetricManager.CloseSession();
				if (_BuildWindow != null)
				{
					_BuildWindow.DiffThreadClose();
					_BuildWindow = null;
				}
			}
		}

		private void InitializeSessionCache()
		{
			if (Settings.Current.SessionCache)
			{
				string cacheFile = Path.Combine(Settings.Current.SessionCacheDirectory, "BinaryAssetBuilder.SessionCache.xml");
				DateTime loadStart = DateTime.Now;
				_cache.LoadCache(cacheFile);
				_CacheSerializationTime = DateTime.Now - loadStart;
				_cache.InitializeCache();
				_Tracer.TraceInfo("Session caching enabled ('{0}').", cacheFile);
			}
			else
			{
				_cache.InitializeCache();
			}
		}

		private bool BuildStringHashes()
		{
			bool success;
			string stringHashesPath = Path.Combine(HashProvider.GetOutputDirectory(), HashProvider.StringHashesFile);
			DocumentProcessor processor = new DocumentProcessor(Settings.Current, _PluginRegistry, _VerifierPluginRegistry, _BuildSchemas);
			processor.Cache = _cache;
			processor.ProcessDocument(stringHashesPath, true, false, out success);
			return success;
		}

		// Returns the exit code of the program.
		public int Run()
		{
			Tracer.TraceWrite = BaseTraceWriter;
			Tracer.SetTraceLevel(Settings.Current.TraceLevel);
			MetricManager.RemoveListeners();
			if (Settings.Current.MetricsReporting)
			{
				MetricManager.AddListener(new OutputMetricsListener());
			}
			if (Settings.Current.GuiMode)
			{
				RunInWindow();
			}
			else
			{
				DoBuildData();
			}
			return _RunResult;
		}

		// On its own, so that a build without the window does not load Windows Forms.
		private void RunInWindow()
		{
			_BuildWindow = new GUIBuildOutput();
			_BuildWindow.Show();
			Tracer.TraceWrite = GuiTraceWriter;
			Thread build = new Thread(DoBuildData);
			build.IsBackground = true;
			build.Start();
			Application.Run(_BuildWindow);
			// Closing the window stops the build. Its files get their names when they are complete, so it can end at any point.
			if (!build.Join(1000))
			{
				_RunResult = -1;
			}
		}
	}

	public class OutputMetricsListener : IMetricsListener
	{
		private List<string> m_ConsoleBuffer = new List<string>();

		private static Tracer _Tracer = Tracer.GetTracer("BinaryAssetBuilder", "Metrics");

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
