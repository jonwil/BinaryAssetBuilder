using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
using System.Threading.Tasks;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;
using BinaryAssetBuilder.Project;
using BinaryAssetBuilder.Utility;
using EALA.Metrics;

namespace BinaryAssetBuilder.Core
{
	public class AssetLocationInfo
	{
		public string AssetOutputDirectory;

		public string CustomDataOutputDirectory;

		public string[] AudioPaths;

		public string SessionCachePath;
	}

	public class DocumentProcessor
	{
		private class TypeCompileData
		{
			public TimeSpan TotalProcessTime = new TimeSpan(0);

			public TimeSpan LongestProcessTime = new TimeSpan(0);

			public uint InstancesProcessed;

			public readonly string TypeName;

			public string LongestProcessInstance = "";

			public TypeCompileData(string typeName)
			{
				TypeName = typeName;
			}
		}

		public class ProcessOptions
		{
			public string BasePatchStream;

			public string[] BaseStreamSearchPaths = new string[0];

			public StreamReference[] StreamReferences = new StreamReference[0];

			public string RelativeBasePath = "";

			public bool UsePrecompiled;

			public bool GenerateOutput;

			public string Configuration;
		}

		private static Tracer _Tracer = Tracer.GetTracer("DocumentProcessor", "Provides XML processing functionality");

		private static InstanceHandleSet _MissingReferences = new InstanceHandleSet();

		private List<string> _DocumentStack = new List<string>();

		private List<AssetDeclarationDocument> _StreamDocuments = new List<AssetDeclarationDocument>();

		private ISessionCache _Cache;

		private readonly Task<SchemaSet> _SchemaSet;

		private InstanceHandleSet _RequiredInheritFromSources = new InstanceHandleSet();

		private PluginRegistry _PluginRegistry;

		private VerifierPluginRegistry _VerifierPluginRegistry;

		private int _InstancesProcessedCount;

		private int _FilesProcessedCount;

		private int _FilesParsedCount;

		private int _InstancesCopiedFromCacheCount;

		private int _InstancesCompiledCount;

		private static TimeSpan _TotalProcInstancesTime = new TimeSpan(0);

		private static TimeSpan _TotalPrepareOutputTime = new TimeSpan(0);

		private static TimeSpan _TotalPrepareSourceTime = new TimeSpan(0);

		private static TimeSpan _TotalPostProcTime = new TimeSpan(0);

		private static TimeSpan _TotalValidateTime = new TimeSpan(0);

		private static IDictionary<uint, TypeCompileData> _TypeProcessingTime = new SortedDictionary<uint, TypeCompileData>();

		private long _MaxTotalMemory;

		private static Stack<string> _CurrentDocumentStack = new Stack<string>();

		private bool _CompilingProject;

		private Dictionary<string, string> _ProjectDefaultConfigurations;

		private IDictionary<string, AssetLocationInfo> _LastWrittenAssets = new Dictionary<string, AssetLocationInfo>();

		private AssetWriter _AssetWriter = new AssetWriter();

		public AssetWriter AssetWriter
		{
			get
			{
				return _AssetWriter;
			}
		}

		// The manifests of the streams that were built before, which other threads are loading
		private readonly Dictionary<string, Task<Manifest>> _PrecompiledManifests = new Dictionary<string, Task<Manifest>>();

		private readonly DocumentLoader _DocumentLoader;

		public DocumentLoader DocumentLoader
		{
			get
			{
				return _DocumentLoader;
			}
		}

		private AssetCompiler _AssetCompiler = new AssetCompiler();

		public AssetCompiler AssetCompiler
		{
			get
			{
				return _AssetCompiler;
			}
		}

		public ISessionCache Cache
		{
			get
			{
				return _Cache;
			}
			set
			{
				_Cache = value;
			}
		}

		public InstanceHandleSet MissingReferences
		{
			get
			{
				return _MissingReferences;
			}
		}

		public InstanceHandleSet ChangedInheritFromReferences
		{
			get
			{
				return _RequiredInheritFromSources;
			}
		}

		// Waits until the schemas are loaded.
		public SchemaSet SchemaSet
		{
			get
			{
				return _SchemaSet.GetAwaiter().GetResult();
			}
		}

		public PluginRegistry Plugins
		{
			get
			{
				return _PluginRegistry;
			}
		}

		public VerifierPluginRegistry VerifierPlugins
		{
			get
			{
				return _VerifierPluginRegistry;
			}
		}

		// Forgets the last build of this process.
		public static void Reset()
		{
			_MissingReferences.Clear();
			_CurrentDocumentStack.Clear();
			ResetTimers();
		}

