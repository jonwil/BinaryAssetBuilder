using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Xml;
using System.Xml.Schema;
using EALA.Hash;

namespace BinaryAssetBuilder.Core
{
	public static class HashProvider
	{
		private static Tracer _Tracer;

		private static readonly string StringHashesFileDefault;

		public static string StringHashesFile;

		private static IDictionary<string, string> _SchemaNameToBinName;

		private static IDictionary<string, StringHashBin> _StringHashBins;

		private static readonly string InstanceIdTableName;

		private static readonly string TypeIdTableName;

		public static readonly string StringTableAssetName;

		public static readonly string StringBinEnumAttribute;

		// For the games that have a single table. The order in which the strings were recorded is the order in the file.
		private static Dictionary<uint, string> _StringHashes;

		private static string _outputDirectory;

		// Whether the strings of the builds before this one are all known. Documents in the session cache are not read again for theirs.
		public static bool HasPreviousStrings { get; private set; }

		private static uint HashProviderVersion
		{
			get
			{
				return GetTextHash(StringTableAssetName) ^ Game.Current.StringHashTableVersion;
			}
		}

		public static string GetOutputDirectory()
		{
			return _outputDirectory;
		}

		static HashProvider()
		{
			_Tracer = Tracer.GetTracer("HashProvider", "Centralized facility to produce hashes from strings");
			StringHashesFileDefault = "StringHashes.xml";
			StringHashesFile = StringHashesFileDefault;
			InstanceIdTableName = "INSTANCEID";
			TypeIdTableName = "TYPEID";
			StringTableAssetName = "StringHashTable";
			StringBinEnumAttribute = "StringHashBin";
		}

		public static void RecordHash(XmlSchemaType type, string str)
		{
			string binName = null;
			if (_SchemaNameToBinName.TryGetValue(type.Name, out binName))
			{
				RecordHash(binName, str);
				return;
			}
			throw new BinaryAssetBuilderException(ErrorCode.InternalError, "StringHashBin does not exist for Schema type {0} but hashing was requested", type.Name);
		}

		public static void RecordHash(InstanceHandle handle)
		{
			if (_StringHashes != null)
			{
				RecordStringHash(handle.InstanceName, handle.InstanceId);
				RecordStringHash(handle.TypeName, handle.TypeId);
				return;
			}
			_StringHashBins[InstanceIdTableName].RecordStringHash(handle.InstanceId, handle.InstanceName);
			_StringHashBins[TypeIdTableName].RecordStringHash(handle.TypeId, handle.TypeName);
		}

		public static void RecordHash(string binName, string str)
		{
			StringHashBin bin = _StringHashBins[binName];
			uint hash = GetTextHash(bin.IsCaseSensitive() || !Game.Current.HasCaseInsensitiveStringHashes ? str : str.ToLower());
			if (_StringHashes != null)
			{
				RecordStringHash(str, hash);
				return;
			}
			bin.RecordStringHash(hash, str);
		}

		public static string GetBinName(XmlSchemaType type)
		{
			return _SchemaNameToBinName[type.Name];
		}

		private static void RecordStringHash(string text, uint hashCode)
		{
			string existing = null;
			if (_StringHashes.TryGetValue(hashCode, out existing))
			{
				if (!string.Equals(text, existing, StringComparison.InvariantCultureIgnoreCase))
				{
					throw new BinaryAssetBuilderException(ErrorCode.HashCollision, "Hash collision detected: '{0}' and '{1}' share the same hash value 0x{2:x}", text, existing, hashCode);
				}
			}
			else
			{
				_StringHashes.Add(hashCode, text);
			}
		}

		public static void InitializeStringHashes(string outputDir)
		{
			_outputDirectory = outputDir;
			_SchemaNameToBinName = new Dictionary<string, string>();
			_StringHashBins = new Dictionary<string, StringHashBin>();
			StringHashesFile = StringHashesFileDefault;
			_StringHashBins.Add(InstanceIdTableName, new StringHashBin(InstanceIdTableName, false));
			_StringHashBins.Add(TypeIdTableName, new StringHashBin(TypeIdTableName, true));
			foreach (StringHashBinDescriptor descriptor in Settings.Current.StringHashBinDescriptors ?? new StringHashBinDescriptor[0])
			{
				_SchemaNameToBinName.Add(descriptor.SchemaTypeName, descriptor.BinName);
				_StringHashBins.Add(descriptor.BinName, new StringHashBin(descriptor.BinName, descriptor.CaseSensitivity));
			}
			if (Game.Current.HasSingleStringHashTable)
			{
				// Each document in the session cache holds its own strings, so the previous file is not needed.
				_StringHashes = new Dictionary<uint, string>();
				HasPreviousStrings = true;
				return;
			}
			HasPreviousStrings = LoadPreviousStringHashes();
		}

