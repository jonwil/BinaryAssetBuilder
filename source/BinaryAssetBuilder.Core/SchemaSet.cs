using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Collections.Specialized;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Xml;
using System.Xml.Schema;

namespace BinaryAssetBuilder.Core
{
	// What the text of an element or attribute stands for besides itself
	public enum ReferenceKind
	{
		None,
		Asset,
		WeakAsset,
		File,
		HashedString
	}

	public class SchemaSet
	{
		private class SchemaHashTable : SortedDictionary<XmlSchema, uint>
		{
		}

		private class SchemaFile
		{
			public string Version;

			public byte[] Content;

			public XmlSchema Schema;

			public List<string> Includes = new List<string>();
		}

		private class DependencyList
		{
			public string TypeName;

			public List<uint> Children = new List<uint>();

			public IList<DependencyList> FixedUpChildren;

			public Set<uint> GrandChildren;

			public DependencyList(string typeName)
			{
				TypeName = typeName;
			}
		}

		public const string XmlNamespace = "uri:ea.com:eala:asset";

		private XmlSchemaSet _Schemas;

		private XmlSchemaType _XmlBaseAssetType;

		private XmlSchemaType _XmlBaseInheritableAsset;

		private XmlSchemaType _XmlAssetReferenceType;

		private XmlSchemaType _XmlWeakReferenceType;

		private XmlSchemaType _XmlFileReferenceType;

		private IDictionary<XmlSchemaType, bool> _HashableTypes;

		private ConcurrentDictionary<XmlSchemaType, ReferenceKind> _ReferenceKinds;

		private ConcurrentDictionary<XmlSchemaType, string> _TypeIds;

		private IDictionary<string, string> _SchemaPaths;

		// The files that other threads are reading
		private ConcurrentDictionary<string, Task<SchemaFile>> _SchemaFiles;

		private string _CurrentSchema = "<unknown>";

		private IDictionary<string, StringCollection> _InheritanceMap;

		private IDictionary<uint, int> _AssetDependencies;

		private IDictionary<uint, DependencyList> _DependencyTree;

		private Set<uint> _CircularCheck = new Set<uint>();

		// Changes with the content of the schemas.
		public uint Hash { get; private set; }

		public XmlSchemaSet Schemas
		{
			get
			{
				return _Schemas;
			}
		}

		public XmlSchemaType XmlBaseAssetType
		{
			get
			{
				return _XmlBaseAssetType;
			}
		}

		public XmlSchemaType XmlBaseInheritableAsset
		{
			get
			{
				return _XmlBaseInheritableAsset;
			}
		}

		public XmlSchemaType XmlAssetReferenceType
		{
			get
			{
				return _XmlAssetReferenceType;
			}
		}

		public XmlSchemaType XmlWeakReferenceType
		{
			get
			{
				return _XmlWeakReferenceType;
			}
		}

		public XmlSchemaType XmlFileReferenceType
		{
			get
			{
				return _XmlFileReferenceType;
			}
		}

		public bool IsHashableType(XmlSchemaType type)
		{
			return _HashableTypes.ContainsKey(type);
		}

		public ReferenceKind GetReferenceKind(XmlSchemaType type)
		{
			ReferenceKind kind;
			// This and the next one are for any thread.
			if (!_ReferenceKinds.TryGetValue(type, out kind))
			{
				if (XmlSchemaType.IsDerivedFrom(type, _XmlWeakReferenceType, XmlSchemaDerivationMethod.None))
				{
					kind = ReferenceKind.WeakAsset;
				}
				else if (XmlSchemaType.IsDerivedFrom(type, _XmlAssetReferenceType, XmlSchemaDerivationMethod.None))
				{
					kind = ReferenceKind.Asset;
				}
				else if (XmlSchemaType.IsDerivedFrom(type, _XmlFileReferenceType, XmlSchemaDerivationMethod.None))
				{
					kind = ReferenceKind.File;
				}
				else
				{
					kind = IsHashableType(type) ? ReferenceKind.HashedString : ReferenceKind.None;
				}
				_ReferenceKinds[type] = kind;
			}
			return kind;
		}

		// The text of the TypeId attribute that elements of this type get, or null for a type without a name.
		public string GetTypeId(XmlSchemaType type)
		{
			string typeId;
			if (!_TypeIds.TryGetValue(type, out typeId))
			{
				typeId = type.Name == null ? null : HashProvider.GetCaseSensitiveSymbolHash(type.Name).ToString();
				_TypeIds[type] = typeId;
			}
			return typeId;
		}

		// The date and size of a file, or null if there is no such file
		private static string GetVersion(string path)
		{
			FileInfo file = new FileInfo(path);
			return file.Exists ? file.LastWriteTimeUtc.Ticks + ";" + file.Length : null;
		}