		public static void ResetTimers()
		{
			_TotalProcInstancesTime = new TimeSpan(0);
			_TotalPrepareOutputTime = new TimeSpan(0);
			_TotalPrepareSourceTime = new TimeSpan(0);
			_TotalPostProcTime = new TimeSpan(0);
			_TotalValidateTime = new TimeSpan(0);
			_TypeProcessingTime = new SortedDictionary<uint, TypeCompileData>();
		}

		public DocumentProcessor(Settings settings, PluginRegistry pluginRegistry, VerifierPluginRegistry verifierPluginRegistry, Task<SchemaSet> schemaSet)
		{
			_SchemaSet = schemaSet;
			_DocumentLoader = new DocumentLoader(this);
			_PluginRegistry = pluginRegistry;
			_VerifierPluginRegistry = verifierPluginRegistry;
			if (Settings.Current.SingleFile)
			{
				_Tracer.TraceInfo("Single file mode enabled.");
				Settings.Current.BuildCache = false;
			}
			_Tracer.TraceData("Build Cache Status: {0}", Settings.Current.BuildCache ? "Active" : "Disabled");
			MetricManager.Submit("BAB.NetworkCacheEnabled", Settings.Current.BuildCache);
			if (Settings.Current.BuildCache)
			{
				_Tracer.TraceInfo("Network caching enabled ('{0}').", Settings.Current.BuildCacheDirectory);
			}
		}

		public void ProcessDocument(string fileName, bool generateOutput, bool __outputStringHashes, out bool success)
		{
			XIncludingReaderWrapper.LoadAssembly();
			ExpressionEvaluatorWrapper.LoadAssembly();
			DateTime now = DateTime.Now;
			using (MetricTimer timer = new MetricTimer("BAB.ProcessingTime"))
			{
				if (!File.Exists(fileName))
				{
					throw new BinaryAssetBuilderException(ErrorCode.InputXmlFileNotFound, "File {0} not found", fileName);
				}
				MetricManager.Submit("BAB.MapName", Path.GetFileName(Path.GetDirectoryName(fileName)));
				MetricManager.Submit("BAB.StartupTime", DateTime.Now - now);
				now = DateTime.Now;
				success = false;
				try
				{
					if (Path.GetExtension(fileName).ToLower().Equals(".babproj", StringComparison.CurrentCultureIgnoreCase))
					{
						ProcessProjectDocument(fileName, generateOutput);
					}
					else
					{
						ProcessOptions options = new ProcessOptions();
						options.GenerateOutput = generateOutput;
						options.BasePatchStream = __outputStringHashes ? Settings.Current.BasePatchStream : null;
						options.UsePrecompiled = Settings.Current.UsePrecompiled;
						ProcessDocumentInternal(fileName, fileName, null, options);
					}
					_AssetCompiler.Finish();
					_AssetWriter.Finish();
					success = true;
				}
				catch
				{
					// An asset before the error can have one of its own, which is then the one to report.
					_AssetCompiler.Finish();
					throw;
				}
				finally
				{
					_DocumentLoader.Stop();
					WaitForManifests();
					_AssetWriter.Wait();
					MetricManager.Submit("BAB.PrepSourceTime", _TotalPrepareSourceTime);
					MetricManager.Submit("BAB.ProcIncludesTime", _TotalPostProcTime);
					MetricManager.Submit("BAB.ValidateTime", _TotalValidateTime);
					MetricManager.Submit("BAB.InstanceProcessingTime", _TotalProcInstancesTime);
					MetricManager.Submit("BAB.OutputPrepTime", _TotalPrepareOutputTime);
					MetricManager.Submit("BAB.DocumentProcessingTime", DateTime.Now - now);
					now = DateTime.Now;
					MetricManager.Submit("BAB.LinkedStreamsEnabled", Settings.Current.LinkedStreams);
					MetricManager.Submit("BAB.MaxMemorySize", _MaxTotalMemory);
					MetricManager.Submit("BAB.FilesProcessedCount", _FilesProcessedCount);
					MetricManager.Submit("BAB.FilesParsedCount", _FilesParsedCount);
					MetricManager.Submit("BAB.InstancesProcessedCount", _InstancesProcessedCount);
					MetricManager.Submit("BAB.InstancesCompiledCount", _InstancesCompiledCount);
					MetricManager.Submit("BAB.InstancesCopiedFromCacheCount", _InstancesCopiedFromCacheCount);
					MetricManager.Submit("BAB.ShutdownTime", DateTime.Now - now);
					MetricManager.Submit("BAB.BuildSuccessful", success);
				}
			}
		}

