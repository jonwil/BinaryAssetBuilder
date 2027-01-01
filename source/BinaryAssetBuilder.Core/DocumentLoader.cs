using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Threading;
using System.Threading.Tasks;
using System.Xml;
using System.Xml.Schema;

namespace BinaryAssetBuilder.Core
{
	// LinkedList.Find only uses this Equals through IEquatable.
	internal class XmlNodeWithMetaData : IEquatable<XmlNodeWithMetaData>
	{
		public XmlNode Node;

		public int LineNumber;

		public XmlNodeWithMetaData(XmlNode node, int line)
		{
			Node = node;
			LineNumber = line;
		}

		public bool Equals(XmlNodeWithMetaData other)
		{
			return Node.Equals(other.Node);
		}
	}

	// An element or attribute of an instance whose text stands for something else
	internal struct XmlReference
	{
		public XmlNode Node;

		public ReferenceKind Kind;
	}

	// The XML of a document
	internal class LoadedXml
	{
		private class InstanceInfo
		{
			public uint PrevalidationXmlHash;

			public uint InstanceHash;

			public List<XmlReference> References;
		}

		private readonly IXmlLineInfo _LineInfo;

		private Dictionary<XmlNode, InstanceInfo> _Instances;

		// The files that the instances refer to
		private readonly Dictionary<string, FileVersion> _Files = new Dictionary<string, FileVersion>();

		public readonly XmlDocument XmlDocument = new XmlDocument();

		public readonly XmlNameTable NameTable;

		// Knows what was taken in with xi:include.
		public readonly FileNameXmlResolver Resolver;

		public readonly LinkedList<XmlNodeWithMetaData> NodeSourceInfoSet = new LinkedList<XmlNodeWithMetaData>();

		// Whether the node source info is complete
		public readonly bool TracksLineNumbers;

		// About how much memory it takes
		public readonly long XmlSize;

		// If this is set, the document agrees with the schemas, it has no expressions and nothing in it inherits from anything.
		public bool IsValidated
		{
			get
			{
				return _Instances != null;
			}
		}

		public LoadedXml(XmlReader source, FileNameXmlResolver resolver, bool trackLineNumbers)
		{
			XmlReader reader = XIncludingReaderWrapper.GetReader(source, resolver) ?? source;
			_LineInfo = source as IXmlLineInfo;
			TracksLineNumbers = trackLineNumbers;
			Resolver = resolver;
			if (trackLineNumbers)
			{
				XmlDocument.NodeInserted += NodeInsertedHandler;
			}
			long allocated = GC.GetAllocatedBytesForCurrentThread();
			XmlDocument.Load(reader);
			XmlSize = GC.GetAllocatedBytesForCurrentThread() - allocated;
			if (trackLineNumbers)
			{
				XmlDocument.NodeInserted -= NodeInsertedHandler;
			}
			NameTable = reader.NameTable;
		}

		private void NodeInsertedHandler(object sender, XmlNodeChangedEventArgs e)
		{
			if (_LineInfo.HasLineInfo())
			{
				NodeSourceInfoSet.AddFirst(new XmlNodeWithMetaData(e.Node, _LineInfo.LineNumber));
			}
		}

		public static bool IsInstance(XmlNode node)
		{
			return node.NodeType == XmlNodeType.Element && node.Name != "Includes" && node.Name != "Tags" && node.Name != "Defines";
		}

		public uint GetPrevalidationXmlHash(XmlNode instance)
		{
			return _Instances[instance].PrevalidationXmlHash;
		}

		public uint GetInstanceHash(XmlNode instance)
		{
			return _Instances[instance].InstanceHash;
		}

		public List<XmlReference> GetReferences(XmlNode instance)
		{
			return _Instances[instance].References;
		}

		public void TakeHash(FileHashItem file)
		{
			FileVersion version;
			if (_Files.TryGetValue(file.Path, out version))
			{
				file.TakeHash(version);
			}
		}

