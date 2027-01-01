using System;
using System.Collections.Generic;
using System.Collections.Specialized;
using System.IO;
using System.Text;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;
using System.Xml.XPath;
using BinaryAssetBuilder.Utility;
using EALA.Hash;

namespace BinaryAssetBuilder.Core
{
	public class AssetDeclarationDocument : IXmlSerializable
	{
		private class DependencyComparer : IComparer<InstanceDeclaration>
		{
			public int Compare(InstanceDeclaration left, InstanceDeclaration right)
			{
				if (left == null || right == null)
				{
					throw new ArgumentNullException();
				}
				if (right.AllDependentInstances.Count != left.AllDependentInstances.Count)
				{
					return left.AllDependentInstances.Count.CompareTo(right.AllDependentInstances.Count);
				}
				bool rightDependsOnLeft = (right.AllDependentInstances != null) ? right.AllDependentInstances.Contains(left.Handle) : false;
				bool leftDependsOnRight = (left.AllDependentInstances != null) ? left.AllDependentInstances.Contains(right.Handle) : false;
				if (rightDependsOnLeft)
				{
					if (leftDependsOnRight)
					{
						throw new BinaryAssetBuilderException(ErrorCode.CircularDependency, string.Format("Illegal circular dependency found between {0} and {1}.  This should have been caught during parsing.", left, right));
					}
					return -1;
				}
				if (leftDependsOnRight)
				{
					return 1;
				}
				return string.Compare(left.Handle.TypeName, right.Handle.TypeName);
			}
		}

		private class TypeDepCompare : IComparer<InstanceDeclaration>
		{
			private IDictionary<uint, int> _TypeDependencies;

			public int Compare(InstanceDeclaration left, InstanceDeclaration right)
			{
				int dependencyOrder = _TypeDependencies[left.Handle.TypeId].CompareTo(_TypeDependencies[right.Handle.TypeId]);
				if (dependencyOrder == 0)
				{
					int typeNameOrder = string.Compare(left.Handle.TypeName, right.Handle.TypeName);
					if (typeNameOrder == 0)
					{
						return string.Compare(left.Handle.InstanceName, right.Handle.InstanceName);
					}
					return typeNameOrder;
				}
				return dependencyOrder;
			}

			public TypeDepCompare(IDictionary<uint, int> typeDependencies)
			{
				_TypeDependencies = typeDependencies;
			}
		}

		private class LastState
		{
			public uint DocumentHash;

			public uint DependentFileHash;

			public List<string> DependentFiles;

			public uint IncludePathHash;

			public uint SchemaHash;

			public List<InclusionItem> InclusionItems;

			public List<OutputAsset> OutputAssets;

			public List<Definition> SelfDefines;

			public List<InstanceDeclaration> SelfInstances;

			public List<DefinitionPair> UsedDefines;

			public List<string> Strings;

			public List<string> Poids;

			public LastState(CurrentState current)
			{
				DocumentHash = current.DocumentHash;
				IncludePathHash = current.IncludePathHash;
				SchemaHash = current.DocumentProcessor.SchemaSet.Hash;
				InclusionItems = (current.InclusionItems.Count > 0) ? new List<InclusionItem>(current.InclusionItems) : null;
				DependentFileHash = current.DependentFileHash;
				DependentFiles = (current.DependentFiles.Count > 0) ? new List<string>(current.DependentFiles) : null;
				OutputAssets = (current.OutputAssets.Count > 0) ? new List<OutputAsset>(current.OutputAssets) : null;
				SelfDefines = (current.SelfDefines.Count > 0) ? new List<Definition>(current.SelfDefines) : null;
				SelfInstances = (current.SelfInstances.Count > 0) ? new List<InstanceDeclaration>(current.SelfInstances) : null;
				if (current.UsedDefines.Count > 0)
				{
					UsedDefines = new List<DefinitionPair>(current.UsedDefines.Count);
					foreach (KeyValuePair<string, string> define in current.UsedDefines)
					{
						DefinitionPair pair = new DefinitionPair();
						pair.Name = define.Key;
						pair.EvaluatedValue = define.Value;
						UsedDefines.Add(pair);
					}
				}
				Strings = (current.Strings.Count > 0) ? new List<string>(current.Strings) : null;
				Poids = (current.Poids.Count > 0) ? new List<string>(current.Poids) : null;
			}

			public LastState(XmlReader reader)
			{
				reader.MoveToAttribute("d");
				string[] fields = reader.Value.Split(';');
				DocumentHash = Convert.ToUInt32(fields[0]);
				DependentFileHash = Convert.ToUInt32(fields[1]);
				IncludePathHash = Convert.ToUInt32(fields[2]);
				SchemaHash = Convert.ToUInt32(fields[3]);
				reader.Read();
				if (reader.IsStartElement())
				{
					Strings = XmlHelper.ReadStrings(reader, "s");
					Poids = XmlHelper.ReadStrings(reader, "p");
					DependentFiles = XmlHelper.ReadStrings(reader, "sf");
					object element = XmlHelper.ReadCollection(reader, "iic", typeof(InclusionItem));
					InclusionItems = (element == null) ? null : new List<InclusionItem>(element as InclusionItem[]);
					element = XmlHelper.ReadCollection(reader, "oac", typeof(OutputAsset));
					OutputAssets = (element == null) ? null : new List<OutputAsset>(element as OutputAsset[]);
					element = XmlHelper.ReadCollection(reader, "sdc", typeof(Definition));
					SelfDefines = (element == null) ? null : new List<Definition>(element as Definition[]);
					element = XmlHelper.ReadCollection(reader, "sic", typeof(InstanceDeclaration));
					SelfInstances = (element == null) ? null : new List<InstanceDeclaration>(element as InstanceDeclaration[]);
					element = XmlHelper.ReadCollection(reader, "udc", typeof(DefinitionPair));
					UsedDefines = (element == null) ? null : new List<DefinitionPair>(element as DefinitionPair[]);
					reader.Read();
				}
			}

			public void WriteXml(XmlWriter writer)
			{
				writer.WriteStartElement("ad");
				writer.WriteAttributeString("d", string.Format("{0};{1};{2};{3}", DocumentHash, DependentFileHash, IncludePathHash, SchemaHash));
				XmlHelper.WriteStrings(writer, "s", Strings);
				XmlHelper.WriteStrings(writer, "p", Poids);
				XmlHelper.WriteStrings(writer, "sf", DependentFiles);
				XmlHelper.WriteCollection(writer, "iic", InclusionItems);
				XmlHelper.WriteCollection(writer, "oac", OutputAssets);
				XmlHelper.WriteCollection(writer, "sdc", SelfDefines);
				XmlHelper.WriteCollection(writer, "sic", SelfInstances);
				XmlHelper.WriteCollection(writer, "udc", UsedDefines);
				writer.WriteEndElement();
			}
		}

		private class CurrentState
		{
			public uint DocumentHash;

			public string SourcePath;

			public string SourceDirectory;

			public string SourcePathFromRoot;

			public string LogicalSourcePath;

			public uint DependentFileHash;

			public uint IncludePathHash;

			public uint OutputChecksum;

			public bool IsLoaded;

			public string ChangeReason;

			public bool Changed;

			public DocumentState State;

			public List<Definition> SelfDefines;

			public InstanceSet SelfInstances;

			public List<string> DependentFiles;

			public List<InclusionItem> InclusionItems;

			public IDictionary<string, string> UsedDefines;

			// For the games whose string hash table is made from the documents of the build.
			public List<string> Strings;

			public List<string> Poids;

			public bool VerificationErrors;

			public FileHashItem HashItem;

			public List<InstanceDeclaration> OutputInstances = new List<InstanceDeclaration>();

			public DefinitionSet AllDefines = new DefinitionSet();

			public InstanceSet Instances = new InstanceSet();

			public InstanceSet AllInstances = new InstanceSet();

			public InstanceSet TentativeInstances = new InstanceSet();

			public InstanceSet ReferenceInstances = new InstanceSet();

			public StringDictionary Tags = new StringDictionary();

			public LoadedXml Xml;

			public XmlNamespaceManager NamespaceManager;

			public DocumentProcessor DocumentProcessor;

			public List<OutputAsset> OutputAssets = new List<OutputAsset>();

			public IDictionary<InstanceHandle, InstanceDeclaration> OutputInstanceSet;

			public string ConfigurationName;

			public List<OutputAsset> LastOutputAssets;

			public uint LastDocumentHash;

			public uint LastDependentFileHash;

			public uint LastIncludePathHash;

			public bool HaveSchemasChanged;

			public CurrentState()
			{
			}