		public static string CurrentDocument
		{
			get
			{
				return _CurrentDocumentStack.Peek();
			}
		}

		public void ProcessProjectDocument(string projectPath, bool generateOutput)
		{
			_CompilingProject = true;
			_ProjectDefaultConfigurations = new Dictionary<string, string>();
			Settings originalSettings = Settings.Current;
			XmlSchema schema = XmlSchema.Read(Assembly.GetExecutingAssembly().GetManifestResourceStream("BinaryAssetBuilderProject.xsd"), null);
			XmlReader reader = XmlReader.Create(FileNameResolver.GetAddress(projectPath));
			reader.Settings.Schemas.Add(schema);
			BinaryAssetBuilderProject project = null;
			try
			{
				XmlSerializer serializer = new XmlSerializer(typeof(BinaryAssetBuilderProject));
				project = serializer.Deserialize(reader) as BinaryAssetBuilderProject;
			}
			catch (InvalidOperationException e)
			{
				throw new BinaryAssetBuilderException(e.InnerException != null ? e.InnerException : e, ErrorCode.XmlFormattingError, "There is an error in '{0}'", projectPath);
			}
			finally
			{
				reader.Close();
			}
			if (project == null || project.Stream == null)
			{
				_Tracer.TraceWarning("Project '{0}' has no streams.", projectPath);
			}
			else
			{
				IDictionary<string, bool> processedStreams = new Dictionary<string, bool>();
				foreach (BinaryStream stream in project.Stream)
				{
					string path;
					if (Path.IsPathRooted(stream.Source))
					{
						path = stream.Source;
					}
					else
					{
						path = Path.Combine(Path.GetDirectoryName(projectPath), stream.Source);
					}
					path = Path.GetFullPath(path).ToLower();
					if (!File.Exists(path))
					{
						throw new BinaryAssetBuilderException(ErrorCode.InputXmlFileNotFound, "File {0} not found", path);
					}
					bool processed;
					if (processedStreams.TryGetValue(path, out processed) && processed)
					{
						_Tracer.TraceError("{0} was specified twice in {1}, skipping duplicates", path, projectPath);
						continue;
					}
					processedStreams.Add(path, true);
					if (stream.Configuration != null && stream.Configuration.Length > 0)
					{
						foreach (StreamConfiguration configuration in stream.Configuration)
						{
							UseCommandLineConfiguration(path, configuration, originalSettings);
						}
						StreamConfiguration defaultConfiguration = null;
						foreach (StreamConfiguration candidate in stream.Configuration)
						{
							if (candidate.Default)
							{
								if (defaultConfiguration != null)
								{
									_Tracer.TraceWarning("Stream {0} has multiple default configurations. Using {1}.", path, defaultConfiguration.Name);
								}
								else
								{
									defaultConfiguration = candidate;
								}
							}
						}
						if (defaultConfiguration == null)
						{
							_Tracer.TraceInfo("No default configuration specified for {0}. Using {1}", stream.Source, stream.Configuration[0].Name);
							defaultConfiguration = stream.Configuration[0];
						}
						_ProjectDefaultConfigurations[path] = defaultConfiguration.Name;
						foreach (StreamConfiguration configuration in stream.Configuration)
						{
							Settings.Current = SettingsLoader.GetSettingsForConfiguration(configuration.Name);
							Settings.Current.BuildConfigurationName = configuration.Name;
							ProcessOptions options = new ProcessOptions();
							options.GenerateOutput = true;
							options.UsePrecompiled = true;
							options.Configuration = configuration.Name;
							options.BasePatchStream = configuration.PatchStream;
							options.BaseStreamSearchPaths = configuration.BaseStreamSearchPath;
							options.RelativeBasePath = configuration.RelativeBasePath;
							if (configuration.StreamReference != null)
							{
								options.StreamReferences = configuration.StreamReference;
							}
							ProcessDocumentInternal(path, path, null, options);
							Settings.Current = originalSettings;
						}
					}
					else
					{
						_ProjectDefaultConfigurations[path] = "";
						ProcessOptions options = new ProcessOptions();
						options.GenerateOutput = true;
						options.UsePrecompiled = true;
						ProcessDocumentInternal(path, path, null, options);
					}
				}
			}
			_CompilingProject = false;
		}

