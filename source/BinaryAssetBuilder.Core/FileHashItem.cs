using System;
using System.IO;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;
using EALA.Hash;

namespace BinaryAssetBuilder.Core
{
	internal enum FileState
	{
		AllInvalid,
		ExistsValid,
		DateValid,
		HashValid
	}

	// What a file was like when it was read
	internal class FileVersion
	{
		public readonly DateTime Date;

		public readonly long Length;

		public uint Hash;

		public FileVersion(FileInfo file)
		{
			Date = file.LastWriteTime;
			Length = file.Length;
		}
	}

	public class FileHashItem : IXmlSerializable
	{
		public delegate void KeepAliveDelegate();

		public static KeepAliveDelegate _KeepAliveDelegate;

		private string _Path;

		private string _BuildConfiguration;

		private TargetPlatform _TargetPlatform;

		private FileState _State;

		private uint _Hash;

		private DateTime _LastDate = DateTime.MinValue;

		public DateTime _CurrentDate = DateTime.MaxValue;

		private DateTime _ExistingDate;

		// The lengths of the file when it was hashed and now, or -1 if there is none. A tool can keep the date of a file it changes.
		private long _LastLength = -1;

		private long _ExistingLength = -1;

		private bool _Exists;

		public XmlSchema GetSchema()
		{
			return null;
		}

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("hi");
			writer.WriteAttributeString("d", string.Format("{0};{1};{2};{3};{4};{5}", XmlHelper.Escape(_Path), _Hash, _LastDate.ToBinary(), XmlHelper.Escape(_BuildConfiguration), (int)_TargetPlatform, _LastLength));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(';');
			_Path = XmlHelper.Unescape(values[0]);
			_Hash = Convert.ToUInt32(values[1]);
			_LastDate = DateTime.FromBinary(Convert.ToInt64(values[2]));
			_BuildConfiguration = XmlHelper.Unescape(values[3]);
			_TargetPlatform = (TargetPlatform)int.Parse(values[4]);
			_LastLength = long.Parse(values[5]);
			_CurrentDate = DateTime.MaxValue;
			reader.Read();
		}

		public FileHashItem()
		{
		}

		public FileHashItem(string path, string configuration, TargetPlatform platform)
		{
			_Path = path;
			_BuildConfiguration = configuration;
			_TargetPlatform = platform;
		}

		public string Path
		{
			get
			{
				return _Path;
			}
		}

		public string BuildConfiguration
		{
			get
			{
				return _BuildConfiguration;
			}
		}

		public TargetPlatform TargetPlatform
		{
			get
			{
				return _TargetPlatform;
			}
		}

		public void Reset()
		{
			_State = FileState.AllInvalid;
			_CurrentDate = DateTime.MaxValue;
		}

		public uint Hash
		{
			get
			{
				if (_State < FileState.HashValid)
				{
					if (IsDirty)
					{
						if (Exists)
						{
							UpdateHash();
						}
						else
						{
							_Hash = 0;
						}
					}
					_State = _State | FileState.HashValid;
				}
				return _Hash;
			}
		}

		public bool IsDirty
		{
			get
			{
				if (_State < FileState.DateValid)
				{
					if (Exists)
					{
						_CurrentDate = _ExistingDate;
					}
					_State = FileState.DateValid;
				}
				return _LastDate != _CurrentDate || _LastLength != _ExistingLength;
			}
		}

		public bool Exists
		{
			get
			{
				if (_State < FileState.ExistsValid)
				{
					FileInfo file = new FileInfo(_Path);
					_Exists = file.Exists;
					_ExistingDate = file.LastWriteTime;
					_ExistingLength = file.Exists ? file.Length : -1;
					_State = FileState.ExistsValid;
				}
				return _Exists;
			}
		}

		// Whether the file is there and was the same when the build first looked at it
		internal bool IsVersion(FileVersion version)
		{
			return Exists && _ExistingDate == version.Date && _ExistingLength == version.Length;
		}

		// Uses the hash that another thread has made of the file.
		internal void TakeHash(FileVersion version)
		{
			if (_State < FileState.HashValid && IsVersion(version) && IsDirty)
			{
				SetHash(version.Hash);
				_State = _State | FileState.HashValid;
			}
		}

		public static uint GetHash(Stream stream)
		{
			bool isFound;
			return GetHash(stream, ReadOnlySpan<byte>.Empty, out isFound);
		}

		// Also looks for a text, which is not found where it is partly in one piece and partly in the next. The hash depends on
		// the size of the pieces.
		public static uint GetHash(Stream stream, ReadOnlySpan<byte> text, out bool isFound)
		{
			isFound = false;
			using (Chunk chunk = new Chunk())
			{
				uint hash = (uint)stream.Length;
				while ((chunk.BytesRead = stream.ReadAtLeast(chunk.Data, chunk.Data.Length, false)) > 0)
				{
					hash = FastHash.GetHashCode(hash, chunk.Data, chunk.BytesRead);
					isFound = isFound || chunk.Data.AsSpan(0, chunk.BytesRead).IndexOf(text) >= 0;
				}
				return hash;
			}
		}

		private void UpdateHash()
		{
			using (FileStream stream = new FileStream(_Path, FileMode.Open, FileAccess.Read, FileShare.Read, 0, FileOptions.SequentialScan))
			{
				SetHash(GetHash(stream));
			}
		}

		private void SetHash(uint hash)
		{
			_Hash = hash;
			_LastDate = _CurrentDate;
			_LastLength = _ExistingLength;
		}
	}

	public class FileItem : IXmlSerializable
	{
		private FileHashItem _hashItem;

		private AssetDeclarationDocument _document;

		public FileHashItem HashItem
		{
			get
			{
				return _hashItem;
			}
			set
			{
				_hashItem = value;
			}
		}

		public AssetDeclarationDocument Document
		{
			get
			{
				return _document;
			}
			set
			{
				_document = value;
			}
		}

		public XmlSchema GetSchema()
		{
			return null;
		}

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("fi");
			HashItem.WriteXml(writer);
			if (Document != null)
			{
				Document.WriteXml(writer);
			}
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.Read();
			HashItem = new FileHashItem();
			HashItem.ReadXml(reader);
			if (reader.Name == "ad")
			{
				Document = new AssetDeclarationDocument();
				Document.ReadXml(reader);
			}
			reader.Read();
		}
	}

	public class PathMapItem
	{
		public string SourceUri;

		public string TargetPath;

		public PathMapItem(string sourceUri, string targetPath)
		{
			SourceUri = sourceUri;
			TargetPath = targetPath;
		}
	}
}