			public CurrentState(DocumentProcessor documentProcessor, FileHashItem hashItem, string logicalSourcePath, string configuration)
			{
				DocumentProcessor = documentProcessor;
				HashItem = hashItem;
				SourcePath = hashItem.Path;
				LogicalSourcePath = logicalSourcePath;
				SourceDirectory = Path.GetDirectoryName(SourcePath);
				DocumentHash = HashItem.Hash;
				ConfigurationName = configuration;
				string pathFromRoot = FileNameResolver.GetPathFromRoot(SourcePath);
				if (pathFromRoot != null)
				{
					string directoryName = Path.GetDirectoryName(pathFromRoot);
					SourcePathFromRoot = Path.Combine(directoryName, Path.GetFileNameWithoutExtension(SourcePath));
					LogicalSourcePath = "DATA:" + pathFromRoot.Replace('\\', '/');
				}
				else
				{
					SourcePathFromRoot = Path.GetFileNameWithoutExtension(SourcePath);
				}
			}

			public void FromLast(AssetDeclarationDocument document, LastState last)
			{
				InclusionItems = (last.InclusionItems != null) ? new List<InclusionItem>(last.InclusionItems) : new List<InclusionItem>();
				DependentFiles = (last.DependentFiles != null) ? new List<string>(last.DependentFiles) : new List<string>();
				Strings = (last.Strings != null) ? new List<string>(last.Strings) : new List<string>();
				Poids = (last.Poids != null) ? new List<string>(last.Poids) : new List<string>();
				UsedDefines = new Dictionary<string, string>();
				if (last.UsedDefines != null)
				{
					foreach (DefinitionPair usedDefine in last.UsedDefines)
					{
						UsedDefines[usedDefine.Name] = usedDefine.EvaluatedValue;
					}
				}
				SelfDefines = (last.SelfDefines != null) ? new List<Definition>(last.SelfDefines) : new List<Definition>();
				foreach (Definition selfDefine in SelfDefines)
				{
					selfDefine.Document = document;
				}
				SelfInstances = (last.SelfInstances != null) ? new InstanceSet(document, last.SelfInstances) : new InstanceSet();
				Changed = last.DocumentHash != DocumentHash;
				LastOutputAssets = last.OutputAssets;
				LastDocumentHash = last.DocumentHash;
				LastIncludePathHash = last.IncludePathHash;
				LastDependentFileHash = last.DependentFileHash;
				HaveSchemasChanged = last.SchemaHash != DocumentProcessor.SchemaSet.Hash;
				State = DocumentState.Shallow;
			}

			public void FromScratch()
			{
				InclusionItems = new List<InclusionItem>();
				DependentFiles = new List<string>();
				UsedDefines = new Dictionary<string, string>();
				SelfDefines = new List<Definition>();
				SelfInstances = new InstanceSet();
				Strings = new List<string>();
				Poids = new List<string>();
				State = DocumentState.None;
			}
		}

		private enum LoadType
		{
			InplaceLoad,
			FromScratch
		}

		private static Tracer _Tracer = Tracer.GetTracer("DocumentProcessor", "Provides XML processing functionality");

		private LastState _Last;

		private CurrentState _Current;

		private bool _processing;

		public bool ReloadedForInheritance;

		public void WriteXml(XmlWriter writer)
		{
			if (_Last != null)
			{
				_Last.WriteXml(writer);
			}
		}

		public void ReadXml(XmlReader reader)
		{
			_Last = new LastState(reader);
		}

		public XmlSchema GetSchema()
		{
			return null;
		}

		public FileHashItem HashItem
		{
			get
			{
				return _Current.HashItem;
			}
		}

		public List<OutputAsset> LastOutputAssets
		{
			get
			{
				return _Current.LastOutputAssets;
			}
		}

		public string SourcePathFromRoot
		{
			get
			{
				return _Current.SourcePathFromRoot;
			}
		}

		public string SourcePath
		{
			get
			{
				return _Current.SourcePath;
			}
		}

		public InstanceSet SelfInstances
		{
			get
			{
				return _Current.SelfInstances;
			}
		}

		public List<Definition> SelfDefines
		{
			get
			{
				return _Current.SelfDefines;
			}
		}

		public List<InclusionItem> InclusionItems
		{
			get
			{
				return _Current.InclusionItems;
			}
		}

		public string LogicalSourcePath
		{
			get
			{
				return _Current.LogicalSourcePath;
			}
		}

		public uint OutputChecksum
		{
			get
			{
				return _Current.OutputChecksum;
			}
		}

		public bool IsLoaded
		{
			get
			{
				return _Current.IsLoaded;
			}
		}

		public DefinitionSet AllDefines
		{
			get
			{
				return _Current.AllDefines;
			}
		}

		public IDictionary<string, string> UsedDefines
		{
			get
			{
				return _Current.UsedDefines;
			}
		}

		public List<InstanceDeclaration> OutputInstances
		{
			get
			{
				return _Current.OutputInstances;
			}
		}

		public InstanceSet Instances
		{
			get
			{
				return _Current.Instances;
			}
		}

		public InstanceSet AllInstances
		{
			get
			{
				return _Current.AllInstances;
			}
		}

		public InstanceSet TentativeInstances
		{
			get
			{
				return _Current.TentativeInstances;
			}
		}

		public InstanceSet ReferenceInstances
		{
			get
			{
				return _Current.ReferenceInstances;
			}
		}

		public DocumentState State
		{
			get
			{
				if (_Current != null)
				{
					return _Current.State;
				}
				return DocumentState.None;
			}
			set
			{
				_Current.State = value;
			}
		}

		public StringDictionary Tags
		{
			get
			{
				return _Current.Tags;
			}
		}

		public XmlDocument XmlDocument
		{
			get
			{
				return _Current.Xml != null ? _Current.Xml.XmlDocument : null;
			}
		}

		// About how much memory the XML takes
		public long XmlSize
		{
			get
			{
				return _Current.Xml != null ? _Current.Xml.XmlSize : 0;
			}
		}

		public XmlNamespaceManager NamespaceManager
		{
			get
			{
				return _Current.NamespaceManager;
			}
		}

		public string SourceDirectory
		{
			get
			{
				return _Current.SourceDirectory;
			}
		}

		public bool VerificationErrors
		{
			get
			{
				return _Current.VerificationErrors;
			}
		}

		public bool Processing
		{
			get
			{
				return _processing;
			}
			set
			{
				_processing = value;
			}
		}

		public void SetChanged(string reason)
		{
			_Current.ChangeReason = (reason == null && _Current.ChangeReason == null) ? string.Empty : reason;
			_Current.Changed = true;
		}

		public void Reset()
		{
			_Current.Xml = null;
			if (ReloadedForInheritance)
			{
				State = DocumentState.Complete;
				ReloadedForInheritance = false;
			}
		}

		public AssetDeclarationDocument()
		{
		}

		public AssetDeclarationDocument(DocumentProcessor documentProcessor, FileHashItem hashItem, string logicalPath, string configuration)
		{
			Open(documentProcessor, hashItem, logicalPath, configuration);
		}

		public void Reinitialize(OutputManager outputManager)
		{
			if (_Current.HashItem == null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.DependencyCacheFailure, "File hashing information for cached document missing: {0}", _Current.SourcePath);
			}
			string reloadReason = null;
			if (_Current.LastDocumentHash != _Current.DocumentHash)
			{
				reloadReason = "content changed";
			}
			else if (_Current.HaveSchemasChanged)
			{
				reloadReason = "schemas changed";
			}
			else
			{
				UpdateDocumentHashes();
				if (_Current.LastDependentFileHash != _Current.DependentFileHash)
				{
					reloadReason = "dependent file changed";
				}
				else
				{
					foreach (InstanceDeclaration instance in _Current.SelfInstances)
					{
						_Current.DocumentProcessor.AssetCompiler.Finish(instance.Handle);
						BinaryAsset asset = outputManager.GetBinaryAsset(instance, false);
						if (asset != null && asset.GetLocation(AssetLocation.All, AssetLocationOption.None) == AssetLocation.None)
						{
							reloadReason = "previous output missing";
							break;
						}
						ExtendedTypeInformation typeInfo = _Current.DocumentProcessor.Plugins.GetExtendedTypeInformation(instance.Handle.TypeId);
						if (Game.Current.ChecksUnlockablesTogether && instance.Handle.TypeName == "UnlockableEntitlement")
						{
							// The verifier compares the ids of all of them, so it has to see those that did not change too.
							reloadReason = "unlockables are verified together";
							break;
						}
						if (instance.Handle.TypeHash != typeInfo.TypeHash)
						{
							reloadReason = "type hash changed";
							break;
						}
						if (instance.ProcessingHash != typeInfo.ProcessingHash)
						{
							reloadReason = "plugin output changed";
							break;
						}
					}
				}
			}
			if (reloadReason != null)
			{
				Load(reloadReason);
			}
			else if (_Current.LastIncludePathHash != _Current.IncludePathHash)
			{
				foreach (InclusionItem inclusion in _Current.InclusionItems)
				{
					inclusion.PhysicalPath = FileNameResolver.ResolveInclude(Settings.Current, SourcePath, inclusion.LogicalPath, inclusion.Type).ToLower();
				}
			}
		}

