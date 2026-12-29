using System;
using System.Collections.Generic;
using System.IO;
using System.Xml;
using EALA.Hash;

namespace BinaryAssetBuilder.Core
{
	public static class HashProvider
	{
		private static Tracer _Tracer;

		public static string StringHashesFile;

		private static Dictionary<uint, string> _StringHashes;

		static HashProvider()
		{
			_Tracer = Tracer.GetTracer("HashProvider", "Centralized facility to produce hashes from strings");
			StringHashesFile = "StringHashes.xml";
			_StringHashes = null;
		}

		public static uint GetTypeHash(Type type)
		{
			return GetTypeHash((uint)type.FullName.Length, type);
		}

		public static uint GetTypeHash(uint combine, Type type)
		{
			return FastHash.GetHashCode(FastHash.GetHashCode(combine, type.FullName), type.Module.ModuleVersionId.ToByteArray());
		}

		public static void InitializeStringHashes()
		{
			_StringHashes = new Dictionary<uint, string>();
		}

		public static void FinalizeStringHashes(string dataRoot)
		{
			if (dataRoot != null)
			{
				if (!Directory.Exists(dataRoot))
				{
					Directory.CreateDirectory(dataRoot);
				}
				string outputFileName = Path.Combine(dataRoot, StringHashesFile);
				XmlWriterSettings settings = new XmlWriterSettings();
				settings.CloseOutput = true;
				settings.Indent = true;
				string temporaryFile = outputFileName + ".tmp";
				XmlWriter writer = XmlWriter.Create(temporaryFile, settings);
				writer.WriteStartElement("AssetDeclaration", "uri:ea.com:eala:asset");
				writer.WriteStartElement("StringHashTable");
				writer.WriteAttributeString("id", "TheStringTable");
				foreach (KeyValuePair<uint, string> pair in _StringHashes)
				{
					writer.WriteStartElement("StringAndHash");
					writer.WriteAttributeString("Hash", pair.Key.ToString());
					writer.WriteAttributeString("Text", pair.Value);
					writer.WriteEndElement();
				}
				writer.WriteEndElement();
				writer.WriteEndElement();
				writer.Flush();
				writer.Close();
				File.Delete(outputFileName);
				File.Move(temporaryFile, outputFileName);
			}
		}

		public static void RecordStringHash(string text, uint hashCode)
		{
			if (_StringHashes != null)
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
		}

		public static void RecordHash(InstanceHandle handle)
		{
			RecordStringHash(handle.InstanceName, handle.InstanceId);
			RecordStringHash(handle.TypeName, handle.TypeId);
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
	}
}
