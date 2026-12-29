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

		private static readonly uint HashProviderVersion;

		private static string _outputDirectory;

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
			HashProviderVersion = GetTextHash(StringTableAssetName) ^ 2;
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
			_StringHashBins[InstanceIdTableName].RecordStringHash(handle.InstanceId, handle.InstanceName);
			_StringHashBins[TypeIdTableName].RecordStringHash(handle.TypeId, handle.TypeName);
		}

		public static void RecordHash(string binName, string str)
		{
			StringHashBin bin = _StringHashBins[binName];
			bin.RecordStringHash(GetTextHash(bin.IsCaseSensitive() ? str : str.ToLower()), str);
		}

		public static void InitializeStringHashes(string outputDir)
		{
			_outputDirectory = outputDir;
			_SchemaNameToBinName = new Dictionary<string, string>();
			_StringHashBins = new Dictionary<string, StringHashBin>();
			StringHashesFile = StringHashesFileDefault;
			_StringHashBins.Add(InstanceIdTableName, new StringHashBin(InstanceIdTableName, false));
			_StringHashBins.Add(TypeIdTableName, new StringHashBin(TypeIdTableName, true));
			foreach (StringHashBinDescriptor descriptor in Settings.Current.StringHashBinDescriptors)
			{
				_SchemaNameToBinName.Add(descriptor.SchemaTypeName, descriptor.BinName);
				_StringHashBins.Add(descriptor.BinName, new StringHashBin(descriptor.BinName, descriptor.CaseSensitivity));
			}
			LoadPreviousStringHashes();
		}

		private static void LoadPreviousStringHashes()
		{
			string path = Path.Combine(_outputDirectory, StringHashesFile);
			if (!File.Exists(path))
			{
				path = Path.Combine(_outputDirectory, StringHashesFileDefault);
				if (!File.Exists(path))
				{
					return;
				}
			}
			LoadPreviousStringHashes(path);
		}

		private static void LoadPreviousStringHashes(string path)
		{
			_Tracer.TraceInfo("Loading previous string hash file from {0}", path);
			XmlDocument document = new XmlDocument();
			try
			{
				document.Load(path);
			}
			catch (XmlException e)
			{
				throw new BinaryAssetBuilderException(e, ErrorCode.XmlFormattingError, "String hash file '{0}' is damaged. Please delete it and the session cache file in {1} and rebuild", path, Settings.Current.SessionCacheDirectory);
			}
			try
			{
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
						_Tracer.TraceInfo("Old string hash file is out of date.  If you encounter missing strings in the game (such as missing id's), please delete the session cache file in {0} and rebuild", Settings.Current.SessionCacheDirectory);
					}
				}
			}
			catch (Exception ex)
			{
				_Tracer.TraceWarning("Did not successfully initialize previous string hashes, exception message: {0}", ex.ToString());
			}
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
			if (Settings.Current.OutputAssetReport)
			{
				AssetReport.WriteAssetReportInclude(writer);
			}
			foreach (KeyValuePair<string, StringHashBin> bin in _StringHashBins)
			{
				writer.WriteStartElement(StringTableAssetName);
				writer.WriteAttributeString("Version", HashProviderVersion.ToString());
				bin.Value.WriteStringHashTable(writer);
				writer.WriteEndElement();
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

		public static uint GetXmlHash(uint hash, ref XmlNode node)
		{
			HashingWriter hasher = new HashingWriter(hash);
			XmlWriter writer = XmlWriter.Create(hasher);
			node.WriteTo(writer);
			writer.Flush();
			hasher.Flush();
			return hasher.GetFinalHash();
		}

		public static uint GetXmlHash(ref XmlNode node)
		{
			return GetXmlHash(0, ref node);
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
			foreach (KeyValuePair<uint, string> pair in _stringTable)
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

	internal class HashingWriter : TextWriter
	{
		private uint m_runningHash;

		private string m_leftoverChars = "";

		private static readonly int HashingSize = 512;

		public HashingWriter(uint runningHash)
		{
			m_runningHash = runningHash;
		}

		public override void Write(char c)
		{
			Write(new string(c, 1));
		}

		public override void Write(char[] buffer, int index, int count)
		{
			Write(new string(buffer, index, count));
		}

		public override void Write(string str)
		{
			string pending = str;
			if (m_leftoverChars.Length > 0)
			{
				pending = m_leftoverChars + str;
			}
			if (pending.Length < HashingSize)
			{
				m_leftoverChars = pending;
				return;
			}
			for (int i = 0; i + HashingSize <= pending.Length; i += HashingSize)
			{
				string chunk = pending.Substring(i, HashingSize);
				m_runningHash = HashProvider.GetTextHash(m_runningHash, chunk);
			}
			int leftover = pending.Length % HashingSize;
			if (leftover == 0)
			{
				m_leftoverChars = "";
			}
			else
			{
				m_leftoverChars = pending.Substring(pending.Length - leftover, leftover);
			}
		}

		public uint GetFinalHash()
		{
			if (m_leftoverChars.Length > 0)
			{
				return HashProvider.GetTextHash(m_runningHash, m_leftoverChars);
			}
			return m_runningHash;
		}

		public override Encoding Encoding
		{
			get
			{
				return Encoding.Default;
			}
		}
	}
}