		// Reads a schema in another thread, and then those it includes.
		private Task<SchemaFile> StartReading(string path)
		{
			return _SchemaFiles.GetOrAdd(path, key => Task.Run(delegate
			{
				SchemaFile file = new SchemaFile();
				file.Version = GetVersion(path);
				file.Content = File.ReadAllBytes(path);
				using (StreamReader reader = new StreamReader(new MemoryStream(file.Content)))
				{
					file.Schema = XmlSchema.Read(reader, null);
				}
				foreach (XmlSchemaInclude include in file.Schema.Includes)
				{
					file.Includes.Add(include.SchemaLocation);
				}
				file.Schema.Includes.Clear();
				foreach (string include in file.Includes)
				{
					StartReading(Path.GetFullPath(include, Path.GetDirectoryName(path)));
				}
				return file;
			}));
		}

		private void ReadSchema(string baseDirectory, string schemaFile)
		{
			schemaFile = Path.GetFullPath(schemaFile, baseDirectory);
			_CurrentSchema = schemaFile;
			string key = schemaFile.ToLower();
			if (_SchemaPaths.ContainsKey(key))
			{
				return;
			}
			SchemaFile file = StartReading(schemaFile).GetAwaiter().GetResult();
			_SchemaPaths.Add(key, file.Version);
			Hash = HashProvider.GetDataHash(Hash, file.Content);
			if (Game.Current.SortsTypesInSchemaOrder)
			{
				_Schemas.Add(file.Schema);
			}
			foreach (string include in file.Includes)
			{
				ReadSchema(Path.GetDirectoryName(schemaFile), include);
			}
			if (!Game.Current.SortsTypesInSchemaOrder)
			{
				_Schemas.Add(file.Schema);
			}
		}

		public XmlSchemaType GetXmlType(string typeName)
		{
			try
			{
				return Schemas.GlobalTypes[new XmlQualifiedName(typeName, "uri:ea.com:eala:asset")] as XmlSchemaType;
			}
			catch (Exception)
			{
				return null;
			}
		}

		public IDictionary<uint, int> AssetDependencies
		{
			get
			{
				return _AssetDependencies;
			}
		}

		private void BuildGrandchildren(DependencyList l)
		{
			if (l.FixedUpChildren != null)
			{
				return;
			}
			l.FixedUpChildren = new List<DependencyList>();
			l.GrandChildren = new Set<uint>();
			foreach (uint child in l.Children)
			{
				DependencyList childList;
				if (_DependencyTree.TryGetValue(child, out childList))
				{
					l.FixedUpChildren.Add(childList);
				}
				l.GrandChildren.Add(child);
			}
			foreach (DependencyList fixedUpChild in l.FixedUpChildren)
			{
				BuildGrandchildren(fixedUpChild);
				if (fixedUpChild == l)
				{
					continue;
				}
				foreach (uint grandChild in fixedUpChild.GrandChildren)
				{
					l.GrandChildren.Add(grandChild);
				}
			}
		}