		public void ReloadIfRequired(InstanceHandleSet requiredOverrideSources)
		{
			string reloadReason = null;
			InstanceHandleSet changedSources = new InstanceHandleSet();
			foreach (InstanceHandle source in requiredOverrideSources)
			{
				if (_Current.SelfInstances.Contains(source))
				{
					changedSources.Add(source);
				}
			}
			if (changedSources.Count > 0)
			{
				if (reloadReason == null)
				{
					reloadReason = "inheritFrom target changed";
				}
				foreach (InstanceHandle changedSource in changedSources)
				{
					requiredOverrideSources.Remove(changedSource);
				}
			}
			if (reloadReason != null)
			{
				if (State == DocumentState.Complete && !IsLoaded)
				{
					PrevalidatedLoad(reloadReason);
				}
				else
				{
					Load(reloadReason);
				}
			}
		}

		public void UpdateOutputAssets(OutputManager outputManager)
		{
			foreach (BinaryAsset asset in outputManager.Assets.Values)
			{
				if (asset.IsOutputAsset)
				{
					_Current.OutputAssets.Add(new OutputAsset(asset));
				}
			}
		}

		private void UpdateDocumentHashes()
		{
			if (_Current.DependentFiles.Count == 0)
			{
				_Current.DependentFileHash = 0;
			}
			else
			{
				using (MemoryStream hashData = new MemoryStream())
				{
					BinaryWriter writer = new BinaryWriter(hashData);
					foreach (string dependentFile in _Current.DependentFiles)
					{
						FileHashItem hashItem = null;
						if (TryGetFileHashItem(dependentFile, out hashItem))
						{
							writer.Write(HashProvider.GetTextHash(hashItem.Path.ToLower()));
							writer.Write(hashItem.Hash);
						}
					}
					byte[] data = hashData.ToArray();
					if (data.Length > 0)
					{
						_Current.DependentFileHash = FastHash.GetHashCode(data);
					}
					else
					{
						_Current.DependentFileHash = 0;
					}
				}
			}
			if (_Current.InclusionItems.Count == 0)
			{
				_Current.IncludePathHash = 0;
				return;
			}
			_Current.IncludePathHash = (uint)_Current.InclusionItems.Count;
			foreach (InclusionItem inclusion in _Current.InclusionItems)
			{
				FileHashItem hashItem = null;
				string path = FileNameResolver.ResolveInclude(Settings.Current, SourcePath, inclusion.LogicalPath, inclusion.Type);
				if (_Current.DocumentProcessor.Cache.TryGetFile(path, _Current.ConfigurationName, Settings.Current.TargetPlatform, out hashItem))
				{
					_Current.IncludePathHash = FastHash.GetHashCode(_Current.IncludePathHash, hashItem.Path.ToLower());
				}
			}
		}

		public void LoadXml(bool updateDependentFiles)
		{
			if (_Current.Xml != null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Document {0} attempted to load twice.", _Current.SourcePath);
			}
			bool trackLineNumbers = _Current.LogicalSourcePath.EndsWith(".xml");
			_Current.Xml = _Current.DocumentProcessor.DocumentLoader.Take(_Current.HashItem, trackLineNumbers);
			if (_Current.Xml == null)
			{
				LoadXmlFile(trackLineNumbers);
			}
			if (updateDependentFiles)
			{
				foreach (PathMapItem path in _Current.Xml.Resolver.Paths)
				{
					_Current.DependentFiles.Add(path.SourceUri.ToLower());
				}
			}
			_Current.NamespaceManager = new XmlNamespaceManager(_Current.Xml.NameTable);
			_Current.NamespaceManager.AddNamespace("ea", "uri:ea.com:eala:asset");
			_Current.NamespaceManager.AddNamespace("ms", "urn:schemas-microsoft-com:xslt");
		}

		private void LoadXmlFile(bool trackLineNumbers)
		{
			FileNameXmlResolver xmlResolver = new FileNameXmlResolver(Settings.Current, SourceDirectory);
			XmlReader reader;
			if (!File.Exists(_Current.SourcePath))
			{
				string emptyDocument = "<?xml version='1.0' encoding='UTF-8'?>\n<AssetDeclaration xmlns=\"uri:ea.com:eala:asset\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n</AssetDeclaration>";
				reader = XmlReader.Create(new StringReader(emptyDocument));
			}
			else
			{
				reader = XmlReader.Create(FileNameResolver.GetAddress(_Current.SourcePath));
			}
			try
			{
				lock (XIncludingReaderWrapper.Lock)
				{
					_Current.Xml = new LoadedXml(reader, xmlResolver, trackLineNumbers);
				}
			}
			catch (XmlSchemaValidationException schemaError)
			{
				throw new BinaryAssetBuilderException(schemaError, ErrorCode.SchemaValidation);
			}
			catch (XmlException xmlError)
			{
				throw new BinaryAssetBuilderException(xmlError, ErrorCode.XmlFormattingError);
			}
			catch (Exception loadError)
			{
				// xi:include wraps the error that says what is wrong in others.
				throw new BinaryAssetBuilderException(loadError.GetBaseException(), ErrorCode.XmlFormattingError, "Unable to load '{0}' or a file it takes in with xi:include", SourcePath);
			}
			finally
			{
				reader.Close();
			}
		}

		public void InplaceLoad(string reason)
		{
			InternalLoad(reason, LoadType.InplaceLoad);
		}

		private void Load(string reason)
		{
			_Current.FromScratch();
			InternalLoad(reason, LoadType.FromScratch);
		}

		private void InternalLoad(string reason, LoadType type)
		{
			SetChanged(reason);
			if (State == DocumentState.Shallow)
			{
				_Tracer.TraceInfo("Reloading 'file://{0}'. Reason: {1}", SourcePath, _Current.ChangeReason);
			}
			else
			{
				_Tracer.TraceInfo("Loading 'file://{0}'.", SourcePath);
			}
			LoadXml(type == LoadType.FromScratch);
			GatherUnvalidatedTags();
			GatherDefines();
			if (type != LoadType.InplaceLoad)
			{
				GatherUnvalidatedIncludes();
			}
			GatherUnvalidatedInstances();
			_Current.State = DocumentState.Loaded;
			_Current.IsLoaded = true;
		}