		// Returns the references in an element, its attributes and what is below it, and gives each element the id of its type.
		public static List<XmlReference> FindReferences(XmlNode instance, SchemaSet schemas)
		{
			List<XmlReference> references = new List<XmlReference>();
			FindReferences(instance, schemas, references);
			return references;
		}

		private static void FindReferences(XmlNode node, SchemaSet schemas, List<XmlReference> references)
		{
			XmlElement element = node as XmlElement;
			if (element != null && element.NamespaceURI == SchemaSet.XmlNamespace)
			{
				AddReference(element, schemas, references);
				if (element.HasAttributes)
				{
					foreach (XmlAttribute attribute in element.Attributes)
					{
						if (attribute.NamespaceURI != "http://www.w3.org/2000/xmlns/")
						{
							AddReference(attribute, schemas, references);
						}
					}
				}
				string typeId = schemas.GetTypeId(element.SchemaInfo.SchemaType);
				if (typeId != null)
				{
					XmlAttribute typeIdAttribute = element.OwnerDocument.CreateAttribute("TypeId");
					typeIdAttribute.Value = typeId;
					element.Attributes.Append(typeIdAttribute);
				}
			}
			for (XmlNode child = node.FirstChild; child != null; child = child.NextSibling)
			{
				FindReferences(child, schemas, references);
			}
		}

