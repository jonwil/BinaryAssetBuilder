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
		private const uint BufferSize = 1048576;

		private static byte[] _Buffer = new byte[BufferSize];

		private string _Path;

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
			writer.WriteAttributeString("d", string.Format("{0};{1};{2}", _Path, _Hash, _LastDate.ToBinary()));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(';');
			_Path = values[0];
			_Hash = Convert.ToUInt32(values[1]);
			_LastDate = DateTime.FromBinary(Convert.ToInt64(values[2]));
			_CurrentDate = DateTime.MaxValue;
			reader.Read();
		}

		public FileHashItem()
		{
		}

		public FileHashItem(string path)
		{
			_Path = path;
		}

		public string Path
		{
			get
			{
				return _Path;
			}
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
			using (FileStream stream = File.Open(_Path, FileMode.Open, FileAccess.Read, FileShare.Read))
			{
				long remaining = stream.Length;
				uint hash = (uint)stream.Length;
				lock (_Buffer)
				{
					while (remaining != 0)
					{
						int count = (int)((remaining > BufferSize) ? BufferSize : remaining);
						stream.Read(_Buffer, 0, count);
						hash = FastHash.GetHashCode(hash, _Buffer, count);
						remaining -= count;
					}
				}
				_Hash = hash;
			}
			_LastDate = _CurrentDate;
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