		// A configuration without a name is the one of the command line. The base stream there is that of one stream only.
		private void UseCommandLineConfiguration(string path, StreamConfiguration configuration, Settings settings)
		{
			if (!string.IsNullOrEmpty(configuration.Name) || string.IsNullOrEmpty(settings.BuildConfigurationName))
			{
				return;
			}
			configuration.Name = settings.BuildConfigurationName;
			if (string.IsNullOrEmpty(configuration.PatchStream) && !string.IsNullOrEmpty(settings.BasePatchStream))
			{
				string manifestPath = Path.GetFullPath(Path.Combine(settings.OutputDirectory, GetExpectedOutputManifest(path)));
				if (manifestPath.Equals(Path.GetFullPath(settings.BasePatchStream), StringComparison.OrdinalIgnoreCase))
				{
					configuration.PatchStream = settings.BasePatchStream;
				}
			}
		}

		public AssetDeclarationDocument ProcessDocumentInternal(string logicalPath, string sourcePath, OutputManager outputManager, ProcessOptions op)
		{
			DateTime now = DateTime.Now;
			AssetDeclarationDocument document = OpenDocument(sourcePath, logicalPath, op.GenerateOutput, op.Configuration);
			if (op.GenerateOutput)
			{
				if (document.State == DocumentState.Complete)
				{
					if (_StreamDocuments.Contains(document))
					{
						return document;
					}
					// So far it was only included by another stream. Its own is still to be written.
					_Tracer.TraceInfo("Reloading 'file://{0}' for new stream", document.SourcePath);
					document.State = DocumentState.None;
					document = OpenDocument(sourcePath, logicalPath, op.GenerateOutput, op.Configuration);
				}
				if (!Settings.Current.SingleFile && string.IsNullOrEmpty(document.SourcePathFromRoot))
				{
					throw new BinaryAssetBuilderException(ErrorCode.IllegalPath, "{0} is a stream (.manifest) but does not have have {1} as its root!", sourcePath, Settings.Current.DataRoot);
				}
				string intermediateOutputDirectory = Path.GetFullPath(Path.Combine(Settings.Current.IntermediateOutputDirectory, document.SourcePathFromRoot));
				string outputDirectory = Path.GetFullPath(Path.Combine(Settings.Current.OutputDirectory, document.SourcePathFromRoot));
				outputDirectory = outputDirectory + Settings.Current.StreamPostfix + Settings.Current.CustomPostfix;
				intermediateOutputDirectory = intermediateOutputDirectory + Settings.Current.StreamPostfix + Settings.Current.CustomPostfix;
				outputManager = new OutputManager(this, document.LastOutputAssets, outputDirectory, intermediateOutputDirectory, op.BasePatchStream, op.RelativeBasePath, op.BaseStreamSearchPaths);
			}
			string fileName = Path.GetFileName(sourcePath);
			_CurrentDocumentStack.Push(string.Format("{0}:", fileName));
			if (document.State == DocumentState.Complete && document.IsLoaded && document.XmlDocument == null)
			{
				foreach (InstanceDeclaration instance in document.Instances)
				{
					if (_AssetCompiler.IsPending(instance.Handle))
					{
						continue;
					}
					BinaryAsset asset = outputManager.GetBinaryAsset(instance, false);
					if (asset != null && asset.GetLocation(AssetLocation.All, AssetLocationOption.None) == AssetLocation.None)
					{
						_Tracer.TraceInfo("Reloading 'file://{0}' for new stream", document.SourcePath);
						document.State = DocumentState.Shallow;
						break;
					}
				}
			}
			if (document.State == DocumentState.Shallow)
			{
				document.Reinitialize(outputManager);
			}
			if (!document.IsLoaded)
			{
				document.ReloadIfRequired(_RequiredInheritFromSources);
			}
			_DocumentStack.Add(sourcePath);
			document.Processing = true;
			_TotalPrepareSourceTime += DateTime.Now - now;
			ProcessIncludedDocuments(document, outputManager, op);
			if (document.State != DocumentState.Complete)
			{
				ProcessDocumentContents(document, outputManager, op, op.GenerateOutput);
			}
			document.Processing = false;
			_DocumentStack.RemoveAt(_DocumentStack.Count - 1);
			_CurrentDocumentStack.Pop();
			if (op.GenerateOutput)
			{
				_StreamDocuments.Add(document);
			}
			_MaxTotalMemory = Math.Max(_MaxTotalMemory, GC.GetTotalMemory(false));
			return document;
		}

