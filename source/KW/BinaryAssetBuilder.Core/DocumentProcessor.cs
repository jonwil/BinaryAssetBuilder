using System;
using System.Collections.Generic;
using System.Collections.Specialized;
using System.IO;
using System.Text;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	public class MetricManager
	{
		public static void Submit(string s, string b)
		{
		}

		public static void Submit(string s, bool b)
		{
		}

		public static void Submit(string s, TimeSpan b)
		{
		}

		public static void Submit(string s, long b)
		{
		}

		public static void OpenSession()
		{
		}

		public static void CloseSession()
		{
		}

		public static bool Enabled
		{
			get
			{
				return false;
			}
			set
			{
			}
		}
	}

	public class MetricTimer : IDisposable
	{
		public MetricTimer(string name)
		{
		}

		public void Dispose()
		{
		}
	}

	public class AssetLocationInfo
	{
		public string AssetOutputDirectory;

		public string CustomDataOutputDirectory;

		public string[] AudioPaths;

		public string SessionCachePath;
	}

	public class DocumentProcessor
	{
		[NonSerialized]
		public const uint Version = 10;

		private static Tracer _Tracer = Tracer.GetTracer("DocumentProcessor", "Provides XML processing functionality");

		private static InstanceHandleSet _MissingReferences = new InstanceHandleSet();

		private StringCollection _DocumentStack = new StringCollection();

		private List<AssetDeclarationDocument> _StreamDocuments = new List<AssetDeclarationDocument>();

		private SessionCache _Cache;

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

		private string _SessionCachePath;

		private long _MaxTotalMemory;

		private static Stack<string> _CurrentDocumentStack = new Stack<string>();

		[NonSerialized]
		private Dictionary<string, AssetLocationInfo> _LastWrittenAssets = new Dictionary<string, AssetLocationInfo>();

		public SessionCache Cache
		{
			get
			{
				return _Cache;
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
			if (Settings.Current.SessionCache)
			{
				_SessionCachePath = Path.Combine(settings.SessionCacheDirectory, string.Format("BinaryAssetBuilder.SessionCache.{0}.xml", settings.TargetPlatform));
			}
			MetricManager.Submit("BAB.NetworkCacheEnabled", Settings.Current.BuildCache);
			if (Settings.Current.BuildCache)
			{
				_Tracer.TraceInfo("Network caching enabled ('{0}').", Settings.Current.BuildCacheDirectory);
			}
			_SchemaSet = new SchemaSet(Settings.Current.StableSort);
		}

		private void InitializeSessionCache()
		{
			MetricManager.Submit("BAB.SessionCacheEnabled", Settings.Current.SessionCache);
			if (!Settings.Current.SessionCache)
			{
				if (File.Exists(_SessionCachePath) && !Settings.Current.SingleFile)
				{
					File.Delete(_SessionCachePath);
				}
				_Cache = SessionCache.GetSessionCache();
			}
			else
			{
				_Tracer.TraceInfo("Session caching enabled ('{0}').", _SessionCachePath);
				_Cache = SessionCache.GetSessionCache(_SessionCachePath);
			}
		}

		private void FinalizeSessionCache()
		{
		}

		public AssetDeclarationDocument ProcessDocument(string fileName, bool generateOutput, bool outputStringHashes)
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
				HashProvider.InitializeStringHashes();
				InitializeSessionCache();
				MetricManager.Submit("BAB.StartupTime", DateTime.Now - now);
				now = DateTime.Now;
				bool succeeded = false;
				AssetDeclarationDocument result = null;
				try
				{
					result = ProcessDocumentInternal(fileName, fileName, generateOutput, null, outputStringHashes ? Settings.Current.BasePatchStream : null);
					succeeded = true;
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
					if ((succeeded || Settings.Current.PartialSessionCache) && !Settings.Current.FreezeSessionCache)
					{
						FinalizeSessionCache();
					}
					if (outputStringHashes)
					{
						HashProvider.FinalizeStringHashes(Settings.Current.IntermediateOutputDirectory);
					}
					MetricManager.Submit("BAB.LinkedStreamsEnabled", Settings.Current.LinkedStreams);
					MetricManager.Submit("BAB.MaxMemorySize", _MaxTotalMemory);
					MetricManager.Submit("BAB.FilesProcessedCount", _FilesProcessedCount);
					MetricManager.Submit("BAB.FilesParsedCount", _FilesParsedCount);
					MetricManager.Submit("BAB.InstancesProcessedCount", _InstancesProcessedCount);
					MetricManager.Submit("BAB.InstancesCompiledCount", _InstancesCompiledCount);
					MetricManager.Submit("BAB.InstancesCopiedFromCacheCount", _InstancesCopiedFromCacheCount);
					MetricManager.Submit("BAB.ShutdownTime", DateTime.Now - now);
					MetricManager.Submit("BAB.BuildSuccessful", succeeded);
				}
				return result;
			}
		}

		public static string CurrentDocument
		{
			get
			{
				return _CurrentDocumentStack.Peek();
			}
		}

		public AssetDeclarationDocument ProcessDocumentInternal(string logicalPath, string sourcePath, bool generateOutput, OutputManager outputManager, string basePatchStream)
		{
			DateTime now = DateTime.Now;
			AssetDeclarationDocument document = OpenDocument(sourcePath, logicalPath);
			if (generateOutput)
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
					document = OpenDocument(sourcePath, logicalPath);
				}
				if (!Settings.Current.SingleFile && string.IsNullOrEmpty(document.SourcePathFromRoot))
				{
					throw new BinaryAssetBuilderException(ErrorCode.IllegalPath, "{0} is a stream (.manifest) but does not have have {1} as its root!", sourcePath, Settings.Current.DataRoot);
				}
				string intermediateOutputDirectory = ShPath.Canonicalize(Path.Combine(Settings.Current.IntermediateOutputDirectory, document.SourcePathFromRoot));
				string outputDirectory = ShPath.Canonicalize(Path.Combine(Settings.Current.OutputDirectory, document.SourcePathFromRoot));
				outputDirectory += Settings.Current.StreamPostfix;
				intermediateOutputDirectory += Settings.Current.StreamPostfix;
				outputManager = new OutputManager(this, document.LastOutputAssets, outputDirectory, intermediateOutputDirectory, basePatchStream);
			}
			string fileName = Path.GetFileName(sourcePath);
			_CurrentDocumentStack.Push(string.Format("{0}:", fileName));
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
			ProcessIncludedDocuments(document, outputManager);
			if (document.State != DocumentState.Complete)
			{
				ProcessDocumentContents(document, outputManager, generateOutput);
			}
			document.Processing = false;
			_DocumentStack.RemoveAt(_DocumentStack.Count - 1);
			_CurrentDocumentStack.Pop();
			if (generateOutput)
			{
				_StreamDocuments.Add(document);
			}
			_MaxTotalMemory = Math.Max(_MaxTotalMemory, GC.GetTotalMemory(false));
			return document;
		}

		private void ProcessDocumentContents(AssetDeclarationDocument document, OutputManager outputManager, bool generateOutput)
		{
			if (document.State != DocumentState.Loaded && !document.ValidateInheritFromSources())
			{
				document.InplaceLoad("inheritFrom source changed");
				ProcessIncludedDocuments(document, outputManager);
			}
			if (document.State != DocumentState.Loaded && !document.ValidateCachedDefines())
			{
				document.InplaceLoad("used definitions changed");
				ProcessIncludedDocuments(document, outputManager);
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
					outputManager.CreateVersionFile(document, Settings.Current.StreamPostfix);
				}
				outputManager = null;
				_Tracer.Message("{0} Stream complete", document.SourcePathFromRoot);
				_TotalPrepareOutputTime += DateTime.Now - prepareStart;
			}
			document.MakeComplete();
		}

		private AssetDeclarationDocument OpenDocument(string sourcePath, string logicalPath)
		{
			if (!Path.IsPathRooted(sourcePath))
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Path for document {0} is not rooted.", sourcePath);
			}
			FileItem cached = Cache.GetDocument(sourcePath);
			AssetDeclarationDocument document = cached.Document;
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
			document.Open(this, cached.HashItem, logicalPath);
			if (document.State != DocumentState.Complete)
			{
				_FilesProcessedCount++;
			}
			return document;
		}

		public string GetExpectedOutputManifest(AssetDeclarationDocument parentDoc, InclusionItem item)
		{
			string physicalPath = item.PhysicalPath;
			string path = FileNameResolver.GetPathFromRoot(physicalPath);
			string manifest;
			if (path != null)
			{
				string directoryName = Path.GetDirectoryName(path);
				manifest = Path.Combine(directoryName, Path.GetFileNameWithoutExtension(physicalPath));
			}
			else
			{
				manifest = Path.GetFileNameWithoutExtension(physicalPath);
			}
			return manifest + ".manifest";
		}

		private bool LoadPrecompiledReference(AssetDeclarationDocument parentDoc, InclusionItem item)
		{
			string expectedOutputManifest = GetExpectedOutputManifest(parentDoc, item);
			string manifestPath = ShPath.Canonicalize(Path.Combine(Settings.Current.OutputDirectory, expectedOutputManifest));
			if (File.Exists(manifestPath))
			{
				Manifest manifest = new Manifest();
				string[] patchSearchPaths = new string[] { Settings.Current.OutputDirectory };
				try
				{
					manifest.Load(manifestPath, patchSearchPaths);
				}
				catch (Exception)
				{
					_Tracer.TraceError("Could not load {0}.", manifestPath);
					return false;
				}
				foreach (Asset asset in manifest.Assets)
				{
					InstanceDeclaration instance = new InstanceDeclaration();
					instance.InitializePrecompiled(asset);
					parentDoc.ReferenceInstances.TryAdd(instance);
				}
				return true;
			}
			return false;
		}

		private void ProcessIncludedDocuments(AssetDeclarationDocument document, OutputManager outputManager)
		{
			DateTime now = DateTime.Now;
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
				if (inclusion.Type == InclusionType.Reference && !Settings.Current.SingleFile && Settings.Current.DataRoot == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.NoDataRootSpecified, "DataRoot must be specified if not doing /singleFile");
				}
				FileHashItem hashItem = null;
				bool found = Cache.TryGetFile(inclusion.PhysicalPath, out hashItem);
				if (inclusion.Type != InclusionType.Reference || (found && !Settings.Current.UsePrecompiled) || !LoadPrecompiledReference(document, inclusion))
				{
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
					AssetDeclarationDocument included = ProcessDocumentInternal(inclusion.LogicalPath, inclusion.PhysicalPath, isReference, isReference ? null : outputManager, null);
					now = DateTime.Now;
					inclusion.Document = included;
					document.AllDefines.AddDefinitions(included.AllDefines);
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
	}
}