		private void PrevalidatedLoad(string reason)
		{
			if (_Current.State != DocumentState.Complete)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Prevalidation load for {0} was called because of '{1}' when document has not been previously validated", SourcePath, reason);
			}
			LoadXml(false);
			GatherUnvalidatedTags();
			GatherDefines();
			GatherUnvalidatedIncludes();
			GatherUnvalidatedInstances();
			_Current.State = DocumentState.Loaded;
			_Current.IsLoaded = true;
			ReloadedForInheritance = true;
		}

		public void Open(DocumentProcessor documentProcessor, FileHashItem hashItem, string logicalPath, string configuration)
		{
			if (_Current != null && _Current.State == DocumentState.Complete)
			{
				return;
			}
			_Current = new CurrentState(documentProcessor, hashItem, logicalPath, configuration);
			if (_Last != null)
			{
				_Current.FromLast(this, _Last);
			}
			else
			{
				Load("New Document");
			}
		}

		public void ResetState()
		{
			_Current = null;
		}

		public override string ToString()
		{
			return string.Format("{0} {1}", Path.GetFileName(SourcePath), State);
		}

		public void MakeCacheable()
		{
			if (_Current == null)
			{
				return;
			}
			if (_Last == null)
			{
				_Last = new LastState(_Current);
				foreach (InstanceDeclaration instance in _Current.SelfInstances)
				{
					instance.MakeCacheable();
				}
			}
		}

		public void MakeComplete()
		{
			_Current.State = DocumentState.Complete;
			foreach (InstanceDeclaration selfInstance in SelfInstances)
			{
				selfInstance.MakeComplete();
			}
			_Last = null;
		}

		public void Validate()
		{
			if (!_Current.Xml.IsValidated)
			{
				XmlDocument.Schemas = _Current.DocumentProcessor.SchemaSet.Schemas;
				XmlDocument.Validate(HandleValidationEvents);
			}
			_Current.Xml.NodeSourceInfoSet.Clear();
			ValidateInstances();
			UpdateDocumentHashes();
		}

		private bool TryGetFileHashItem(string logicalPath, out FileHashItem item)
		{
			string path = FileNameResolver.ResolvePath(SourceDirectory, logicalPath);
			return _Current.DocumentProcessor.Cache.TryGetFile(path, _Current.ConfigurationName, Settings.Current.TargetPlatform, out item);
		}

		public void HandleValidationEvents(object sender, ValidationEventArgs e)
		{
			XmlSchemaValidationException validationError = e.Exception as XmlSchemaValidationException;
			if (validationError != null)
			{
				XmlNode node = validationError.SourceObject as XmlNode;
				LinkedListNode<XmlNodeWithMetaData> sourceInfo = _Current.Xml.NodeSourceInfoSet.Find(new XmlNodeWithMetaData(node, 0));
				if (sourceInfo != null && sourceInfo.Value != null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.SchemaValidation, "XML validation error encountered in '{0}' near line {1}:\n   {2}", SourcePath, sourceInfo.Value.LineNumber, e.Message);
				}
			}
			throw new BinaryAssetBuilderException(e.Exception, ErrorCode.SchemaValidation, "XML validation error encountered in '{0}'", SourcePath);
		}

		public void EvaluateDefinitions()
		{
			IExpressionEvaluator evaluator = ExpressionEvaluatorWrapper.GetEvaluator(this);
			foreach (Definition define in SelfDefines)
			{
				if (define.OriginalValue != null)
				{
					define.EvaluatedValue = null;
					evaluator.EvaluateDefinition(define);
				}
				Definition existing = null;
				if (AllDefines.TryGetValue(define.Name, out existing) && define.Document != existing.Document && !define.IsOverride)
				{
					throw new BinaryAssetBuilderException(ErrorCode.DuplicateDefine, "Definition {0} defined in {1} is already defined in {2}", define.Name, define.Document.SourcePath, existing.Document.SourcePath);
				}
				AllDefines[define.Name] = define;
			}
		}

		public bool ValidateCachedDefines()
		{
			foreach (KeyValuePair<string, string> usedDefine in UsedDefines)
			{
				if (usedDefine.Value != AllDefines.GetEvaluatedValue(usedDefine.Key))
				{
					return false;
				}
			}
			return true;
		}

		public bool ValidateInheritFromSources()
		{
			foreach (InstanceDeclaration instance in SelfInstances)
			{
				if (instance.InheritFromHandle == null)
				{
					continue;
				}
				FindLocation location = FindLocation.None;
				InstanceDeclaration baseInstance = FindInstance(instance.InheritFromHandle, (instance.InheritFromHandle == instance.Handle) ? FindLocation.Self : FindLocation.None, out location);
				if (baseInstance == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, "Instance {0} attempts to inherit from non-existing instance {1}.", instance, instance.InheritFromHandle);
				}
				if (location == FindLocation.Tentative)
				{
					bool isIncluded = false;
					foreach (InclusionItem inclusion in _Current.InclusionItems)
					{
						if (inclusion.Document == baseInstance.Document)
						{
							isIncluded = true;
							break;
						}
					}
					if (!isIncluded)
					{
						throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, "Instance {0} attempts to inherit from instance {1} which is not directly included.", instance, instance.InheritFromHandle);
					}
				}
				else if (location != FindLocation.Self)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, "Instance {0} attempts to inherit from instance {1} which is not included by 'instance'.", instance, instance.InheritFromHandle);
				}
				if (baseInstance.PrevalidationXmlHash != instance.InheritFromXmlHash)
				{
					return false;
				}
			}
			return true;
		}

		public void ProcessExpressions()
		{
			if (_Current.Xml.IsValidated)
			{
				return;
			}
			IExpressionEvaluator evaluator = ExpressionEvaluatorWrapper.GetEvaluator(this);
			if (evaluator == null)
			{
				return;
			}
			foreach (InstanceDeclaration selfInstance in SelfInstances)
			{
				ProcessExpressionsInNode(evaluator, selfInstance.XmlNode);
			}
		}

		private void ProcessExpressionsInNode(IExpressionEvaluator eval, XmlNode node)
		{
			XmlElement element = node as XmlElement;
			// An element makes its list of attributes when it is asked for, even if there are none.
			if (element != null && element.HasAttributes)
			{
				foreach (XmlAttribute attribute in element.Attributes)
				{
					string text = attribute.Value;
					if (LoadedXml.IsExpression(text))
					{
						attribute.Value = eval.Evaluate(text);
					}
				}
			}
			string value = node.Value;
			if (LoadedXml.IsExpression(value))
			{
				node.Value = eval.Evaluate(value);
			}
			for (XmlNode childNode = node.FirstChild; childNode != null; childNode = childNode.NextSibling)
			{
				ProcessExpressionsInNode(eval, childNode);
			}
		}

		private void OverrideInstance(InstanceDeclaration instance, List<InstanceDeclaration> heirs)
		{
			if (instance.PrevalidationXmlHash != 0)
			{
				// Already done as the base of an instance further up in the file.
				return;
			}
			if (heirs.Contains(instance))
			{
				throw new BinaryAssetBuilderException(ErrorCode.CircularDependency, "Instance {0} inherits from itself by way of {1}.", instance.Handle, heirs[heirs.Count - 1].Handle);
			}
			heirs.Add(instance);
			if (instance.InheritFromHandle != null)
			{
				XmlNode baseNode = null;
				FindLocation location = FindLocation.None;
				InstanceDeclaration baseInstance = FindInstance(instance.InheritFromHandle, (instance.InheritFromHandle == instance.Handle) ? FindLocation.Self : FindLocation.None, out location);
				if (baseInstance == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, "Instance {0} attempts to inherit from or override non-existing instance {1}", instance.Handle, instance.InheritFromHandle);
				}
				if (!baseInstance.IsInheritable && location != FindLocation.Self)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, "Instance {1} cannot be overriden because it is not of type BaseInheritableAsset", instance.Handle, instance.InheritFromHandle);
				}
				if (location == FindLocation.Tentative)
				{
					foreach (InclusionItem inclusion in _Current.InclusionItems)
					{
						if (inclusion.Document == baseInstance.Document)
						{
							baseNode = baseInstance.XmlNode;
							break;
						}
					}
				}
				else if (location == FindLocation.Self)
				{
					OverrideInstance(baseInstance, heirs);
					baseNode = baseInstance.XmlNode;
				}
				else if (location == FindLocation.None)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, "Instance {0} attempts to inherit from an instance {1} which could not be found.", instance.Handle, instance.InheritFromHandle);
				}
				else
				{
					throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, "Instance {0}\n  in document '{1}'\n  attempts to inherit from instance {2}\n  from document '{3}'\n  which does not appear to be included by 'instance'.", instance.Handle, instance.Document.SourcePath, baseInstance, baseInstance.Document.SourcePath);
				}
				if (baseNode == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Instance {0} attempts to inherit from instance {1} but source XML is missing.", instance.Handle, instance.InheritFromHandle);
				}
				XmlNode newNode = NodeJoiner.Override(_Current.DocumentProcessor.SchemaSet.Schemas, XmlDocument, baseNode, instance.XmlNode);
				XmlNode parentNode = instance.XmlNode.ParentNode;
				parentNode.RemoveChild(instance.XmlNode);
				parentNode.AppendChild(newNode);
				instance.XmlNode = newNode;
				instance.InheritFromXmlHash = baseInstance.PrevalidationXmlHash;
			}
			instance.PrevalidationXmlHash = _Current.Xml.IsValidated ? _Current.Xml.GetPrevalidationXmlHash(instance.XmlNode) : HashProvider.GetXmlHash(instance.XmlNode);
		}

		public void MergeInstances()
		{
			Instances.Clear();
			Instances.Add(SelfInstances);
			Instances.Add(AllInstances);
		}

		public void ProcessInstances(OutputManager outputManager, ref int instancesCompiledCount, ref int instancesCopiedFromCacheCount)
		{
			if (ReloadedForInheritance)
			{
				return;
			}
			foreach (InstanceDeclaration instance in SelfInstances)
			{
				ExtendedTypeInformation typeInfo = _Current.DocumentProcessor.Plugins.GetExtendedTypeInformation(instance.Handle.TypeId);
				instance.HasCustomData = typeInfo.HasCustomData;
				_Current.DocumentProcessor.AssetCompiler.Finish(instance.Handle);
				BinaryAsset asset = outputManager.GetBinaryAsset(instance, true);
				if (asset == null)
				{
					continue;
				}
				AssetLocation location = asset.GetLocation(AssetLocation.All, AssetLocationOption.None);
				bool isCompleted = true;
				if (location == AssetLocation.None)
				{
					isCompleted = CompileInstance(asset, instance);
				}
				VerifyInstance(asset, instance);
				if (isCompleted)
				{
					AssetLocation committedFrom = asset.Commit();
					CountCommitSource(committedFrom, ref instancesCompiledCount, ref instancesCopiedFromCacheCount);
					if (committedFrom != AssetLocation.BasePatchStream)
					{
						_Current.DocumentProcessor.AddLastWrittenAsset(asset);
					}
				}
				if (!instance.IsInheritable)
				{
					instance.XmlNode = null;
				}
			}
		}

		private void CountCommitSource(AssetLocation commitSource, ref int instancesCompiledCount, ref int instancesCopiedFromCacheCount)
		{
			switch (commitSource)
			{
			case AssetLocation.Memory:
				instancesCompiledCount++;
				break;
			case AssetLocation.Output:
				break;
			case AssetLocation.Local:
				instancesCopiedFromCacheCount++;
				break;
			case AssetLocation.Cache:
				instancesCopiedFromCacheCount++;
				break;
			case AssetLocation.BasePatchStream:
				break;
			}
		}

		private void VerifyInstance(BinaryAsset asset, InstanceDeclaration declaration)
		{
			if (_Current.IsLoaded)
			{
				IAssetBuilderVerifierPlugin plugin = _Current.DocumentProcessor.VerifierPlugins.GetPlugin(asset.Instance.Handle.TypeId);
				if (!plugin.VerifyInstance(declaration))
				{
					_Current.VerificationErrors = true;
					if (!Game.Current.StopsAtDataErrors)
					{
						return;
					}
					throw new BinaryAssetBuilderException(ErrorCode.GameDataVerification, "FATAL: An asset failed the Game Data Verification step.  See previous output.");
				}
			}
		}

		// Returns false if the asset is completed and committed later.
		private bool CompileInstance(BinaryAsset asset, InstanceDeclaration declaration)
		{
			_Tracer.Message("{0}: Compiling {1}", Path.GetFileName(_Current.SourcePath), asset.Instance.ToString());
			if (asset.Instance.XmlNode == null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.DependencyCacheFailure, "Need to compile instance {0} but XML is not loaded. This is a bug.", asset.Instance);
			}
			if (declaration.HasCustomData)
			{
				declaration.CustomDataPath = Path.Combine(asset.CustomDataOutputDirectory, asset.FileBase + ".cdata");
				if (!Directory.Exists(asset.CustomDataOutputDirectory))
				{
					Directory.CreateDirectory(asset.CustomDataOutputDirectory);
				}
			}
			if (declaration.HasCustomData && Directory.Exists(asset.AssetOutputDirectory))
			{
				// An old asset would make the custom data look complete if the build stops while writing it.
				File.Delete(Path.Combine(asset.AssetOutputDirectory, asset.AssetFileName));
			}
			DocumentProcessor processor = _Current.DocumentProcessor;
			DateTime start = DateTime.Now;
			IAssetBuilderPlugin plugin = processor.Plugins.GetPlugin(asset.Instance.Handle.TypeId);
			AssetBuffer buffer = processor.AssetCompiler.Compile(plugin, asset.Instance);
			TimeSpan compileTime = DateTime.Now - start;
			if (buffer == null || buffer.Completion == null)
			{
				asset.Buffer = buffer;
				processor.AddCompileTime(asset.Instance.Handle, compileTime);
				return true;
			}
			string document = DocumentProcessor.CurrentDocument;
			InstanceHandle handle = asset.Instance.Handle;
			processor.AssetCompiler.Add(handle, buffer.Completion, delegate(TimeSpan completionTime)
			{
				processor.AddCompileTime(handle, compileTime + completionTime);
				processor.CommitCompleted(asset, buffer, document);
			});
			return false;
		}

		public void ProcessOverrides()
		{
			foreach (InstanceDeclaration selfInstance in SelfInstances)
			{
				OverrideInstance(selfInstance, new List<InstanceDeclaration>());
			}
		}

		private void GatherUnvalidatedTags()
		{
			Tags.Clear();
			XPathNavigator navigator = XmlDocument.CreateNavigator();
			XPathNodeIterator tags = navigator.Evaluate("/ea:AssetDeclaration/ea:Tags/child::*", _Current.NamespaceManager) as XPathNodeIterator;
			foreach (XPathNavigator tag in tags)
			{
				string name = tag.GetAttribute("name", "");
				if (_Current.Tags.ContainsKey(name))
				{
					throw new BinaryAssetBuilderException(ErrorCode.XmlFormattingError, "Tag '{0}' is defined twice in '{1}'.", name, SourcePath);
				}
				_Current.Tags.Add(name, tag.GetAttribute("value", ""));
			}
		}

		private void GatherDefines()
		{
			SelfDefines.Clear();
			XPathNavigator navigator = XmlDocument.CreateNavigator();
			XPathNodeIterator defines = navigator.Evaluate("/ea:AssetDeclaration/ea:Defines/child::*", _Current.NamespaceManager) as XPathNodeIterator;
			foreach (XPathNavigator define in defines)
			{
				Definition definition = new Definition();
				definition.Document = this;
				definition.OriginalValue = define.GetAttribute("value", "");
				definition.Name = define.GetAttribute("name", "");
				string isOverride = define.GetAttribute("override", "").Trim();
				definition.IsOverride = isOverride == "true" || isOverride == "1";
				_Current.SelfDefines.Add(definition);
			}
		}

		private InclusionType GetInclusionType(XPathNavigator include)
		{
			string type = include.GetAttribute("type", "");
			try
			{
				return (InclusionType)Enum.Parse(typeof(InclusionType), type, true);
			}
			catch (ArgumentException)
			{
				throw new BinaryAssetBuilderException(ErrorCode.XmlFormattingError, "The include of '{0}' in '{1}' has the type '{2}'. It has to be reference, instance or all.", include.GetAttribute("source", ""), SourcePath, type);
			}
		}

		private void GatherUnvalidatedIncludes()
		{
			InclusionItems.Clear();
			XPathNavigator navigator = XmlDocument.CreateNavigator();
			XPathNodeIterator includes = navigator.Evaluate("/ea:AssetDeclaration/ea:Includes/child::*", _Current.NamespaceManager) as XPathNodeIterator;
			foreach (XPathNavigator include in includes)
			{
				string logicalPath = include.GetAttribute("source", "").Trim().ToLower();
				InclusionType type = GetInclusionType(include);
				string physicalPath = FileNameResolver.ResolveInclude(Settings.Current, SourcePath, logicalPath, type).ToLower();
				InclusionItem inclusion = new InclusionItem(logicalPath, physicalPath, type);
				_Current.InclusionItems.Add(inclusion);
				if (inclusion.Type == InclusionType.Instance)
				{
					_Current.DependentFiles.Add(logicalPath);
				}
			}
		}

		private void GatherUnvalidatedInstances()
		{
			SelfInstances.Clear();
			XmlNodeList nodes = XmlDocument.SelectNodes("/ea:AssetDeclaration/child::*", _Current.NamespaceManager);
			foreach (XmlNode node in nodes)
			{
				if (!LoadedXml.IsInstance(node))
				{
					continue;
				}
				InstanceDeclaration instance = new InstanceDeclaration(this);
				instance.XmlNode = node;
				if (!SelfInstances.TryAdd(instance))
				{
					InstanceDeclaration existing = SelfInstances[instance.Handle];
					if (instance.Handle.InstanceName == existing.Handle.InstanceName)
					{
						throw new BinaryAssetBuilderException(ErrorCode.DuplicateInstance, "Duplicate Instance: {0}, in {1} and {2}", instance, instance.Document.SourcePath, existing.Document.SourcePath);
					}
					throw new BinaryAssetBuilderException(ErrorCode.DuplicateInstance, "Duplicate Instance: {0} (other is {1})", instance, existing);
				}
			}
		}

		private void ValidateInstances()
		{
			LoadedXml xml = _Current.Xml;
			StringCollection derivedTypes = _Current.DocumentProcessor.SchemaSet.GetDerivedTypes("BaseInheritableAsset");
			foreach (InstanceDeclaration instance in _Current.SelfInstances)
			{
				ExtendedTypeInformation typeInfo = _Current.DocumentProcessor.Plugins.GetExtendedTypeInformation(instance.Handle.TypeId);
				instance.Handle.TypeHash = typeInfo.TypeHash;
				instance.Handle.InstanceHash = xml.IsValidated ? xml.GetInstanceHash(instance.XmlNode) : HashProvider.GetXmlHash(HashProvider.GetProcessingHash(typeInfo), instance.XmlNode);
				instance.ProcessingHash = typeInfo.ProcessingHash;
				if (derivedTypes != null)
				{
					instance.IsInheritable = derivedTypes.Contains(instance.XmlNode.SchemaInfo.SchemaType.Name);
				}
				if (instance.Handle.TypeName != instance.XmlNode.SchemaInfo.SchemaType.Name)
				{
					throw new BinaryAssetBuilderException(ErrorCode.SchemaValidation, "Type name and element name do not match for {0}.", instance.Handle);
				}
				if (instance.Handle.TypeHash == 0)
				{
					_Tracer.TraceWarning("No type hash found for type {0}.", instance.Handle.TypeName);
				}
				if (Settings.Current.OutputIntermediateXml)
				{
					OutputIntermediateXml(instance);
				}
				MemoryStream refTypeIdData = new MemoryStream();
				BinaryWriter refTypeIds = new BinaryWriter(refTypeIdData);
				List<XmlReference> references = xml.IsValidated ? xml.GetReferences(instance.XmlNode) : LoadedXml.FindReferences(instance.XmlNode, _Current.DocumentProcessor.SchemaSet);
				foreach (XmlReference reference in references)
				{
					HandleReference(instance, reference, refTypeIds);
				}
				foreach (string referencedFile in instance.ReferencedFiles)
				{
					FileHashItem hashItem = null;
					TryGetFileHashItem(referencedFile, out hashItem);
					xml.TakeHash(hashItem);
					refTypeIds.Write(hashItem.Hash);
				}
				if (refTypeIdData.Length > 0)
				{
					instance.Handle.InstanceHash ^= FastHash.GetHashCode(refTypeIdData.GetBuffer());
				}
			}
		}

		private void OutputIntermediateXml(InstanceDeclaration instance)
		{
			XmlWriterSettings writerSettings = new XmlWriterSettings();
			writerSettings.NewLineOnAttributes = true;
			writerSettings.Encoding = Encoding.UTF8;
			writerSettings.Indent = true;
			writerSettings.IndentChars = "\t";
			string finalXmlDirectory = Path.Combine(Settings.Current.IntermediateOutputDirectory, "FinalXml_" + Settings.Current.TargetPlatform.ToString());
			string fileName = Path.Combine(instance.Handle.TypeName, instance.Handle.InstanceName);
			Directory.CreateDirectory(finalXmlDirectory);
			Directory.CreateDirectory(Path.Combine(finalXmlDirectory, instance.Handle.TypeName));
			string outputFileName = Path.Combine(finalXmlDirectory, fileName + Path.GetExtension(LogicalSourcePath));
			try
			{
				XmlWriter writer = XmlWriter.Create(outputFileName, writerSettings);
				XmlElement declaration = ReconstructAssetDeclaration(instance);
				declaration.WriteTo(writer);
				writer.Close();
			}
			catch (Exception e)
			{
				_Tracer.TraceWarning("Warning: Unable to output {0}, reason: {1}", fileName, e.Message);
			}
		}

		private XmlElement ReconstructAssetDeclaration(InstanceDeclaration instance)
		{
			XmlElement declaration = XmlDocument.CreateElement("AssetDeclaration", Settings.Current.AssetNamespace);
			XmlElement tags = XmlDocument.CreateElement("Tags", Settings.Current.AssetNamespace);
			XmlElement tag = XmlDocument.CreateElement("Tag", Settings.Current.AssetNamespace);
			XmlAttribute nameAttribute = XmlDocument.CreateAttribute("name");
			nameAttribute.Value = "SourceXml";
			XmlAttribute tagAttribute = XmlDocument.CreateAttribute("tag");
			tagAttribute.Value = LogicalSourcePath;
			tag.Attributes.Append(nameAttribute);
			tag.Attributes.Append(tagAttribute);
			tags.AppendChild(tag);
			declaration.AppendChild(tags);
			declaration.AppendChild(instance.XmlNode);
			return declaration;
		}

		public void RecordStringHashes()
		{
			foreach (InstanceDeclaration selfInstance in _Current.SelfInstances)
			{
				HashProvider.RecordHash(selfInstance.Handle);
				foreach (InstanceHandle referencedInstance in selfInstance.ReferencedInstances)
				{
					HashProvider.RecordHash(referencedInstance);
				}
				foreach (InstanceHandle weakReferencedInstance in selfInstance.WeakReferencedInstances)
				{
					HashProvider.RecordHash(weakReferencedInstance);
				}
			}
			foreach (string poid in _Current.Poids)
			{
				HashProvider.RecordHash("POID", poid);
			}
			foreach (string hashedString in _Current.Strings)
			{
				HashProvider.RecordHash("STRINGHASH", hashedString);
			}
		}

		private string GetRefTypeName(XmlAttribute[] unhandledAttributes)
		{
			if (unhandledAttributes != null)
			{
				foreach (XmlAttribute attribute in unhandledAttributes)
				{
					if (attribute.NamespaceURI == "uri:ea.com:eala:asset:schema")
					{
						switch (attribute.LocalName)
						{
						case "refType":
							return attribute.Value;
						}
					}
				}
			}
			return null;
		}

		private void HandleReference(InstanceDeclaration instance, XmlReference reference, BinaryWriter refTypeIds)
		{
			XmlNode node = reference.Node;
			switch (reference.Kind)
			{
			case ReferenceKind.Asset:
			case ReferenceKind.WeakAsset:
				HandleAssetReferenceType(node.CreateNavigator(), ref instance, refTypeIds, reference.Kind == ReferenceKind.Asset);
				break;
			case ReferenceKind.File:
				HandleFileReferenceType(node.CreateNavigator(), ref instance);
				break;
			case ReferenceKind.HashedString:
				RecordHashedString(node.SchemaInfo.SchemaType, node.InnerText);
				break;
			}
		}

		private void RecordHashedString(XmlSchemaType type, string text)
		{
			if (!Game.Current.HasSingleStringHashTable)
			{
				HashProvider.RecordHash(type, text);
				return;
			}
			List<string> strings = HashProvider.GetBinName(type) == "POID" ? _Current.Poids : _Current.Strings;
			text = text.Trim();
			if (!strings.Contains(text))
			{
				strings.Add(text);
			}
		}

		private void HandleFileReferenceType(XPathNavigator navigator, ref InstanceDeclaration instance)
		{
			string fileName = navigator.Value.Trim().ToLower();
			FileHashItem item = null;
			TryGetFileHashItem(fileName, out item);
			string resolvedPath = item.Path.ToLower();
			_Current.DependentFiles.Add(fileName);
			navigator.SetValue(resolvedPath);
			instance.ReferencedFiles.Add(fileName);
		}

		private void HandleAssetReferenceType(XPathNavigator navigator, ref InstanceDeclaration instance, BinaryWriter refTypeIds, bool isAssetRef)
		{
			string[] parts = navigator.Value.Trim().Split('\\');
			string reference = parts[0];
			if (!string.IsNullOrEmpty(reference))
			{
				InstanceHandle handle = new InstanceHandle(reference);
				string refTypeName = null;
				if (navigator.SchemaInfo.SchemaElement != null)
				{
					refTypeName = GetRefTypeName(navigator.SchemaInfo.SchemaElement.UnhandledAttributes);
				}
				else if (navigator.SchemaInfo.SchemaAttribute != null)
				{
					refTypeName = GetRefTypeName(navigator.SchemaInfo.SchemaAttribute.UnhandledAttributes);
				}
				if (refTypeName == null && navigator.SchemaInfo.SchemaType != null)
				{
					refTypeName = GetRefTypeName(navigator.SchemaInfo.SchemaType.UnhandledAttributes);
					if (refTypeName == null && Game.Current.HasInheritedReferenceTypes && navigator.SchemaInfo.SchemaType.DerivedBy == XmlSchemaDerivationMethod.Extension)
					{
						refTypeName = GetRefTypeName(navigator.SchemaInfo.SchemaType.BaseXmlSchemaType.UnhandledAttributes);
					}
				}
				if (refTypeName == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.ReferencingError, "Asset reference to '{0}' in '{1}' does not have type (xas:refType missing in schema).", reference, instance);
				}
				refTypeIds.Write(HashProvider.GetCaseSensitiveSymbolHash(refTypeName));
				if (handle.TypeId == 0)
				{
					handle.TypeName = refTypeName;
				}
				else if (isAssetRef)
				{
					XmlSchemaType instanceType = _Current.DocumentProcessor.SchemaSet.GetXmlType(handle.TypeName);
					XmlSchemaType refType = _Current.DocumentProcessor.SchemaSet.GetXmlType(refTypeName);
					if (refType == null)
					{
						throw new BinaryAssetBuilderException(ErrorCode.ReferencingError, "Unable to establish schema type of underlying reference type '{0}'. Make sure it is defined and included in the schema set.", refTypeName);
					}
					if (instanceType == null)
					{
						throw new BinaryAssetBuilderException(ErrorCode.ReferencingError, "Unable to establish schema type of referenced instance '{0}'. Make sure it is defined and included in the schema set.", handle.Name);
					}
					if (!XmlSchemaType.IsDerivedFrom(instanceType, refType, XmlSchemaDerivationMethod.None))
					{
						throw new BinaryAssetBuilderException(ErrorCode.ReferencingError, "Type of instance '{0}' referenced from '{1}' does not appear to be equal to or derived from required reference type '{2}'.", handle.Name, instance.Handle.Name, refTypeName);
					}
				}
				if (isAssetRef)
				{
					instance.ReferencedInstances.Add(handle);
					navigator.SetValue(string.Format("{0}\\{1}", reference, instance.ReferencedInstances.Count - 1));
				}
				else
				{
					instance.WeakReferencedInstances.Add(handle);
				}
			}
		}

		public InstanceDeclaration FindInstance(InstanceHandle handle, FindLocation skipLocation, out FindLocation location)
		{
			location = FindLocation.None;
			InstanceDeclaration instance = null;
			if (_Current.SelfInstances != null && skipLocation != FindLocation.Self && _Current.SelfInstances.TryGetValue(handle, out instance))
			{
				location = FindLocation.Self;
				return instance;
			}
			if (_Current.AllInstances != null && skipLocation != FindLocation.All && _Current.AllInstances.TryGetValue(handle, out instance))
			{
				location = FindLocation.All;
				return instance;
			}
			if (_Current.TentativeInstances != null && skipLocation != FindLocation.Tentative && _Current.TentativeInstances.TryGetValue(handle, out instance))
			{
				location = FindLocation.Tentative;
				return instance;
			}
			if (_Current.ReferenceInstances != null && skipLocation != FindLocation.External && _Current.ReferenceInstances.TryGetValue(handle, out instance))
			{
				location = FindLocation.External;
				return instance;
			}
			return null;
		}

		private InstanceDeclaration ResolveReference(InstanceDeclaration parentInstance, InstanceHandle referenceHandle, out FindLocation location)
		{
			InstanceDeclaration result = FindInstance(referenceHandle, FindLocation.None, out location);
			if (result == null)
			{
				InstanceHandle derivedHandle = new InstanceHandle(referenceHandle.TypeName, referenceHandle.InstanceName);
				StringCollection derivedTypes = _Current.DocumentProcessor.SchemaSet.GetDerivedTypes(referenceHandle.TypeName);
				if (derivedTypes != null)
				{
					FindLocation derivedLocation;
					StringBuilder matches = new StringBuilder();
					int matchCount = 0;
					foreach (string derivedType in derivedTypes)
					{
						derivedHandle.TypeName = derivedType;
						InstanceDeclaration derivedInstance = FindInstance(derivedHandle, FindLocation.None, out derivedLocation);
						if (derivedInstance != null)
						{
							result = derivedInstance;
							location = derivedLocation;
							if (matchCount > 0)
							{
								matches.AppendFormat(", ");
							}
							matches.AppendFormat("'{0}'", derivedHandle.Name);
							matchCount++;
						}
					}
					if (matchCount > 1)
					{
						throw new BinaryAssetBuilderException(ErrorCode.ReferencingError, "Reference to instance '{0}' from '{1}' in 'file://{2}' is ambiguous. Possible matches: {3}.", referenceHandle.Name, parentInstance.Handle.Name, parentInstance.Document.SourcePath, matches);
					}
				}
			}
			return result;
		}

		private void AddOutputInstance(InstanceDeclaration instance)
		{
			if (instance.Handle.TypeHash == 0 || _Current.OutputInstanceSet.ContainsKey(instance.Handle))
			{
				return;
			}
			_Current.OutputInstanceSet.Add(instance.Handle, instance);
			// An instance shared by several streams can find other assets in each of them.
			instance.ValidatedReferencedInstances = new List<InstanceHandle>();
			instance.AllDependentInstances = new InstanceHandleSet();
			foreach (InstanceHandle reference in instance.ReferencedInstances)
			{
				FindLocation location = FindLocation.None;
				InstanceDeclaration referenced = ResolveReference(instance, reference, out location);
				if (referenced != null)
				{
					if (location != FindLocation.External)
					{
						instance.AllDependentInstances.TryAdd(referenced.Handle);
						AddOutputInstance(referenced);
						if (referenced.AllDependentInstances != null)
						{
							foreach (InstanceHandle dependent in referenced.AllDependentInstances)
							{
								instance.AllDependentInstances.TryAdd(dependent);
							}
						}
					}
					instance.ValidatedReferencedInstances.Add(referenced.Handle);
					continue;
				}
				if (Settings.Current.ErrorLevel > 0)
				{
					throw new BinaryAssetBuilderException(ErrorCode.UnknownReference, "Unknown referenced asset: {0}", reference);
				}
				if (_Current.DocumentProcessor.MissingReferences.TryAdd(reference))
				{
					_Tracer.TraceWarning("Unknown asset '{0}' referenced from '{1}' in 'file://{2}'", reference.Name, instance.Handle.Name, instance.Document.SourcePath);
				}
				instance.ValidatedReferencedInstances.Add(reference);
			}
			foreach (InstanceHandle reference in instance.WeakReferencedInstances)
			{
				if (!Game.Current.AddsWeakReferences)
				{
					break;
				}
				FindLocation location = FindLocation.None;
				InstanceDeclaration referenced = ResolveReference(instance, reference, out location);
				if (referenced != null && location == FindLocation.Tentative)
				{
					// The manifest does not list it, as the order of the stream does not follow weak references.
					AddOutputInstance(referenced);
				}
			}
			foreach (string referencedFile in instance.ReferencedFiles)
			{
				FileHashItem hashItem = null;
				if (!instance.Document.TryGetFileHashItem(referencedFile, out hashItem))
				{
					if (Settings.Current.ErrorLevel > 0)
					{
						throw new BinaryAssetBuilderException(ErrorCode.FileNotFound, "Referenced file not found: {0}", referencedFile);
					}
					_Tracer.TraceWarning("Referenced file not found: {0}", referencedFile);
				}
			}
		}

		public void StableSort(OutputManager outputManager)
		{
			_Tracer.TraceInfo("Stable sorting assets");
			List<InstanceDeclaration> finalList = new List<InstanceDeclaration>();
			if (outputManager.BasePatchStreamManifest != null && Game.Current.KeepsBaseStreamOrder)
			{
				_Tracer.TraceInfo("Merging base stream assets from {0}", outputManager.BasePatchStream);
				StableSort_InitializeFromBaseManifest(ref outputManager, ref _Current.OutputInstances, ref finalList);
			}
			_Tracer.TraceInfo("Sorting by schema dependencies");
			TypeDepCompare depCompare = new TypeDepCompare(_Current.DocumentProcessor.SchemaSet.AssetDependencies);
			StreamSorter.Sort(_Current.OutputInstances, depCompare);
			_Tracer.TraceInfo("Sorting by asset dependencies");
			HashSet<InstanceHandle> dependencies = new HashSet<InstanceHandle>();
			foreach (InstanceDeclaration instance in finalList)
			{
				if (instance.AllDependentInstances != null)
				{
					dependencies.UnionWith(instance.AllDependentInstances);
				}
			}
			List<int> candidates = new List<int>();
			foreach (InstanceDeclaration outputInstance in _Current.OutputInstances)
			{
				int index = StableSort_CalcInsertPosition(finalList, outputInstance, depCompare, dependencies, candidates);
				finalList.Insert(index, outputInstance);
				if (outputInstance.AllDependentInstances != null)
				{
					dependencies.UnionWith(outputInstance.AllDependentInstances);
				}
			}
			_Current.OutputInstances = finalList;
		}

		private static void StableSort_InitializeFromBaseManifest(ref OutputManager outputManager, ref List<InstanceDeclaration> outputInstances, ref List<InstanceDeclaration> finalList)
		{
			Manifest basePatchStreamManifest = outputManager.BasePatchStreamManifest;
			foreach (Asset baseAsset in basePatchStreamManifest.Assets)
			{
				InstanceDeclaration instance = FindInstance(baseAsset, outputInstances);
				if (instance != null)
				{
					if (outputManager.GetBinaryAsset(instance, false).GetLocation(AssetLocation.BasePatchStream, AssetLocationOption.None) == AssetLocation.BasePatchStream)
					{
						_Tracer.TraceInfo("Using base stream instance {0}:{1}", instance.Handle.TypeName, instance.Handle.InstanceName);
						finalList.Add(instance);
						outputInstances.Remove(instance);
					}
					else
					{
						_Tracer.TraceInfo("Using patched instance {0}:{1}", instance.Handle.TypeName, instance.Handle.InstanceName);
					}
				}
			}
		}

		private static InstanceDeclaration FindInstance(Asset baseAsset, List<InstanceDeclaration> instances)
		{
			foreach (InstanceDeclaration instance in instances)
			{
				if (baseAsset.TypeId == instance.Handle.TypeId && baseAsset.InstanceId == instance.Handle.InstanceId)
				{
					return instance;
				}
			}
			return null;
		}

		private static int StableSort_CalcInsertPosition(List<InstanceDeclaration> finalList, InstanceDeclaration instance, TypeDepCompare depCompare, HashSet<InstanceHandle> dependencies, List<int> candidates)
		{
			// Unless an earlier asset needs this one, a smaller name of the same type at the end settles the order.
			if (finalList.Count > 0 && !dependencies.Contains(instance.Handle))
			{
				InstanceHandle last = finalList[finalList.Count - 1].Handle;
				if (last.TypeId == instance.Handle.TypeId && string.Compare(instance.Handle.InstanceName, last.InstanceName) > 0)
				{
					return finalList.Count;
				}
			}
			int position = 0;
			int index = 0;
			int typeStart = 0;
			int lastDependency = 0;
			uint dependencyTypeId = 0;
			uint typeId = 0;
			bool typeFound = false;
			// The places behind an asset that might belong before this one. Only the last that does counts, so the comparing waits until the end.
			candidates.Clear();
			foreach (InstanceDeclaration final in finalList)
			{
				if (final.Handle.TypeId != typeId)
				{
					typeStart = index;
					typeId = final.Handle.TypeId;
				}
				if (instance.AllDependentInstances != null && instance.AllDependentInstances.Contains(final.Handle))
				{
					position = index + 1;
					candidates.Clear();
					lastDependency = position;
					if (instance.Handle.TypeId != final.Handle.TypeId)
					{
						typeFound = false;
						dependencyTypeId = final.Handle.TypeId;
					}
				}
				else
				{
					if (final.AllDependentInstances != null && final.AllDependentInstances.Contains(instance.Handle))
					{
						if (typeStart > lastDependency && instance.Handle.TypeId != final.Handle.TypeId)
						{
							position = typeStart;
							candidates.Clear();
						}
						break;
					}
					if (instance.Handle.TypeId == final.Handle.TypeId)
					{
						if (!typeFound)
						{
							position = index;
							candidates.Clear();
							typeFound = true;
						}
						candidates.Add(index);
					}
					else if (final.Handle.TypeId == dependencyTypeId)
					{
						position = index + 1;
						candidates.Clear();
					}
					else
					{
						dependencyTypeId = 0;
						candidates.Add(index);
					}
				}
				index++;
			}
			for (int i = candidates.Count - 1; i >= 0; i--)
			{
				InstanceDeclaration final = finalList[candidates[i]];
				int order = (instance.Handle.TypeId == final.Handle.TypeId) ? string.Compare(instance.Handle.InstanceName, final.Handle.InstanceName) : depCompare.Compare(instance, final);
				if (order > 0)
				{
					return candidates[i] + 1;
				}
			}
			return position;
		}

		public void PrepareOutputInstances(OutputManager outputManager)
		{
			_Current.OutputInstanceSet = new Dictionary<InstanceHandle, InstanceDeclaration>();
			foreach (InstanceDeclaration instance in Instances)
			{
				AddOutputInstance(instance);
			}
			List<InstanceDeclaration> candidates = new List<InstanceDeclaration>(_Current.OutputInstanceSet.Values);
			if (Game.Current.SortsStreamsByHandle)
			{
				candidates.Sort(delegate(InstanceDeclaration left, InstanceDeclaration right) { return left.Handle.CompareTo(right.Handle); });
			}
			foreach (InstanceDeclaration candidate in candidates)
			{
				BinaryAsset asset = outputManager.GetBinaryAsset(candidate, true);
				if (asset != null)
				{
					AssetLocation location = asset.GetLocation(AssetLocation.All, AssetLocationOption.None);
					if (location == AssetLocation.None)
					{
						location = asset.GetLocation(AssetLocation.Local | AssetLocation.Cache, AssetLocationOption.ForceUpdate);
					}
					if (location == AssetLocation.None)
					{
						throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Asset {0} not available.", candidate);
					}
					if ((location & AssetLocation.Output) == 0)
					{
						asset.Commit();
					}
					_Current.OutputInstances.Add(candidate);
					if (Settings.Current.OutputAssetReport)
					{
						AssetReport.RecordAsset(candidate, asset);
					}
				}
			}
			// The assets a linked patch stream takes from its base stream must keep the order they have there.
			if (Settings.Current.StableSort || (Game.Current.KeepsBaseStreamOrder && Settings.Current.LinkedStreams && outputManager.BasePatchStreamManifest != null))
			{
				StableSort(outputManager);
			}
			else
			{
				StreamSorter.Sort(_Current.OutputInstances, new DependencyComparer());
			}
			MemoryStream checksumData = new MemoryStream();
			BinaryWriter writer = new BinaryWriter(checksumData);
			foreach (InstanceDeclaration outputInstance in _Current.OutputInstances)
			{
				writer.Write(outputInstance.Handle.TypeId);
				writer.Write(outputInstance.Handle.TypeHash);
				writer.Write(outputInstance.Handle.InstanceId);
				writer.Write(outputInstance.Handle.InstanceHash);
				writer.Write(outputInstance.ReferencedInstances.Count);
			}
			if (checksumData.Length > 0)
			{
				_Current.OutputChecksum = FastHash.GetHashCode(checksumData.GetBuffer());
			}
			else
			{
				_Current.OutputChecksum = 0;
			}
			_Current.OutputInstanceSet = null;
		}

		public void CacheFromDocument(AssetDeclarationDocument other)
		{
			if (other._Last != null)
			{
				_Last = other._Last;
			}
			else if (other._Current != null && _Last == null)
			{
				_Last = new LastState(other._Current);
				List<InstanceDeclaration> instances = new List<InstanceDeclaration>();
				foreach (InstanceDeclaration instance in other._Current.SelfInstances)
				{
					InstanceDeclaration cached = new InstanceDeclaration();
					cached.CacheFromInstance(instance);
					instances.Add(cached);
				}
				_Last.SelfInstances = new List<InstanceDeclaration>(instances);
			}
		}
	}

	public static class AssetReport
	{
		public static string FileName = "AssetReport.xml";

		public static string FileNameFullyQualified = null;

		public static readonly string TypeName = "AssetReportTable";

		private static XmlWriter AssetRecordWriter = null;

		private static IDictionary<string, bool> RecordedAssets = null;

		public static void RecordAsset(InstanceDeclaration instance, BinaryAsset asset)
		{
			if (instance.Handle == null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Asset report failure");
			}
			if (instance.Handle.TypeName == TypeName || instance.Handle.TypeName == "StringHashTable")
			{
				return;
			}
			if (AssetRecordWriter == null)
			{
				InitAssetRecordWriter();
			}
			RecordAsset(instance.Handle.InstanceName, instance.Handle.TypeName, asset.InstanceFileSize, instance.ValidatedReferencedInstances);
		}

		private static void RecordAsset(string id, string type, int size, IList<InstanceHandle> references)
		{
			string key = MakeAssetReportId(type, id);
			if (RecordedAssets.ContainsKey(key))
			{
				return;
			}
			RecordedAssets.Add(key, true);
			AssetRecordWriter.WriteStartElement("AssetReport", "uri:ea.com:eala:asset");
			AssetRecordWriter.WriteAttributeString("Id", id.ToLower());
			AssetRecordWriter.WriteAttributeString("Type", type);
			AssetRecordWriter.WriteAttributeString("AssetSize", Convert.ToString(size));
			if (references != null)
			{
				foreach (InstanceHandle reference in references)
				{
					AssetRecordWriter.WriteStartElement("Reference");
					AssetRecordWriter.WriteAttributeString("Id", reference.InstanceName.ToLower());
					AssetRecordWriter.WriteAttributeString("Type", reference.TypeName);
					AssetRecordWriter.WriteEndElement();
				}
			}
			AssetRecordWriter.WriteEndElement();
		}

		private static void InitAssetRecordWriter()
		{
			if (!Directory.Exists(Settings.Current.SessionCacheDirectory))
			{
				Directory.CreateDirectory(Settings.Current.SessionCacheDirectory);
			}
			FileNameFullyQualified = Path.Combine(Settings.Current.SessionCacheDirectory, FileName);
			RecordedAssets = new Dictionary<string, bool>();
			BufferedStream output = new BufferedStream(new FileStream(FileNameFullyQualified, FileMode.Create));
			XmlWriterSettings writerSettings = new XmlWriterSettings();
			writerSettings.CloseOutput = true;
			writerSettings.Indent = true;
			writerSettings.IndentChars = "\t";
			AssetRecordWriter = XmlWriter.Create(output, writerSettings);
			AssetRecordWriter.WriteStartElement("AssetDeclaration", "uri:ea.com:eala:asset");
			AssetRecordWriter.WriteStartElement(TypeName);
			AssetRecordWriter.WriteAttributeString("id", "TheAssetReportTable");
		}

		public static string MakeAssetReportId(string typeId, string instanceId)
		{
			return (typeId + "." + instanceId + ".AssetReport").ToLower();
		}

		public static void Close()
		{
			if (AssetRecordWriter == null)
			{
				// No asset was built. The string hashes include the report all the same.
				InitAssetRecordWriter();
			}
			AssetRecordWriter.WriteEndDocument();
			AssetRecordWriter.Flush();
			AssetRecordWriter.Close();
			AssetRecordWriter = null;
			FileNameFullyQualified = null;
			RecordedAssets = null;
		}

		public static void WriteAssetReportInclude(XmlWriter writer)
		{
			writer.WriteStartElement("Includes");
			writer.WriteStartElement("Include");
			writer.WriteAttributeString("type", "all");
			writer.WriteAttributeString("source", FileName);
			writer.WriteEndElement();
			writer.WriteEndElement();
		}
	}

	public class Chunk : IDisposable
	{
		private const int BufferSize = 1048576;

		private static Stack<byte[]> _BufferStack = new Stack<byte[]>();

		private byte[] _Data = GetBuffer();

		private int _BytesRead;

		private static byte[] GetBuffer()
		{
			lock (_BufferStack)
			{
				if (_BufferStack.Count == 0)
				{
					return new byte[BufferSize];
				}
				return _BufferStack.Pop();
			}
		}

		private static void ReleaseBuffer(byte[] buff)
		{
			lock (_BufferStack)
			{
				_BufferStack.Push(buff);
			}
		}

		public byte[] Data
		{
			get
			{
				return _Data;
			}
		}

		public int BytesRead
		{
			get
			{
				return _BytesRead;
			}
			set
			{
				_BytesRead = value;
			}
		}

		public void Dispose()
		{
			if (_Data != null)
			{
				ReleaseBuffer(_Data);
				_Data = null;
			}
		}
	}
}