		private static bool LoadPreviousStringHashes()
		{
			string path = Path.Combine(_outputDirectory, StringHashesFile);
			if (!File.Exists(path))
			{
				path = Path.Combine(_outputDirectory, StringHashesFileDefault);
				if (!File.Exists(path))
				{
					return false;
				}
			}
			return LoadPreviousStringHashes(path);
		}

		private static bool LoadPreviousStringHashes(string path)
		{
			_Tracer.TraceInfo("Loading previous string hash file from {0}", path);
			XmlDocument document = new XmlDocument();
			bool isComplete = true;
			try
			{
				document.Load(FileNameResolver.GetAddress(path));
				foreach (XmlNode childNode in document.DocumentElement.ChildNodes)
				{
					if (childNode.NodeType != XmlNodeType.Element || !childNode.Name.Equals(StringTableAssetName))
					{
						continue;
					}
					XmlElement table = (XmlElement)childNode;
					string binName = table.Attributes[StringBinEnumAttribute].Value;
					StringHashBin bin = null;
					if (_StringHashBins.TryGetValue(binName, out bin))
					{
						if (Convert.ToUInt32(table.Attributes["Version"].Value) == HashProviderVersion)
						{
							bin.ReadStringHashTable(table);
							continue;
						}
						_Tracer.TraceInfo("String hash file '{0}' is out of date.", path);
						isComplete = false;
					}
				}
			}
			catch (Exception ex)
			{
				_Tracer.TraceWarning("String hash file '{0}' could not be read: {1} \nBuilding everything again.", path, ex.Message);
				isComplete = false;
			}
			return isComplete;
		}

		public static void FinalizeStringHashes()
		{
			if (!Directory.Exists(_outputDirectory))
			{
				Directory.CreateDirectory(_outputDirectory);
			}
			string outputFileName = Path.Combine(_outputDirectory, StringHashesFileDefault);
			XmlWriterSettings writerSettings = new XmlWriterSettings();
			writerSettings.CloseOutput = true;
			writerSettings.Indent = true;
			string temporaryFile = outputFileName + ".tmp";
			XmlWriter writer = XmlWriter.Create(temporaryFile, writerSettings);
			writer.WriteStartElement("AssetDeclaration", "uri:ea.com:eala:asset");
			if (Settings.Current.OutputAssetReport && Game.Current.HasAssetReportType)
			{
				AssetReport.WriteAssetReportInclude(writer);
			}
			if (_StringHashes != null)
			{
				writer.WriteStartElement(StringTableAssetName);
				writer.WriteAttributeString("id", "TheStringTable");
				StringHashBin.WriteStrings(writer, _StringHashes);
				writer.WriteEndElement();
			}
			else
			{
				foreach (KeyValuePair<string, StringHashBin> bin in _StringHashBins)
				{
					writer.WriteStartElement(StringTableAssetName);
					writer.WriteAttributeString("Version", HashProviderVersion.ToString());
					bin.Value.WriteStringHashTable(writer);
					writer.WriteEndElement();
				}
			}
			writer.WriteEndElement();
			writer.Flush();
			writer.Close();
			File.Delete(outputFileName);
			File.Move(temporaryFile, outputFileName);
		}

		public static uint GetTypeHash(Type type)
		{
			return GetTypeHash((uint)type.FullName.Length, type);
		}

		public static uint GetTypeHash(uint combine, Type type)
		{
			return FastHash.GetHashCode(FastHash.GetHashCode(combine, type.FullName), type.Module.ModuleVersionId.ToByteArray());
		}

		public static uint GetCaseInsensitiveSymbolHash(string symbol)
		{
			return FastHash.GetHashCode(symbol.ToLower());
		}

		public static uint GetCaseSensitiveSymbolHash(string symbol)
		{
			return FastHash.GetHashCode(symbol);
		}

		public static uint GetTextHash(string text)
		{
			return FastHash.GetHashCode(text);
		}

		public static uint GetTextHash(uint hash, string text)
		{
			return FastHash.GetHashCode(hash, text);
		}

		public static uint GetDataHash(byte[] data)
		{
			return FastHash.GetHashCode(data);
		}

		public static uint GetDataHash(uint hash, byte[] data)
		{
			return FastHash.GetHashCode(hash, data);
		}

