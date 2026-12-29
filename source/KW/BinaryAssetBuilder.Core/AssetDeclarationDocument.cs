using System;
using System.Collections.Generic;
using System.Collections.Specialized;
using System.IO;
using System.Text;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;
using System.Xml.XPath;
using EALA.Hash;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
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
						throw new InvalidOperationException(string.Format("Illegal circular dependency found between {0} and {1}", left, right));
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
			private Dictionary<uint, int> _TypeDependencies;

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

			public TypeDepCompare(Dictionary<uint, int> typeDependencies)
			{
				_TypeDependencies = typeDependencies;
			}
		}

		[Serializable]
		private class LastState
		{
			public LastState(CurrentState current)
			{
			}

			public LastState(XmlReader reader)
			{
			}

			public void WriteXml(XmlWriter writer)
			{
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

			public bool Processing;

			public string ChangeReason;

			public bool Changed;

			public DocumentState State;

			public List<Definition> SelfDefines;

			public InstanceSet SelfInstances;

			public List<string> DependentFiles;

			public List<InclusionItem> InclusionItems;

			public Dictionary<string, string> UsedDefines;

			public Set<string> Strings;

			public Set<string> Poids;

			public bool VerificationErrors;

			public FileHashItem HashItem;

			public List<InstanceDeclaration> OutputInstances = new List<InstanceDeclaration>();

			public DefinitionSet AllDefines = new DefinitionSet();

			public InstanceSet Instances = new InstanceSet();

			public InstanceSet AllInstances = new InstanceSet();

			public InstanceSet TentativeInstances = new InstanceSet();

			public InstanceSet ReferenceInstances = new InstanceSet();

			public StringDictionary Tags = new StringDictionary();

			public XmlDocument XmlDocument;

			public XmlNamespaceManager NamespaceManager;

			public DocumentProcessor DocumentProcessor;

			public List<OutputAsset> OutputAssets = new List<OutputAsset>();

			public Dictionary<XmlNode, int> NodeSourceInfoSet;

			public Dictionary<InstanceHandle, InstanceDeclaration> OutputInstanceSet;

			public XmlReader XmlReader;

			public OutputAsset[] LastOutputAssets;

			public uint LastDocumentHash;

			public uint LastDependentFileHash;

			public uint LastIncludePathHash;

			public CurrentState(DocumentProcessor documentProcessor, FileHashItem hashItem, string logicalSourcePath)
			{
				DocumentProcessor = documentProcessor;
				HashItem = hashItem;
				SourcePath = hashItem.Path;
				LogicalSourcePath = logicalSourcePath;
				SourceDirectory = Path.GetDirectoryName(SourcePath);
				DocumentHash = HashItem.Hash;
				string relativePath = FileNameResolver.GetPathFromRoot(SourcePath);
				if (relativePath != null)
				{
					string directoryName = Path.GetDirectoryName(relativePath);
					SourcePathFromRoot = Path.Combine(directoryName, Path.GetFileNameWithoutExtension(SourcePath));
					LogicalSourcePath = "DATA:" + relativePath.Replace('\\', '/');
				}
				else
				{
					SourcePathFromRoot = Path.GetFileNameWithoutExtension(SourcePath);
				}
			}

			public void FromLast(AssetDeclarationDocument document, LastState last)
			{
			}

			public void FromScratch()
			{
				InclusionItems = new List<InclusionItem>();
				DependentFiles = new List<string>();
				UsedDefines = new Dictionary<string, string>();
				SelfDefines = new List<Definition>();
				SelfInstances = new InstanceSet();
				Poids = new Set<string>();
				Strings = new Set<string>();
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

		[NonSerialized]
		private CurrentState _Current;

		public void WriteXml(XmlWriter writer)
		{
			if (_Last != null)
			{
				_Last.WriteXml(writer);
			}
		}

		public void ReadXml(XmlReader reader)
		{
		}

		public XmlSchema GetSchema()
		{
			return null;
		}

		public Set<string> Poids
		{
			get
			{
				return _Current.Poids;
			}
		}

		public Set<string> Strings
		{
			get
			{
				return _Current.Strings;
			}
		}

		public FileHashItem HashItem
		{
			get
			{
				return _Current.HashItem;
			}
		}

		public OutputAsset[] LastOutputAssets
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

		public bool Processing
		{
			get
			{
				if (_Current != null)
				{
					return _Current.Processing;
				}
				return false;
			}
			set
			{
				_Current.Processing = value;
			}
		}

		public DefinitionSet AllDefines
		{
			get
			{
				return _Current.AllDefines;
			}
		}

		public Dictionary<string, string> UsedDefines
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
				return _Current.XmlDocument;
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

		public void SetChanged(string reason)
		{
			_Current.ChangeReason = (reason == null && _Current.ChangeReason == null) ? string.Empty : reason;
			_Current.Changed = true;
		}

		public void Reset()
		{
			_Current.XmlDocument = null;
		}

		public AssetDeclarationDocument()
		{
		}

		public AssetDeclarationDocument(DocumentProcessor documentProcessor, FileHashItem hashItem, string logicalPath)
		{
			Open(documentProcessor, hashItem, logicalPath);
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
						BinaryAsset asset = outputManager.GetBinaryAsset(instance, false);
						if (asset != null && asset.GetLocation(AssetLocation.All, AssetLocationOption.None) == AssetLocation.None)
						{
							reloadReason = "previous output missing";
							break;
						}
						ExtendedTypeInformation typeInfo = _Current.DocumentProcessor.Plugins.GetExtendedTypeInformation(instance.Handle.TypeId);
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
					inclusion.PhysicalPath = FileNameResolver.ResolvePath(SourceDirectory, inclusion.LogicalPath).ToLower();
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
				Load(reloadReason);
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
				if (TryGetFileHashItem(inclusion.LogicalPath, out hashItem))
				{
					_Current.IncludePathHash = FastHash.GetHashCode(_Current.IncludePathHash, hashItem.Path.ToLower());
				}
			}
		}

		public void LoadXml(bool updateDependentFiles)
		{
			if (_Current.XmlDocument != null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Document {0} attempted to load twice.", _Current.SourcePath);
			}
			FileNameXmlResolver xmlResolver = FileNameResolver.GetXmlResolver(SourceDirectory);
			if (!File.Exists(_Current.SourcePath))
			{
				string emptyDocument = "<?xml version='1.0' encoding='UTF-8'?>\n<AssetDeclaration xmlns=\"uri:ea.com:eala:asset\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n</AssetDeclaration>";
				_Current.XmlReader = XmlReader.Create(new StringReader(emptyDocument));
			}
			else
			{
				_Current.XmlReader = XmlReader.Create(_Current.SourcePath);
			}
			_Current.XmlDocument = new XmlDocument();
			XmlReader reader = XIncludingReaderWrapper.GetReader(_Current.XmlReader, xmlResolver);
			if (reader == null)
			{
				reader = _Current.XmlReader;
			}
			_Current.NodeSourceInfoSet = new Dictionary<XmlNode, int>();
			try
			{
				_Current.XmlDocument.NodeInserted += NodeInsertedHandler;
				_Current.XmlDocument.Load(reader);
				_Current.XmlDocument.NodeInserted -= NodeInsertedHandler;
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
				_Current.XmlReader.Close();
			}
			if (updateDependentFiles)
			{
				foreach (PathMapItem path in xmlResolver.Paths)
				{
					_Current.DependentFiles.Add(path.SourceUri.ToLower());
				}
			}
			_Current.NamespaceManager = new XmlNamespaceManager(reader.NameTable);
			_Current.NamespaceManager.AddNamespace("ea", "uri:ea.com:eala:asset");
			_Current.NamespaceManager.AddNamespace("ms", "urn:schemas-microsoft-com:xslt");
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

		private void NodeInsertedHandler(object sender, XmlNodeChangedEventArgs e)
		{
			IXmlLineInfo lineInfo = _Current.XmlReader as IXmlLineInfo;
			if (lineInfo.HasLineInfo())
			{
				_Current.NodeSourceInfoSet.Add(e.Node, lineInfo.LineNumber);
			}
		}

		public void Open(DocumentProcessor documentProcessor, FileHashItem hashItem, string logicalPath)
		{
			if (_Current != null && _Current.State == DocumentState.Complete)
			{
				return;
			}
			_Current = new CurrentState(documentProcessor, hashItem, logicalPath);
			if (_Last != null)
			{
				_Current.FromLast(this, _Last);
			}
			else
			{
				Load("New Document");
			}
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
			_Current = null;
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
			_Current.XmlDocument.Schemas.Add(_Current.DocumentProcessor.SchemaSet.Schemas);
			_Current.XmlDocument.Validate(HandleValidationEvents);
			_Current.NodeSourceInfoSet.Clear();
			_Current.NodeSourceInfoSet = null;
			ValidateInstances();
			UpdateDocumentHashes();
		}

		private bool TryGetFileHashItem(string logicalPath, out FileHashItem item)
		{
			string path = FileNameResolver.ResolvePath(SourceDirectory, logicalPath);
			return _Current.DocumentProcessor.Cache.TryGetFile(path, out item);
		}

		public void HandleValidationEvents(object sender, ValidationEventArgs e)
		{
			XmlSchemaValidationException validationError = e.Exception as XmlSchemaValidationException;
			if (validationError != null)
			{
				XmlNode node = validationError.SourceObject as XmlNode;
				int lineNumber = 0;
				if (node != null && _Current.NodeSourceInfoSet.TryGetValue(node, out lineNumber))
				{
					throw new BinaryAssetBuilderException(ErrorCode.SchemaValidation, "XML validation error encountered in '{0}' near line {1}:\n   {2}", SourcePath, lineNumber, e.Message);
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
			if (node.Attributes != null)
			{
				foreach (XmlAttribute attribute in node.Attributes)
				{
					if (attribute.Value.Length > 0 && attribute.Value[0] == '=')
					{
						attribute.Value = eval.Evaluate(attribute.Value);
					}
				}
			}
			if (node.Value != null && node.Value.Length > 0 && node.Value[0] == '=')
			{
				node.Value = eval.Evaluate(node.Value);
			}
			if (node.ChildNodes != null)
			{
				foreach (XmlNode childNode in node.ChildNodes)
				{
					ProcessExpressionsInNode(eval, childNode);
				}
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
			instance.PrevalidationXmlHash = HashProvider.GetTextHash(instance.XmlNode.OuterXml);
		}

		public void MergeInstances()
		{
			Instances.Clear();
			Instances.Add(SelfInstances);
			Instances.Add(AllInstances);
		}

		public void ProcessInstances(OutputManager outputManager, ref int instancesCompiledCount, ref int instancesCopiedFromCacheCount)
		{
			foreach (InstanceDeclaration instance in SelfInstances)
			{
				ExtendedTypeInformation typeInfo = _Current.DocumentProcessor.Plugins.GetExtendedTypeInformation(instance.Handle.TypeId);
				instance.HasCustomData = typeInfo.HasCustomData;
				BinaryAsset asset = outputManager.GetBinaryAsset(instance, true);
				if (asset == null)
				{
					continue;
				}
				AssetLocation location = asset.GetLocation(AssetLocation.All, AssetLocationOption.None);
				if (location == AssetLocation.None)
				{
					_Tracer.Message("{0}: Compiling {1}", Path.GetFileName(_Current.SourcePath), asset.Instance.ToString());
					if (asset.Instance.XmlNode == null)
					{
						throw new BinaryAssetBuilderException(ErrorCode.DependencyCacheFailure, "Need to compile instance {0} but XML is not loaded. This is a bug.", asset.Instance);
					}
					if (instance.HasCustomData)
					{
						instance.CustomDataPath = Path.Combine(asset.CustomDataOutputDirectory, asset.FileBase + ".cdata");
						if (!Directory.Exists(asset.CustomDataOutputDirectory))
						{
							Directory.CreateDirectory(asset.CustomDataOutputDirectory);
						}
						if (Directory.Exists(asset.AssetOutputDirectory))
						{
							// An old asset would make the custom data look complete if the build stops while writing it.
							File.Delete(Path.Combine(asset.AssetOutputDirectory, asset.AssetFileName));
						}
					}
					IAssetBuilderPlugin plugin = _Current.DocumentProcessor.Plugins.GetPlugin(asset.Instance.Handle.TypeId);
					asset.Buffer = plugin.ProcessInstance(asset.Instance);
				}
				if (_Current.IsLoaded)
				{
					IAssetBuilderVerifierPlugin verifier = _Current.DocumentProcessor.VerifierPlugins.GetPlugin(asset.Instance.Handle.TypeId);
					if (!verifier.VerifyInstance(instance))
					{
						_Current.VerificationErrors = true;
					}
				}
				AssetLocation committedFrom = asset.Commit();
				switch (committedFrom)
				{
				case AssetLocation.Memory:
					instancesCompiledCount++;
					break;
				case AssetLocation.Local:
					instancesCopiedFromCacheCount++;
					break;
				case AssetLocation.Cache:
					instancesCopiedFromCacheCount++;
					break;
				case AssetLocation.Output:
				case AssetLocation.BasePatchStream:
					break;
				}
				if (committedFrom != AssetLocation.BasePatchStream)
				{
					_Current.DocumentProcessor.AddLastWrittenAsset(asset);
				}
				if (!instance.IsInheritable)
				{
					instance.XmlNode = null;
				}
			}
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
			XPathNavigator navigator = _Current.XmlDocument.CreateNavigator();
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
			XPathNavigator navigator = _Current.XmlDocument.CreateNavigator();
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
			XPathNavigator navigator = _Current.XmlDocument.CreateNavigator();
			XPathNodeIterator includes = navigator.Evaluate("/ea:AssetDeclaration/ea:Includes/child::*", _Current.NamespaceManager) as XPathNodeIterator;
			foreach (XPathNavigator include in includes)
			{
				string logicalPath = include.GetAttribute("source", "").Trim().ToLower();
				string physicalPath = FileNameResolver.ResolvePath(SourceDirectory, logicalPath).ToLower();
				InclusionItem inclusion = new InclusionItem(logicalPath, physicalPath, GetInclusionType(include));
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
			XmlNodeList nodes = _Current.XmlDocument.SelectNodes("/ea:AssetDeclaration/child::*", _Current.NamespaceManager);
			foreach (XmlNode node in nodes)
			{
				if (node.Name == "Includes" || node.Name == "Tags" || node.Name == "Defines")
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
			StringCollection derivedTypes = _Current.DocumentProcessor.SchemaSet.GetDerivedTypes("BaseInheritableAsset");
			foreach (InstanceDeclaration instance in _Current.SelfInstances)
			{
				ExtendedTypeInformation typeInfo = _Current.DocumentProcessor.Plugins.GetExtendedTypeInformation(instance.Handle.TypeId);
				uint textHash = HashProvider.GetTextHash(typeInfo.ProcessingHash, DocumentProcessor.Version.ToString());
				instance.Handle.TypeHash = typeInfo.TypeHash;
				instance.Handle.InstanceHash = HashProvider.GetTextHash(textHash, instance.XmlNode.OuterXml);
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
					XmlWriterSettings writerSettings = new XmlWriterSettings();
					writerSettings.NewLineOnAttributes = true;
					writerSettings.Encoding = Encoding.ASCII;
					writerSettings.Indent = true;
					writerSettings.IndentChars = "\t";
					string finalXmlDirectory = Path.Combine(Settings.Current.OutputDirectory, "FinalXml");
					string fileName = instance.Handle.TypeName + "." + instance.Handle.InstanceName;
					Directory.CreateDirectory(finalXmlDirectory);
					XmlWriter writer = XmlWriter.Create(Path.Combine(finalXmlDirectory, fileName + ".xml"), writerSettings);
					instance.XmlNode.WriteTo(writer);
					writer.Close();
				}
				XPathNavigator navigator = instance.XmlNode.CreateNavigator();
				XPathNodeIterator descendants = navigator.SelectDescendants("", "uri:ea.com:eala:asset", true);
				MemoryStream refTypeIdData = new MemoryStream();
				BinaryWriter refTypeIds = new BinaryWriter(refTypeIdData);
				foreach (XPathNavigator element in descendants)
				{
					HandleReferenceType(instance, element, refTypeIds);
					if (element.HasAttributes)
					{
						element.MoveToFirstAttribute();
						do
						{
							HandleReferenceType(instance, element, refTypeIds);
						}
						while (element.MoveToNextAttribute());
						element.MoveToParent();
					}
					if (element.SchemaInfo != null && element.SchemaInfo.SchemaType != null && element.SchemaInfo.SchemaType.Name != null)
					{
						element.CreateAttribute("", "TypeId", "", HashProvider.GetCaseSensitiveSymbolHash(element.SchemaInfo.SchemaType.Name).ToString());
					}
				}
				foreach (string referencedFile in instance.ReferencedFiles)
				{
					FileHashItem hashItem = null;
					TryGetFileHashItem(referencedFile, out hashItem);
					refTypeIds.Write(hashItem.Hash);
				}
				if (refTypeIdData.Length > 0)
				{
					instance.Handle.InstanceHash ^= FastHash.GetHashCode(refTypeIdData.GetBuffer());
				}
			}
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
				HashProvider.RecordStringHash(poid, HashProvider.GetCaseInsensitiveSymbolHash(poid));
			}
			foreach (string hashedString in _Current.Strings)
			{
				HashProvider.RecordStringHash(hashedString, HashProvider.GetCaseSensitiveSymbolHash(hashedString));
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

		private void HandleReferenceType(InstanceDeclaration instance, XPathNavigator navigator, BinaryWriter refTypeIds)
		{
			if (navigator.SchemaInfo == null || navigator.SchemaInfo.SchemaType == null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Element {0} in instance {1} doesn't have a schema type.", navigator.Name, instance);
			}
			bool isWeakReference = XmlSchemaType.IsDerivedFrom(navigator.SchemaInfo.SchemaType, _Current.DocumentProcessor.SchemaSet.XmlWeakReferenceType, XmlSchemaDerivationMethod.None);
			bool isReference = !isWeakReference && XmlSchemaType.IsDerivedFrom(navigator.SchemaInfo.SchemaType, _Current.DocumentProcessor.SchemaSet.XmlAssetReferenceType, XmlSchemaDerivationMethod.None);
			if (isWeakReference || isReference)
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

						if (refTypeName == null && navigator.SchemaInfo.SchemaType.DerivedBy == XmlSchemaDerivationMethod.Extension)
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
					else if (isReference)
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
					if (isReference)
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
			else if (XmlSchemaType.IsDerivedFrom(navigator.SchemaInfo.SchemaType, _Current.DocumentProcessor.SchemaSet.XmlFileReferenceType, XmlSchemaDerivationMethod.None))
			{
				string fileName = navigator.Value.Trim().ToLower();
				FileHashItem hashItem = null;
				TryGetFileHashItem(fileName, out hashItem);
				string filePath = hashItem.Path.ToLower();
				_Current.DependentFiles.Add(fileName);
				navigator.SetValue(filePath);
				instance.ReferencedFiles.Add(fileName);
			}
			else if (object.Equals(navigator.SchemaInfo.SchemaType, _Current.DocumentProcessor.SchemaSet.XmlStringHashType))
			{
				Strings.Add(navigator.Value.Trim());
			}
			else if (object.Equals(navigator.SchemaInfo.SchemaType, _Current.DocumentProcessor.SchemaSet.XmlPoidType))
			{
				Poids.Add(navigator.Value.Trim());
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
					_Tracer.TraceWarning("Unknown asset '{0}' referenced from '{1}'\n    in 'file://{2}'", reference.Name, instance.Handle.Name, instance.Document.SourcePath);
				}
				instance.ValidatedReferencedInstances.Add(reference);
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

		public void StableSort()
		{
			_Tracer.TraceInfo("Stable sorting assets");
			TypeDepCompare comparer = new TypeDepCompare(_Current.DocumentProcessor.SchemaSet.AssetDependencies);
			_Current.OutputInstances.Sort(comparer);
			List<InstanceDeclaration> sorted = new List<InstanceDeclaration>();
			foreach (InstanceDeclaration instance in _Current.OutputInstances)
			{
				int insertIndex = 0;
				int index = 0;
				int typeStartIndex = 0;
				int afterDependencyIndex = 0;
				uint dependencyTypeId = 0;
				uint currentTypeId = 0;
				bool sameTypeFound = false;
				foreach (InstanceDeclaration other in sorted)
				{
					if (other.Handle.TypeId != currentTypeId)
					{
						typeStartIndex = index;
						currentTypeId = other.Handle.TypeId;
					}
					if (instance.AllDependentInstances != null && instance.AllDependentInstances.Contains(other.Handle))
					{
						insertIndex = index + 1;
						afterDependencyIndex = insertIndex;
						if (instance.Handle.TypeId != other.Handle.TypeId)
						{
							sameTypeFound = false;
							dependencyTypeId = other.Handle.TypeId;
						}
					}
					else
					{
						if (other.AllDependentInstances != null && other.AllDependentInstances.Contains(instance.Handle))
						{
							if (typeStartIndex > afterDependencyIndex && instance.Handle.TypeId != other.Handle.TypeId)
							{
								insertIndex = typeStartIndex;
							}
							break;
						}
						if (instance.Handle.TypeId == other.Handle.TypeId)
						{
							if (!sameTypeFound)
							{
								insertIndex = index;
								sameTypeFound = true;
							}
							if (string.Compare(instance.Handle.InstanceName, other.Handle.InstanceName) > 0)
							{
								insertIndex = index + 1;
							}
						}
						else if (other.Handle.TypeId == dependencyTypeId)
						{
							insertIndex = index + 1;
						}
						else
						{
							dependencyTypeId = 0;
							if (comparer.Compare(instance, other) > 0)
							{
								insertIndex = index + 1;
							}
						}
					}
					index++;
				}
				sorted.Insert(insertIndex, instance);
			}
			_Current.OutputInstances = sorted;
		}

		public void PrepareOutputInstances(OutputManager outputManager)
		{
			_Current.OutputInstanceSet = new Dictionary<InstanceHandle, InstanceDeclaration>();
			foreach (InstanceDeclaration instance in Instances)
			{
				AddOutputInstance(instance);
			}
			foreach (InstanceDeclaration candidate in _Current.OutputInstanceSet.Values)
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
				}
			}
			if (Settings.Current.StableSort)
			{
				StableSort();
			}
			else
			{
				_Current.OutputInstances.Sort(new DependencyComparer());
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
	}
}
