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

	[Serializable]
	public class FileHashItem : IXmlSerializable
	{
		public delegate void KeepAliveDelegate();

		public static KeepAliveDelegate _KeepAliveDelegate;

		private string _Path;

		private string _BuildConfiguration;

		private TargetPlatform _TargetPlatform;

		[NonSerialized]
		private FileState _State;

		private uint _Hash;

		private DateTime _LastDate = DateTime.MinValue;

		[NonSerialized]
		public DateTime _CurrentDate = DateTime.MaxValue;

		[NonSerialized]
		private bool _Exists;

		public XmlSchema GetSchema()
		{
			return null;
		}

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("hi");
			writer.WriteAttributeString("d", string.Format("{0};{1};{2};{3};{4}", _Path, _Hash, _LastDate.ToBinary(), _BuildConfiguration, (int)_TargetPlatform));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(';');
			_Path = values[0];
			_Hash = Convert.ToUInt32(values[1]);
			_LastDate = DateTime.FromBinary(Convert.ToInt64(values[2]));
			if (values.Length > 3)
			{
				if (values.Length > 4)
				{
					_TargetPlatform = (TargetPlatform)int.Parse(values[4]);
				}
				else
				{
					_TargetPlatform = TargetPlatform.Win32;
				}
				_BuildConfiguration = values[3];
			}
			else
			{
				_BuildConfiguration = "";
				_TargetPlatform = TargetPlatform.Win32;
			}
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
						_CurrentDate = File.GetLastWriteTime(_Path);
					}
					_State = FileState.DateValid;
				}
				return _LastDate != _CurrentDate;
			}
		}

		public bool Exists
		{
			get
			{
				if (_State < FileState.ExistsValid)
				{
					_Exists = File.Exists(_Path);
					_State = FileState.ExistsValid;
				}
				return _Exists;
			}
		}

		private void UpdateHash()
		{
			AsynchronousFileReader reader = new AsynchronousFileReader(_Path);
			uint hash = reader.FileSize;
			while (reader.BeginRead())
			{
				hash = FastHash.GetHashCode(hash, reader.CurrentChunk.Data, reader.CurrentChunk.BytesRead);
				reader.EndRead();
			}
			_Hash = hash;
			_LastDate = _CurrentDate;
		}
	}

	[Serializable]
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