		private void ProcessDocumentContents(AssetDeclarationDocument document, OutputManager outputManager, ProcessOptions op, bool generateOutput)
		{
			string configuration = op.Configuration;
			if (document.State != DocumentState.Loaded && !document.ValidateInheritFromSources())
			{
				document.InplaceLoad("inheritFrom source changed");
				ProcessIncludedDocuments(document, outputManager, op);
			}
			if (document.State != DocumentState.Loaded && !document.ValidateCachedDefines())
			{
				document.InplaceLoad("used definitions changed");
				ProcessIncludedDocuments(document, outputManager, op);
			}
			if (document.State == DocumentState.Loaded)
			{
				DateTime now = DateTime.Now;
				_FilesParsedCount++;
				document.ProcessExpressions();
				document.ProcessOverrides();
				document.Validate();
				_TotalValidateTime += DateTime.Now - now;
			}
			_InstancesProcessedCount += document.SelfInstances.Count;
			document.RecordStringHashes();
			document.MergeInstances();
			if (outputManager != null)
			{
				DateTime processStart = DateTime.Now;
				document.ProcessInstances(outputManager, ref _InstancesCompiledCount, ref _InstancesCopiedFromCacheCount);
				_TotalProcInstancesTime += DateTime.Now - processStart;
			}
			if (generateOutput)
			{
				DateTime finishStart = DateTime.Now;
				// There is no stream without schemas, even if it does not take them.
				_SchemaSet.GetAwaiter().GetResult();
				_AssetCompiler.Finish();
				_TotalProcInstancesTime += DateTime.Now - finishStart;
				DateTime prepareStart = DateTime.Now;
				_Tracer.Message("Resolving references: {0}", document.SourcePathFromRoot);
				document.PrepareOutputInstances(outputManager);
				_Tracer.Message("Generating stream: {0}", document.SourcePathFromRoot);
				outputManager.CommitManifest(document);
				outputManager.CleanOutput();
				document.UpdateOutputAssets(outputManager);
				if (Settings.Current.LinkedStreams)
				{
					outputManager.LinkStream(document);
				}
				if (Settings.Current.VersionFiles)
				{
					outputManager.CreateVersionFile(document, Game.Current.HasConfigurationInVersionFile ? Settings.Current.StreamPostfix + Settings.Current.CustomPostfix : Settings.Current.CustomPostfix);
				}
				outputManager.PublishManifest();
				outputManager = null;
				_Tracer.Message("{0} Stream complete", document.SourcePathFromRoot);
				_TotalPrepareOutputTime += DateTime.Now - prepareStart;
			}
			document.MakeComplete();
			document.MakeCacheable();
			Cache.SaveDocumentToCache(document.SourcePath, configuration, Settings.Current.TargetPlatform, document);
		}

		private AssetDeclarationDocument OpenDocument(string sourcePath, string logicalPath, bool generateOutput, string configuration)
		{
			if (!Path.IsPathRooted(sourcePath))
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Path for document {0} is not rooted.", sourcePath);
			}
			AssetDeclarationDocument document;
			FileHashItem hashItem;
			Cache.TryGetFile(sourcePath, configuration, Settings.Current.TargetPlatform, out hashItem);
			_DocumentLoader.FinishLoading(hashItem);
			Cache.TryGetDocument(sourcePath, configuration, Settings.Current.TargetPlatform, true, out document);
			if (document.Processing)
			{
				StringBuilder message = new StringBuilder("Illegal circular document inclusion detected. Inclusion chain as follows:");
				foreach (string path in _DocumentStack)
				{
					message.AppendFormat("\n   {0}", path);
				}
				message.AppendFormat("\n   {0}", sourcePath);
				throw new BinaryAssetBuilderException(ErrorCode.CircularDependency, message.ToString());
			}
			document.Open(this, hashItem, logicalPath, configuration);
			if (document.State != DocumentState.Complete)
			{
				_FilesProcessedCount++;
			}
			return document;
		}

		public string GetExpectedOutputManifest(string path)
		{
			string pathFromRoot = FileNameResolver.GetPathFromRoot(path);
			string manifest;
			if (pathFromRoot != null)
			{
				string directoryName = Path.GetDirectoryName(pathFromRoot);
				manifest = Path.Combine(directoryName, Path.GetFileNameWithoutExtension(path));
			}
			else
			{
				manifest = Path.GetFileNameWithoutExtension(path);
			}
			return manifest + ".manifest";
		}

		private static string GetStreamPostfix(string configurationName)
		{
			if (string.IsNullOrEmpty(configurationName))
			{
				return "";
			}
			foreach (BuildConfiguration configuration in Settings.Current.BuildConfigurations)
			{
				if (configuration.Name.Equals(configurationName, StringComparison.InvariantCultureIgnoreCase))
				{
					return configuration.GetStreamPostfix();
				}
			}
			throw new BinaryAssetBuilderException(ErrorCode.ReferencingError, "Explicitly referenced stream was not found built with configuration {0}", configurationName);
		}