		public static uint GetXmlHash(uint hash, XmlNode node)
		{
			if (!Game.Current.HashesXmlInPieces)
			{
				return GetTextHash(hash, node.OuterXml);
			}
			HashingWriter hasher = new HashingWriter(hash);
			// The declaration is part of the hash, and EA's computers wrote this one.
			hasher.Write("<?xml version=\"1.0\" encoding=\"Windows-1252\"?>");
			XmlWriterSettings writerSettings = new XmlWriterSettings();
			writerSettings.OmitXmlDeclaration = true;
			XmlWriter writer = XmlWriter.Create(hasher, writerSettings);
			node.WriteTo(writer);
			writer.Flush();
			hasher.Flush();
			return hasher.GetFinalHash();
		}

		// What the hash of an instance begins with
		public static uint GetProcessingHash(ExtendedTypeInformation typeInfo)
		{
			return GetTextHash(typeInfo.ProcessingHash, Game.Current.DocumentProcessorVersion.ToString());
		}

		public static uint GetXmlHash(XmlNode node)
		{
			return Game.Current.HashesXmlInPieces ? GetXmlHash(0, node) : GetTextHash(node.OuterXml);
		}
	}

	internal class StringHashBin
	{
		private IDictionary<uint, string> _stringTable;

		private string _name;

		private bool _caseSensitive;

		private static readonly string StringTableEntryName = "StringAndHash";

		public StringHashBin(string name, bool caseSensitive)
		{
			_name = name;
			_stringTable = new SortedDictionary<uint, string>();
			_caseSensitive = caseSensitive;
		}

		public void RecordStringHash(uint hashCode, string text)
		{
			string existing = null;
			if (_stringTable.TryGetValue(hashCode, out existing))
			{
				if (!string.Equals(text, existing, StringComparison.InvariantCultureIgnoreCase))
				{
					throw new BinaryAssetBuilderException(ErrorCode.HashCollision, "Hash collision detected: '{0}' and '{1}' share the same hash value 0x{2:x}.  If you believe this collision to be an error, please delete the string hash files from {3} and rebuild", text, existing, hashCode, Settings.Current.SessionCacheDirectory);
				}
			}
			else
			{
				_stringTable.Add(hashCode, text);
			}
		}

		public void WriteStringHashTable(XmlWriter writer)
		{
			writer.WriteAttributeString("id", "StringHashBin_" + _name);
			writer.WriteAttributeString(HashProvider.StringBinEnumAttribute, _name);
			WriteStrings(writer, _stringTable);
		}

		public static void WriteStrings(XmlWriter writer, IDictionary<uint, string> strings)
		{
			foreach (KeyValuePair<uint, string> pair in strings)
			{
				writer.WriteStartElement(StringTableEntryName);
				writer.WriteAttributeString("Hash", pair.Key.ToString());
				writer.WriteAttributeString("Text", pair.Value);
				writer.WriteEndElement();
			}
		}

		public void ReadStringHashTable(XmlElement table)
		{
			foreach (XmlNode childNode in table.ChildNodes)
			{
				if (childNode.NodeType == XmlNodeType.Element && childNode.Name.Equals(StringTableEntryName))
				{
					XmlElement entry = (XmlElement)childNode;
					uint hashCode = Convert.ToUInt32(entry.Attributes["Hash"].Value);
					string entryText = entry.Attributes["Text"].Value;
					RecordStringHash(hashCode, entryText);
				}
			}
		}

		public bool IsCaseSensitive()
		{
			return _caseSensitive;
		}
	}

	// Hashes text in pieces of 512 characters.
	internal class HashingWriter : TextWriter
	{
		private const int HashingSize = 512;

		private uint m_runningHash;

		private readonly char[] m_pending = new char[HashingSize];

		private int m_count;

		public HashingWriter(uint runningHash)
		{
			m_runningHash = runningHash;
		}

		public override void Write(char c)
		{
			Write(new ReadOnlySpan<char>(in c));
		}

		public override void Write(char[] buffer, int index, int count)
		{
			Write(new ReadOnlySpan<char>(buffer, index, count));
		}

		public override void Write(string text)
		{
			Write(text.AsSpan());
		}

		public override void Write(ReadOnlySpan<char> text)
		{
			while (text.Length > 0)
			{
				int count = Math.Min(text.Length, HashingSize - m_count);
				text.Slice(0, count).CopyTo(m_pending.AsSpan(m_count));
				text = text.Slice(count);
				m_count += count;
				if (m_count == HashingSize)
				{
					m_runningHash = FastHash.GetHashCode(m_runningHash, m_pending, m_count);
					m_count = 0;
				}
			}
		}

		public uint GetFinalHash()
		{
			return m_count > 0 ? FastHash.GetHashCode(m_runningHash, m_pending, m_count) : m_runningHash;
		}

		public override Encoding Encoding
		{
			get
			{
				return Encoding.Unicode;
			}
		}
	}
}