		private void CountReference(uint typeId, XmlAttribute[] unhandled)
		{
			foreach (XmlAttribute attribute in unhandled)
			{
				if (attribute.LocalName == "refType")
				{
					_DependencyTree[typeId].Children.Add(InstanceHandle.GetTypeId(attribute.Value));
					break;
				}
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaObjectCollection items)
		{
			foreach (XmlSchemaObject schemaObject in items)
			{
				XmlSchemaElement element = schemaObject as XmlSchemaElement;
				if (element != null)
				{
					BuildAssetDependencies(typeId, element);
				}
				XmlSchemaAttribute attribute = schemaObject as XmlSchemaAttribute;
				if (attribute != null)
				{
					BuildAssetDependencies(typeId, attribute);
				}
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaComplexContentExtension complex)
		{
			if (complex.Attributes != null)
			{
				BuildAssetDependencies(typeId, complex.Attributes);
			}
			if (complex.Particle != null)
			{
				BuildAssetDependencies(typeId, complex.Particle);
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaSimpleContentExtension simple)
		{
			if (simple.Attributes != null)
			{
				BuildAssetDependencies(typeId, simple.Attributes);
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaContentModel contentModel)
		{
			XmlSchemaComplexContentExtension complex = contentModel.Content as XmlSchemaComplexContentExtension;
			if (complex != null)
			{
				BuildAssetDependencies(typeId, complex);
			}
			XmlSchemaSimpleContentExtension simple = contentModel.Content as XmlSchemaSimpleContentExtension;
			if (contentModel.Content is XmlSchemaSimpleContentExtension)
			{
				BuildAssetDependencies(typeId, simple);
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaParticle particle)
		{
			XmlSchemaChoice choice = particle as XmlSchemaChoice;
			if (choice != null)
			{
				BuildAssetDependencies(typeId, choice.Items);
			}
			XmlSchemaSequence sequence = particle as XmlSchemaSequence;
			if (sequence != null)
			{
				BuildAssetDependencies(typeId, sequence.Items);
			}
			XmlSchemaAll all = particle as XmlSchemaAll;
			if (all != null)
			{
				BuildAssetDependencies(typeId, all.Items);
			}
			XmlSchemaElement element = particle as XmlSchemaElement;
			if (element != null)
			{
				BuildAssetDependencies(typeId, element);
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaComplexType complex)
		{
			if (complex.Attributes != null)
			{
				BuildAssetDependencies(typeId, complex.Attributes);
			}
			if (complex.Particle != null)
			{
				BuildAssetDependencies(typeId, complex.Particle);
			}
			if (complex.ContentModel != null)
			{
				BuildAssetDependencies(typeId, complex.ContentModel);
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaAttribute simple)
		{
			bool isReference = false;
			if (simple.AttributeSchemaType != null)
			{
				BuildAssetDependencies(typeId, simple.AttributeSchemaType);
				isReference = XmlSchemaType.IsDerivedFrom(simple.AttributeSchemaType, _XmlAssetReferenceType, XmlSchemaDerivationMethod.None);
			}
			if (isReference && simple.UnhandledAttributes != null)
			{
				CountReference(typeId, simple.UnhandledAttributes);
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaElement element)
		{
			bool isReference = false;
			if (element.ElementSchemaType != null)
			{
				BuildAssetDependencies(typeId, element.ElementSchemaType);
				isReference = XmlSchemaType.IsDerivedFrom(element.ElementSchemaType, _XmlAssetReferenceType, XmlSchemaDerivationMethod.None);
			}
			if (isReference && element.UnhandledAttributes != null)
			{
				CountReference(typeId, element.UnhandledAttributes);
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaSimpleType simple)
		{
			bool isReference = XmlSchemaType.IsDerivedFrom(simple, _XmlAssetReferenceType, XmlSchemaDerivationMethod.None);
			if (isReference && simple.UnhandledAttributes != null)
			{
				CountReference(typeId, simple.UnhandledAttributes);
			}
		}

		private void BuildAssetDependencies(uint typeId, XmlSchemaType type)
		{
			uint checkedTypeId = 0;
			if (type.Name != null)
			{
				checkedTypeId = InstanceHandle.GetTypeId(type.Name);
				if (_CircularCheck.Contains(checkedTypeId))
				{
					return;
				}
				_CircularCheck.Add(checkedTypeId);
			}
			if (type.BaseXmlSchemaType != null)
			{
				BuildAssetDependencies(typeId, type.BaseXmlSchemaType);
			}
			XmlSchemaComplexType complexType = type as XmlSchemaComplexType;
			if (complexType != null)
			{
				BuildAssetDependencies(typeId, complexType);
				return;
			}
			XmlSchemaSimpleType simpleType = type as XmlSchemaSimpleType;
			if (simpleType != null)
			{
				BuildAssetDependencies(typeId, simpleType);
			}
			else if (checkedTypeId != 0)
			{
				_CircularCheck.Remove(checkedTypeId);
			}
		}

		private void LoadSchemas(Settings settings, bool countDependencies)
		{
			Hash = 0;
			_SchemaPaths = new SortedDictionary<string, string>();
			_SchemaFiles = new ConcurrentDictionary<string, Task<SchemaFile>>(StringComparer.OrdinalIgnoreCase);
			_CircularCheck = new Set<uint>();
			_Schemas = new XmlSchemaSet();
			_InheritanceMap = new SortedDictionary<string, StringCollection>();
			// Types that depend on each other are counted differently depending on which one comes first.
			if (Game.Current.SortsTypesInSchemaOrder)
			{
				_DependencyTree = new Dictionary<uint, DependencyList>();
			}
			else
			{
				_DependencyTree = new SortedDictionary<uint, DependencyList>();
			}
			_HashableTypes = new Dictionary<XmlSchemaType, bool>();
			_ReferenceKinds = new ConcurrentDictionary<XmlSchemaType, ReferenceKind>();
			_TypeIds = new ConcurrentDictionary<XmlSchemaType, string>();
			try
			{
				ReadSchema(Directory.GetCurrentDirectory(), settings.SchemaPath);
			}
			catch (Exception innerException)
			{
				throw new BinaryAssetBuilderException(innerException, ErrorCode.ReadingSchema, "Error encountered in schema '{0}'", _CurrentSchema);
			}
			_SchemaFiles = null;
			_Schemas.Compile();
			SetupHelperSchemaTypes(settings);
			IDictionary<string, StringCollection> dictionary = new SortedDictionary<string, StringCollection>();
			dictionary.Add("BaseAssetType", new StringCollection());
			foreach (XmlSchemaType schemaType in Schemas.GlobalTypes.Values)
			{
				if (!XmlSchemaType.IsDerivedFrom(schemaType, _XmlBaseAssetType, XmlSchemaDerivationMethod.None))
				{
					continue;
				}
				if (countDependencies)
				{
					uint typeId = InstanceHandle.GetTypeId(schemaType.Name);
					_DependencyTree[typeId] = new DependencyList(schemaType.Name);
					BuildAssetDependencies(typeId, schemaType);
				}
				if (schemaType.BaseXmlSchemaType != null && !string.IsNullOrEmpty(schemaType.BaseXmlSchemaType.Name))
				{
					StringCollection derivedTypes = null;
					if (!dictionary.TryGetValue(schemaType.BaseXmlSchemaType.Name, out derivedTypes))
					{
						derivedTypes = new StringCollection();
						dictionary.Add(schemaType.BaseXmlSchemaType.Name, derivedTypes);
					}
					derivedTypes.Add(schemaType.Name);
				}
			}
			if (countDependencies)
			{
				_AssetDependencies = new SortedDictionary<uint, int>();
				foreach (KeyValuePair<uint, DependencyList> pair in _DependencyTree)
				{
					BuildGrandchildren(pair.Value);
					_AssetDependencies[pair.Key] = pair.Value.GrandChildren.Count;
				}
				_DependencyTree.Clear();
				_DependencyTree = null;
			}
			foreach (string key in dictionary.Keys)
			{
				FlattenInheritanceTree(key, dictionary);
			}
		}

		private void SetupHelperSchemaTypes(Settings settings)
		{
			_XmlBaseAssetType = Schemas.GlobalTypes[new XmlQualifiedName("BaseAssetType", "uri:ea.com:eala:asset")] as XmlSchemaType;
			_XmlBaseInheritableAsset = Schemas.GlobalTypes[new XmlQualifiedName("BaseInheritableAsset", "uri:ea.com:eala:asset")] as XmlSchemaType;
			_XmlAssetReferenceType = Schemas.GlobalTypes[new XmlQualifiedName("AssetReference", "uri:ea.com:eala:asset")] as XmlSchemaType;
			_XmlWeakReferenceType = Schemas.GlobalTypes[new XmlQualifiedName("WeakReference", "uri:ea.com:eala:asset")] as XmlSchemaType;
			_XmlFileReferenceType = Schemas.GlobalTypes[new XmlQualifiedName("FileReference", "uri:ea.com:eala:asset")] as XmlSchemaType;
			SetupHashableTypes(settings);
		}

		private void SetupHashableTypes(Settings settings)
		{
			foreach (StringHashBinDescriptor descriptor in settings.StringHashBinDescriptors)
			{
				_HashableTypes.Add(Schemas.GlobalTypes[new XmlQualifiedName(descriptor.SchemaTypeName, "uri:ea.com:eala:asset")] as XmlSchemaType, true);
			}
		}

		// The settings are arguments, as the build can use others by the time the schemas are loaded.
		public SchemaSet(Settings settings, bool countDependencies)
		{
			LoadSchemas(settings, countDependencies);
		}

		public void ReloadIfChanged(Settings settings, bool countDependencies)
		{
			if ((countDependencies && _AssetDependencies == null) || !_SchemaPaths.ContainsKey(Path.GetFullPath(settings.SchemaPath).ToLower()) ||
				_SchemaPaths.AsParallel().Any(schema => GetVersion(schema.Key) != schema.Value))
			{
				LoadSchemas(settings, countDependencies);
			}
		}

		public StringCollection GetDerivedTypes(string typeName)
		{
			StringCollection derivedTypes = null;
			_InheritanceMap.TryGetValue(typeName, out derivedTypes);
			return derivedTypes;
		}

		private bool FlattenInheritanceTree(string typeName, IDictionary<string, StringCollection> dictionary)
		{
			if (_InheritanceMap.ContainsKey(typeName))
			{
				return true;
			}
			StringCollection derivedTypes = null;
			if (!dictionary.TryGetValue(typeName, out derivedTypes))
			{
				return false;
			}
			StringCollection flattened = new StringCollection();
			foreach (string derivedType in derivedTypes)
			{
				flattened.Add(derivedType);
				bool known = true;
				if (!_InheritanceMap.ContainsKey(derivedType))
				{
					known = FlattenInheritanceTree(derivedType, dictionary);
				}
				if (!known)
				{
					continue;
				}
				foreach (string descendant in _InheritanceMap[derivedType])
				{
					flattened.Add(descendant);
				}
			}
			_InheritanceMap.Add(typeName, flattened);
			return true;
		}
	}
}