		private static Manifest LoadManifest(string path, string[] baseStreamSearchPaths)
		{
			Manifest manifest = new Manifest();
			if (!manifest.Load(path, OutputManager.GetPatchSearchPaths(baseStreamSearchPaths), false))
			{
				throw new IOException("The file cannot be opened.");
			}
			return manifest;
		}

		// Begins to load the manifests that a document refers to. Those the build could write meanwhile are left alone.
		private void LoadManifestsAhead(AssetDeclarationDocument document, ProcessOptions op)
		{
			if (!op.UsePrecompiled || op.StreamReferences.Length > 0 || _CompilingProject || _StreamDocuments.Count > 0)
			{
				return;
			}
			foreach (InclusionItem inclusion in document.InclusionItems)
			{
				if (inclusion.Type == InclusionType.Reference)
				{
					string path = GetPrecompiledManifestPath(GetExpectedOutputManifest(inclusion.PhysicalPath));
					if (File.Exists(path) && !_PrecompiledManifests.ContainsKey(path))
					{
						_PrecompiledManifests.Add(path, Task.Run(() => LoadManifest(path, op.BaseStreamSearchPaths)));
					}
				}
			}
		}

		private void WaitForManifests()
		{
			foreach (Task<Manifest> loading in _PrecompiledManifests.Values)
			{
				Task.WaitAny(loading);
			}
			_PrecompiledManifests.Clear();
		}

		private static string GetPrecompiledManifestPath(string sourcePathFromRoot)
		{
			return Path.GetFullPath(Path.Combine(Settings.Current.OutputDirectory, sourcePathFromRoot));
		}

		private bool LoadPrecompiledReference(AssetDeclarationDocument parentDoc, string sourcePathFromRoot, string[] baseStreamSearchPaths)
		{
			string manifestPath = GetPrecompiledManifestPath(sourcePathFromRoot);
			if (File.Exists(manifestPath))
			{
				Manifest manifest;
				try
				{
					Task<Manifest> loading;
					manifest = _PrecompiledManifests.Remove(manifestPath, out loading) ? loading.GetAwaiter().GetResult() : LoadManifest(manifestPath, baseStreamSearchPaths);
				}
				catch (Exception ex)
				{
					// Without it the stream would be built from the XML and take the place of the game's own.
					throw new BinaryAssetBuilderException(ex, ErrorCode.ReferencingError, "Could not load {0}. If it is damaged, delete it and build again. EALAModStudio takes the game's own manifests from the installed game", manifestPath);
				}
				if (Game.Current.ChecksPrecompiledStreams && (manifest.IsLinked != Settings.Current.LinkedStreams || manifest.Version != ManifestFormat.Current.Version || manifest.IsBigEndian != Settings.Current.BigEndian || manifest.AllTypesHash != Plugins.DefaultPlugin.GetAllTypesHash()))
				{
					_Tracer.TraceWarning("Could not load precompiled manifest {0}, manifest is incompatible", manifestPath);
					return false;
				}
				if (manifest.AllTypesHash != Plugins.DefaultPlugin.GetAllTypesHash())
				{
					_Tracer.TraceWarning("The precompiled manifest {0} was made for another game or version. The game may not load what is built with it", manifestPath);
				}
				foreach (Asset asset in manifest.Assets)
				{
					InstanceDeclaration instance = new InstanceDeclaration();
					instance.InitializePrecompiled(asset);
					parentDoc.ReferenceInstances.TryAdd(instance);
				}
				return true;
			}
			_Tracer.TraceWarning("Could not load precompiled manifest {0}, file not found", manifestPath);
			return false;
		}

		private static bool IsReferenceTo(string path, string referenceName)
		{
			// "base.xml" is the end of "DATA:base.xml" and "Maps/base.xml", but not of "database.xml".
			path = path.Replace('\\', '/');
			referenceName = referenceName.Replace('\\', '/');
			if (!path.EndsWith(referenceName, StringComparison.OrdinalIgnoreCase))
			{
				return false;
			}
			int start = path.Length - referenceName.Length;
			return start == 0 || referenceName.StartsWith("/") || path[start - 1] == '/' || path[start - 1] == ':';
		}