		private static void AddReference(XmlNode node, SchemaSet schemas, List<XmlReference> references)
		{
			XmlSchemaType type = node.SchemaInfo.SchemaType;
			if (type == null)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "The element or attribute {0} doesn't have a schema type.", node.Name);
			}
			ReferenceKind kind = schemas.GetReferenceKind(type);
			if (kind != ReferenceKind.None)
			{
				references.Add(new XmlReference { Node = node, Kind = kind });
			}
		}

		// Checks the document against the schemas if the build does not change it before it does that. Returns false if it
		// has to be loaded once more, because it has an error or the build would not find in it what was in the file.
		public bool Validate(SchemaSet schemas, PluginRegistry plugins, Settings settings, string directory)
		{
			XmlElement root = XmlDocument.DocumentElement;
			for (XmlNode node = root.FirstChild; node != null; node = node.NextSibling)
			{
				if (IsInstance(node) && (node.Attributes["id"] == null || node.Attributes["inheritFrom"] != null || HasExpression(node)))
				{
					return true;
				}
			}
			Dictionary<XmlNode, InstanceInfo> instances = new Dictionary<XmlNode, InstanceInfo>();
			for (XmlNode node = root.FirstChild; node != null; node = node.NextSibling)
			{
				if (IsInstance(node))
				{
					InstanceInfo instance = new InstanceInfo();
					instance.PrevalidationXmlHash = HashProvider.GetXmlHash(node);
					instances.Add(node, instance);
				}
			}
			int attributeCount = CountOtherAttributes(root);
			bool isValid = true;
			XmlDocument.Schemas = schemas.Schemas;
			XmlDocument.Validate((sender, e) => isValid = false);
			if (!isValid || CountOtherAttributes(root) != attributeCount)
			{
				return false;
			}
			foreach (KeyValuePair<XmlNode, InstanceInfo> instance in instances)
			{
				if (instance.Key.Attributes["inheritFrom"] != null)
				{
					return false;
				}
				// The validation writes the default values of empty elements into them, so this hash can only be made after it.
				instance.Value.InstanceHash = HashProvider.GetXmlHash(HashProvider.GetProcessingHash(plugins.GetExtendedTypeInformation(InstanceHandle.GetTypeId(instance.Key.Name))), instance.Key);
				instance.Value.References = FindReferences(instance.Key, schemas);
				foreach (XmlReference reference in instance.Value.References)
				{
					if (reference.Kind == ReferenceKind.File)
					{
						ReadFile(FileNameResolver.FindPath(settings, directory, reference.Node.InnerText.Trim().ToLower()).ToLower());
					}
				}
			}
			_Instances = instances;
			return true;
		}

		private void ReadFile(string path)
		{
			FileInfo file = new FileInfo(path);
			if (file.Exists && !_Files.ContainsKey(path))
			{
				FileVersion version = new FileVersion(file);
				using (FileStream stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read, 0, FileOptions.SequentialScan))
				{
					version.Hash = FileHashItem.GetHash(stream);
				}
				_Files.Add(path, version);
			}
		}

		public static bool IsExpression(string value)
		{
			return value != null && value.Length > 0 && value[0] == '=';
		}

		private static bool HasExpression(XmlNode node)
		{
			XmlElement element = node as XmlElement;
			// An element makes its list of attributes when it is asked for, even if there are none.
			if (element != null && element.HasAttributes)
			{
				foreach (XmlAttribute attribute in element.Attributes)
				{
					if (IsExpression(attribute.Value))
					{
						return true;
					}
				}
			}
			if (IsExpression(node.Value))
			{
				return true;
			}
			for (XmlNode child = node.FirstChild; child != null; child = child.NextSibling)
			{
				if (HasExpression(child))
				{
					return true;
				}
			}
			return false;
		}

		// The attributes of the tags, definitions and includes. The schemas can add some with their default values.
		private static int CountOtherAttributes(XmlElement root)
		{
			int count = 0;
			for (XmlNode node = root.FirstChild; node != null; node = node.NextSibling)
			{
				if (node.NodeType == XmlNodeType.Element && !IsInstance(node))
				{
					foreach (XmlNode child in node.ChildNodes)
					{
						XmlElement element = child as XmlElement;
						count += element != null && element.HasAttributes ? element.Attributes.Count : 0;
					}
				}
			}
			return count;
		}
	}

	// Loads the documents that the build comes to next in other threads. What cannot be loaded this way, for whatever reason, the
	// build loads itself, so everything comes out as if there was no such thing. The public methods are for the thread of the build.
	public class DocumentLoader
	{
		// What a document includes, as far as it was not loaded yet
		private class Inclusions
		{
			public IList<InclusionItem> Items;

			public string Configuration;

			public Settings Settings;

			// The first one after that which the build is at
			public int Next;

			// The first one that was not looked at yet
			public int Ahead;

			public List<Job> Jobs = new List<Job>();
		}

		private class Job
		{
			private const int Waiting = 0;

			private const int Started = 1;

			private const int Cancelled = 2;

			private readonly DocumentLoader _Loader;

			private readonly FileInfo _File;

			private readonly Inclusions _Origin;

			private int _State;

			private Task _Task;

			private LoadedXml _Result;

			// What there was to say while it was loaded
			private readonly List<Action> _Messages = new List<Action>();

			public readonly FileVersion Version;

			// What the document includes, or null as long as that is not known
			public Inclusions Inclusions;

			public bool IsVisited;

			public bool IsTaken;

			public Job(DocumentLoader loader, FileInfo file, Inclusions origin)
			{
				_Loader = loader;
				_File = file;
				_Origin = origin;
				Version = new FileVersion(file);
			}

			public bool IsPath(string path)
			{
				return string.Equals(_File.FullName, path, StringComparison.OrdinalIgnoreCase);
			}

			public void Start()
			{
				_Task = Task.Factory.StartNew(Run, CancellationToken.None, TaskCreationOptions.None, _Loader._Scheduler);
			}

			private void Run()
			{
				if (Interlocked.CompareExchange(ref _State, Started, Waiting) != Waiting)
				{
					return;
				}
				Tracer.Capture(_Messages);
				try
				{
					LoadedXml result = Load();
					if (result != null)
					{
						_Result = result;
						_Loader.Continue(this, GetInclusions(result));
					}
				}
				catch (Exception)
				{
					// The build runs into the same error and reports it.
				}
				finally
				{
					Tracer.Capture(null);
				}
			}

			private LoadedXml Load()
			{
				string path = _File.FullName;
				using (FileStream stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read))
				{
					bool hasIncludes;
					Version.Hash = FileHashItem.GetHash(stream, "XInclude"u8, out hasIncludes);
					stream.Position = 0;
					FileNameXmlResolver resolver = new FileNameXmlResolver(_Origin.Settings, _File.DirectoryName);
					XmlReader reader = XmlReader.Create(stream, null, resolver.ResolveUri(null, FileNameResolver.GetAddress(path)).ToString());
					LoadedXml result;
					if (hasIncludes)
					{
						lock (XIncludingReaderWrapper.Lock)
						{
							result = new LoadedXml(reader, resolver, path.EndsWith(".xml"));
						}
					}
					else
					{
						result = new LoadedXml(reader, resolver, path.EndsWith(".xml"));
					}
					DocumentProcessor processor = _Loader._Processor;
					bool isUsable = (hasIncludes || resolver.Paths.Count == 0) && result.Validate(processor.SchemaSet, processor.Plugins, _Origin.Settings, _File.DirectoryName);
					return isUsable ? result : null;
				}
			}

			private Inclusions GetInclusions(LoadedXml document)
			{
				List<InclusionItem> items = new List<InclusionItem>();
				foreach (XmlNode node in document.XmlDocument.DocumentElement.ChildNodes)
				{
					if (node.Name != "Includes")
					{
						continue;
					}
					foreach (XmlNode child in node.ChildNodes)
					{
						XmlElement include = child as XmlElement;
						if (include != null)
						{
							string logicalPath = include.GetAttribute("source").Trim().ToLower();
							InclusionType type = Enum.Parse<InclusionType>(include.GetAttribute("type"), true);
							string physicalPath = FileNameResolver.FindInclude(_Origin.Settings, _File.FullName, logicalPath, type).ToLower();
							items.Add(new InclusionItem(logicalPath, physicalPath, type));
						}
					}
				}
				return new Inclusions { Items = items, Configuration = _Origin.Configuration, Settings = _Origin.Settings };
			}

			// Returns null if the document could not be loaded, or if it was not started yet.
			public LoadedXml GetResult()
			{
				if (Interlocked.CompareExchange(ref _State, Cancelled, Waiting) == Waiting)
				{
					return null;
				}
				_Task.Wait();
				LoadedXml result = _Result;
				_Result = null;
				return result;
			}

			public void WriteMessages()
			{
				_Messages.ForEach(message => message());
			}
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

		private const int MaximumCount = 64;

		// How many bytes of XML are loaded ahead. In memory they take many times as much.
		private const long MaximumSize = 0x800000;

		private const long MinimumFreeMemory = 0x30000000;

		private static readonly int _ThreadCount = Math.Min(Environment.ProcessorCount / 2, 8);

		private readonly object _Lock = new object();

		private readonly TaskScheduler _Scheduler;

		private readonly DocumentProcessor _Processor;

		// From the document the build began with to the one it is at
		private readonly List<Inclusions> _Open = new List<Inclusions>();

		private readonly Dictionary<string, Job> _Jobs = new Dictionary<string, Job>();

		private readonly HashSet<string> _Skipped = new HashSet<string>();

		private long _Size;

		// The document that the build opens, which was loaded ahead
		private Job _Finished;

		private LoadedXml _FinishedXml;

		[DllImport("kernel32.dll")]
		private static extern bool GlobalMemoryStatusEx(ref MemoryStatus status);

		public DocumentLoader(DocumentProcessor processor)
		{
			_Processor = processor;
			// The intermediate XML is written without what is added to a document here.
			if (_ThreadCount > 0 && !Settings.Current.OutputIntermediateXml)
			{
				_Scheduler = new ConcurrentExclusiveSchedulerPair(TaskScheduler.Default, _ThreadCount).ConcurrentScheduler;
			}
		}

		public void Open(IList<InclusionItem> items, string configuration)
		{
			lock (_Lock)
			{
				_Open.Add(new Inclusions { Items = items, Configuration = configuration, Settings = Settings.Current });
			}
		}

		// The build begins with the next document that the last one opened includes.
		public void MoveNext()
		{
			lock (_Lock)
			{
				_Open[_Open.Count - 1].Next++;
				LoadAhead();
			}
		}

		public void Close()
		{
			lock (_Lock)
			{
				_Open.RemoveAt(_Open.Count - 1);
			}
		}

		// Waits for a document that is loaded ahead.
		public void FinishLoading(FileHashItem file)
		{
			Job job;
			lock (_Lock)
			{
				if (!_Jobs.Remove(file.Path.ToLower(), out job))
				{
					return;
				}
				_Size -= job.Version.Length;
				job.IsTaken = true;
			}
			LoadedXml xml = job.GetResult();
			if (xml != null && file.IsVersion(job.Version))
			{
				file.TakeHash(job.Version);
				_Finished = job;
				_FinishedXml = xml;
			}
		}

		// Returns the XML of the document that the build has just waited for.
		internal LoadedXml Take(FileHashItem file, bool trackLineNumbers)
		{
			Job job = _Finished;
			LoadedXml xml = _FinishedXml;
			_Finished = null;
			_FinishedXml = null;
			if (xml == null || !job.IsPath(file.Path) || !file.IsVersion(job.Version) || file.Hash != job.Version.Hash || xml.TracksLineNumbers != trackLineNumbers)
			{
				return null;
			}
			job.WriteMessages();
			return xml;
		}

		// Returns when no other thread is loading a document.
		public void Stop()
		{
			List<Job> jobs;
			lock (_Lock)
			{
				jobs = new List<Job>(_Jobs.Values);
				_Jobs.Clear();
				_Open.Clear();
				_Size = 0;
			}
			jobs.ForEach(job => job.GetResult());
		}

		// Called in the thread that has loaded a document.
		private void Continue(Job job, Inclusions inclusions)
		{
			lock (_Lock)
			{
				job.Inclusions = inclusions;
				LoadAhead();
			}
		}

		private void LoadAhead()
		{
			if (_Scheduler == null)
			{
				return;
			}
			for (int i = _Open.Count - 1; i >= 0; i--)
			{
				if (!LoadAhead(_Open[i]))
				{
					return;
				}
			}
		}

		// Returns false if nothing more can be loaded for now.
		private bool LoadAhead(Inclusions inclusions)
		{
			inclusions.Ahead = Math.Max(inclusions.Ahead, inclusions.Next);
			inclusions.Jobs.RemoveAll(job => job.IsTaken);
			// What these include comes before those after them.
			foreach (Job job in inclusions.Jobs)
			{
				if (job.IsVisited || job.Inclusions == null)
				{
					continue;
				}
				job.IsVisited = true;
				bool canLoad = LoadAhead(job.Inclusions);
				job.IsVisited = false;
				if (!canLoad)
				{
					return false;
				}
			}
			for (; inclusions.Ahead < inclusions.Items.Count; inclusions.Ahead++)
			{
				InclusionItem item = inclusions.Items[inclusions.Ahead];
				if (item.Type == InclusionType.Reference || _Skipped.Contains(item.PhysicalPath))
				{
					continue;
				}
				Job job;
				if (!_Jobs.TryGetValue(item.PhysicalPath, out job) && !_Processor.Cache.HasDocument(item.PhysicalPath, inclusions.Configuration, inclusions.Settings.TargetPlatform))
				{
					FileInfo file = new FileInfo(item.PhysicalPath);
					if (!file.Exists || file.Length > MaximumSize)
					{
						_Skipped.Add(item.PhysicalPath);
						continue;
					}
					if (_Jobs.Count >= MaximumCount || _Size + file.Length > MaximumSize || !HasFreeMemory())
					{
						return false;
					}
					job = new Job(this, file, inclusions);
					_Jobs.Add(item.PhysicalPath, job);
					_Size += file.Length;
					job.Start();
				}
				if (job != null)
				{
					inclusions.Jobs.Add(job);
				}
			}
			return true;
		}

		// This is a 32-bit program, so the address space is often what runs out first.
		private static bool HasFreeMemory()
		{
			MemoryStatus status = new MemoryStatus();
			status.Length = Marshal.SizeOf<MemoryStatus>();
			GlobalMemoryStatusEx(ref status);
			return Math.Min(status.AvailableVirtual, status.AvailablePhysical) > MinimumFreeMemory;
		}
	}
}
