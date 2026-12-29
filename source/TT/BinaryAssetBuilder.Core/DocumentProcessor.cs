using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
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

		[NonSerialized]
		public const uint Version = 11;

		private static Tracer _Tracer = Tracer.GetTracer("DocumentProcessor", "Provides XML processing functionality");

		private static InstanceHandleSet _MissingReferences = new InstanceHandleSet();

		private List2<string> _DocumentStack = new List2<string>();

		private List2<AssetDeclarationDocument> _StreamDocuments = new List2<AssetDeclarationDocument>();

		private ISessionCache _Cache;

		private SchemaSet _SchemaSet;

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

		private static Stack<string> _CurrentStreamStack = new Stack<string>();

		private bool _CompilingProject;

		private Dictionary<string, string> _ProjectDefaultConfigurations;

		[NonSerialized]
		private IDictionary<string, AssetLocationInfo> _LastWrittenAssets = new SortedDictionary<string, AssetLocationInfo>();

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

		public SchemaSet SchemaSet
		{
			get
			{
				return _SchemaSet;
			}
			set
			{
				_SchemaSet = value;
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

		public static void ResetTimers()
		{
			_TotalProcInstancesTime = new TimeSpan(0);
			_TotalPrepareOutputTime = new TimeSpan(0);
			_TotalPrepareSourceTime = new TimeSpan(0);
			_TotalPostProcTime = new TimeSpan(0);
			_TotalValidateTime = new TimeSpan(0);
			_TypeProcessingTime = new Dictionary<uint, TypeCompileData>();
		}

		public DocumentProcessor(Settings settings, PluginRegistry pluginRegistry, VerifierPluginRegistry verifierPluginRegistry)
		{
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
					success = true;
				}
				finally
				{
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
			XmlReader reader = XmlReader.Create(projectPath);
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
				IDictionary<string, bool> processedStreams = new SortedDictionary<string, bool>();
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

		public AssetDeclarationDocument ProcessDocumentInternal(string logicalPath, string sourcePath, OutputManager outputManager, ProcessOptions op)
		{
			DateTime now = DateTime.Now;
			AssetDeclarationDocument document = OpenDocument(sourcePath, logicalPath, op.GenerateOutput, op.Configuration);
			if (op.GenerateOutput)
			{
				if (Settings.Current.StreamHints && Cache.DirtyStreams != null && !Cache.DirtyStreams.Contains(sourcePath) && LoadPrecompiledReference(document, GetExpectedOutputManifest(document.SourcePath), op.BaseStreamSearchPaths))
				{
					return document;
				}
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
				string intermediateOutputDirectory = ShPath.Canonicalize(Path.Combine(Settings.Current.IntermediateOutputDirectory, document.SourcePathFromRoot));
				string outputDirectory = ShPath.Canonicalize(Path.Combine(Settings.Current.OutputDirectory, document.SourcePathFromRoot));
				outputDirectory = outputDirectory + Settings.Current.StreamPostfix + Settings.Current.CustomPostfix;
				intermediateOutputDirectory = intermediateOutputDirectory + Settings.Current.StreamPostfix + Settings.Current.CustomPostfix;
				outputManager = new OutputManager(this, document.LastOutputAssets, outputDirectory, intermediateOutputDirectory, op.BasePatchStream, op.RelativeBasePath, op.BaseStreamSearchPaths);
				_CurrentStreamStack.Push(sourcePath);
			}
			string fileName = Path.GetFileName(sourcePath);
			_CurrentDocumentStack.Push(string.Format("{0}:", fileName));
			if (document.State == DocumentState.Complete && document.IsLoaded && document.XmlDocument == null)
			{
				foreach (InstanceDeclaration instance in document.Instances)
				{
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
			ProcessIncludedDocuments(document, outputManager, op, op.UsePrecompiled);
			if (document.State != DocumentState.Complete)
			{
				ProcessDocumentContents(document, outputManager, op, op.GenerateOutput);
			}
			document.Processing = false;
			_DocumentStack.RemoveAt(_DocumentStack.Count - 1);
			_CurrentDocumentStack.Pop();
			if (op.GenerateOutput)
			{
				_CurrentStreamStack.Pop();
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
				ProcessIncludedDocuments(document, outputManager, op, false);
			}
			if (document.State != DocumentState.Loaded && !document.ValidateCachedDefines())
			{
				document.InplaceLoad("used definitions changed");
				ProcessIncludedDocuments(document, outputManager, op, false);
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
			document.AddStreamsHints(_CurrentStreamStack.ToArray());
			if (generateOutput)
			{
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
					outputManager.CreateVersionFile(document, Settings.Current.CustomPostfix);
				}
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

		private bool LoadPrecompiledReference(AssetDeclarationDocument parentDoc, string sourcePathFromRoot, string[] baseStreamSearchPaths)
		{
			string manifestPath = ShPath.Canonicalize(Path.Combine(Settings.Current.OutputDirectory, sourcePathFromRoot));
			if (File.Exists(manifestPath))
			{
				Manifest manifest = new Manifest();
				List<string> patchSearchPaths = new List<string>();
				if (baseStreamSearchPaths != null)
				{
					patchSearchPaths.AddRange(baseStreamSearchPaths);
				}
				patchSearchPaths.Add(Settings.Current.OutputDirectory);
				try
				{
					manifest.Load(manifestPath, patchSearchPaths.ToArray());
				}
				catch (Exception ex)
				{
					_Tracer.TraceError("Could not load {0}: {1}\n\r{2}", manifestPath, ex.Message, ex.StackTrace);
					return false;
				}
				try
				{
					ManifestHeader header = new ManifestHeader();
					using (FileStream input = File.OpenRead(manifestPath))
					{
						header.LoadFromStream(input, Settings.Current.BigEndian);
					}
					if (header.IsLinked != Settings.Current.LinkedStreams || header.Version != ManifestHeader.LatestVersion || header.AllTypesHash != Plugins.DefaultPlugin.GetAllTypesHash())
					{
						_Tracer.TraceWarning("Could not load precompiled manifest {0}, manifest is incompatible", manifestPath);
						return false;
					}
				}
				catch (Exception innerException)
				{
					throw new BinaryAssetBuilderException(innerException, ErrorCode.LockedFile, "Unable to open '{0}'. Make sure no other application is writing to or reading from this file while the data build is running.", manifestPath);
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

		private void ProcessIncludedDocuments(AssetDeclarationDocument document, OutputManager outputManager, ProcessOptions op, bool usePrecompiled)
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
			foreach (InclusionItem inclusion in document.InclusionItems)
			{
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
						else if (usePrecompiled)
						{
							if (_CompilingProject)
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
						throw new BinaryAssetBuilderException(ErrorCode.FileNotFound, "Input file '{0}' not found (referenced from file://{1}). Treating it as empty.", inclusion.LogicalPath, document.SourcePath);
					}
					_Tracer.TraceError("Input file '{0}' not found (referenced from file://{1}). Treating it as empty.", inclusion.LogicalPath, document.SourcePath);
				}
				bool isReference = inclusion.Type == InclusionType.Reference;
				_TotalPostProcTime += DateTime.Now - now;
				ProcessOptions options = new ProcessOptions();
				options.GenerateOutput = isReference;
				options.UsePrecompiled = usePrecompiled;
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