		private void ProcessIncludedDocuments(AssetDeclarationDocument document, OutputManager outputManager, ProcessOptions op)
		{
			DateTime now = DateTime.Now;
			string configuration = op.Configuration;
			document.TentativeInstances.Clear();
			document.AllInstances.Clear();
			document.ReferenceInstances.Clear();
			document.AllDefines.Clear();
			string sourceDirectory = document.SourceDirectory;
			if (document.IsLoaded)
			{
				foreach (InstanceDeclaration selfInstance in document.SelfInstances)
				{
					if (selfInstance.InheritFromHandle != null)
					{
						_RequiredInheritFromSources.TryAdd(selfInstance.InheritFromHandle);
					}
				}
			}
			_DocumentLoader.Open(document.InclusionItems, configuration);
			LoadManifestsAhead(document, op);
			foreach (InclusionItem inclusion in document.InclusionItems)
			{
				_DocumentLoader.MoveNext();
				StreamReference matchingReference = null;
				if (inclusion.Type == InclusionType.Reference && !Settings.Current.SingleFile && Settings.Current.DataRoot == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.NoDataRootSpecified, "DataRoot must be specified if not doing /singleFile");
				}
				AssetDeclarationDocument included;
				string inclusionConfiguration = configuration;
				bool found = false;
				if (inclusion.Type == InclusionType.Reference)
				{
					foreach (StreamReference reference in op.StreamReferences)
					{
						if (IsReferenceTo(inclusion.LogicalPath, reference.ReferenceName) && (matchingReference == null || reference.ReferenceName.Length > matchingReference.ReferenceName.Length))
						{
							matchingReference = reference;
						}
					}
					if (matchingReference != null)
					{
						inclusionConfiguration = matchingReference.ReferenceConfiguration;
						_Tracer.TraceInfo("Attempting use of referenced stream {0} with configuration {1}", matchingReference.ReferenceName, matchingReference.ReferenceConfiguration);
					}
					found = Cache.TryGetDocument(inclusion.PhysicalPath, inclusionConfiguration, Settings.Current.TargetPlatform, false, out included);
					bool streamBuilt = included != null && included.State == DocumentState.Complete && _StreamDocuments.Contains(included);
					if (matchingReference != null && !streamBuilt)
					{
						// The stream was not built in this run, whether or not the session cache knows it.
						string manifestPath = matchingReference.ReferenceManifest;
						if (string.IsNullOrEmpty(manifestPath))
						{
							manifestPath = Path.ChangeExtension(GetExpectedOutputManifest(inclusion.PhysicalPath), null) + GetStreamPostfix(inclusionConfiguration) + Settings.Current.CustomPostfix + ".manifest";
						}
						if (!LoadPrecompiledReference(document, manifestPath, op.BaseStreamSearchPaths))
						{
							throw new BinaryAssetBuilderException(ErrorCode.ReferencingError, "Explicitly referenced external stream not found with desired build configuration.  Halting.");
						}
						continue;
					}
					else if (!found || !streamBuilt)
					{
						string defaultConfiguration;
						if (_CompilingProject && _ProjectDefaultConfigurations.TryGetValue(inclusion.PhysicalPath.ToLower(), out defaultConfiguration))
						{
							FileHashItem hashItem = null;
							inclusionConfiguration = defaultConfiguration;
							found = Cache.TryGetFile(inclusion.PhysicalPath, inclusionConfiguration, Settings.Current.TargetPlatform, out hashItem);
							_Tracer.TraceInfo("Stream {0} references stream {1} which does not have a '{2}' configuration, using default configuration '{3}'", document.SourcePath, inclusion.LogicalPath, configuration, inclusionConfiguration);
						}
						else if (op.UsePrecompiled)
						{
							_Tracer.TraceInfo("Stream {0} references stream {1} which has not been compiled, attempting to use precompiled", document.SourcePath, inclusion.PhysicalPath);
							if (LoadPrecompiledReference(document, GetExpectedOutputManifest(inclusion.PhysicalPath), op.BaseStreamSearchPaths) || (_CompilingProject && found))
							{
								continue;
							}
						}
					}
				}
				else
				{
					found = Cache.TryGetDocument(inclusion.PhysicalPath, configuration, Settings.Current.TargetPlatform, false, out included);
				}
				if (!found)
				{
					if (Settings.Current.ErrorLevel > 0)
					{
						throw new BinaryAssetBuilderException(ErrorCode.FileNotFound, "Input file '{0}' not found (referenced from file://{1}).", inclusion.LogicalPath, document.SourcePath);
					}
					_Tracer.TraceError("Input file '{0}' not found (referenced from file://{1}). Treating it as empty.", inclusion.LogicalPath, document.SourcePath);
				}
				bool isReference = inclusion.Type == InclusionType.Reference;
				_TotalPostProcTime += DateTime.Now - now;
				ProcessOptions options = new ProcessOptions();
				options.GenerateOutput = isReference;
				options.UsePrecompiled = op.UsePrecompiled;
				options.Configuration = inclusionConfiguration;
				if (matchingReference == null)
				{
					included = ProcessDocumentInternal(inclusion.LogicalPath, inclusion.PhysicalPath, isReference ? null : outputManager, options);
					now = DateTime.Now;
					inclusion.Document = included;
					document.AllDefines.AddDefinitions(included.AllDefines);
				}
				switch (inclusion.Type)
				{
				case InclusionType.Reference:
					document.ReferenceInstances.Add(included.ReferenceInstances);
					document.ReferenceInstances.Add(included.Instances);
					break;
				case InclusionType.All:
					document.ReferenceInstances.Add(included.ReferenceInstances);
					document.AllInstances.Add(included.Instances);
					document.TentativeInstances.Add(included.TentativeInstances);
					break;
				case InclusionType.Instance:
					document.TentativeInstances.Add(included.Instances);
					document.TentativeInstances.Add(included.TentativeInstances);
					break;
				}
				included.Reset();
				_TotalPostProcTime += DateTime.Now - now;
			}
			_DocumentLoader.Close();
			foreach (InstanceDeclaration referenceInstance in document.ReferenceInstances)
			{
				InstanceDeclaration existing;
				if (document.AllInstances.TryGetValue(referenceInstance.Handle, out existing) && existing.Document == referenceInstance.Document)
				{
					document.AllInstances.Remove(existing);
				}
				if (document.TentativeInstances.TryGetValue(referenceInstance.Handle, out existing) && existing.Document == referenceInstance.Document)
				{
					document.TentativeInstances.Remove(existing);
				}
			}
			document.EvaluateDefinitions();
		}

		private void TryDeleteFile(string filePath)
		{
			if (File.Exists(filePath))
			{
				try
				{
					File.Delete(filePath);
				}
				catch (Exception innerException)
				{
					throw new BinaryAssetBuilderException(innerException, ErrorCode.LockedFile, "Unable to delete '{0}'. Make sure no other application is writing to or reading from this file while the data build is running.", filePath);
				}
			}
		}

		// Takes over an asset whose compilation was completed after the document it is in.
		public void CommitCompleted(BinaryAsset asset, AssetBuffer buffer, string document)
		{
			asset.Buffer = buffer;
			_CurrentDocumentStack.Push(document);
			asset.Commit();
			_CurrentDocumentStack.Pop();
			_InstancesCompiledCount++;
			AddLastWrittenAsset(asset);
		}

		public void AddLastWrittenAsset(BinaryAsset asset)
		{
			if (!_LastWrittenAssets.ContainsKey(asset.FileBase))
			{
				AssetLocationInfo info = new AssetLocationInfo();
				info.AssetOutputDirectory = asset.AssetOutputDirectory;
				info.CustomDataOutputDirectory = asset.CustomDataOutputDirectory;
				_LastWrittenAssets.Add(asset.FileBase, info);
			}
		}

		public AssetLocationInfo GetLastWrittenAsset(string key)
		{
			AssetLocationInfo info = null;
			_LastWrittenAssets.TryGetValue(key, out info);
			return info;
		}

		public void AddCompileTime(InstanceHandle handle, TimeSpan instanceCompileTime)
		{
			TypeCompileData data;
			if (!_TypeProcessingTime.TryGetValue(handle.TypeId, out data))
			{
				data = new TypeCompileData(handle.TypeName);
				_TypeProcessingTime.Add(handle.TypeId, data);
			}
			data.InstancesProcessed++;
			if (instanceCompileTime > data.LongestProcessTime)
			{
				data.LongestProcessTime = instanceCompileTime;
				data.LongestProcessInstance = handle.InstanceName;
			}
			data.TotalProcessTime += instanceCompileTime;
		}

		public void OutputTypeCompileTimes()
		{
			TimeSpan total = new TimeSpan(0);
			foreach (KeyValuePair<uint, TypeCompileData> pair in _TypeProcessingTime)
			{
				TypeCompileData data = pair.Value;
				_Tracer.Message("{0}:", data.TypeName);
				_Tracer.Message("      Instances Processed: {0}", data.InstancesProcessed);
				_Tracer.Message("      Total Processing Time: {0}", data.TotalProcessTime);
				_Tracer.Message("      Longest Processing Time: {0} ({1})", data.LongestProcessTime, data.LongestProcessInstance);
				_Tracer.Message("      Average Processing Time: {0} seconds", data.TotalProcessTime.TotalSeconds / data.InstancesProcessed);
				total += data.TotalProcessTime;
			}
			_Tracer.Message("Total Processing Time for All Types: {0}", total);
		}
	}
}
