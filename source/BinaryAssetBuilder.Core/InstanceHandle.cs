using System;
using System.Diagnostics;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;

namespace BinaryAssetBuilder.Core
{
	public class InstanceHandle : IXmlSerializable, IComparable<InstanceHandle>
	{
		private uint _InstanceId;

		private uint _InstanceHash;

		private string _InstanceName = string.Empty;

		private uint _TypeId;

		private uint _TypeHash;

		private string _TypeName = string.Empty;

		private string _Name;

		private string _FullName;

		private string _FileBase;

		public InstanceHandle()
		{
		}

		public int CompareTo(InstanceHandle other)
		{
			if (InstanceId == other.InstanceId && TypeId == other.TypeId)
			{
				return 0;
			}
			if (TypeId < other.TypeId)
			{
				return -1;
			}
			if (TypeId > other.TypeId)
			{
				return 1;
			}
			if (InstanceId < other.InstanceId)
			{
				return -1;
			}
			if (InstanceId > other.InstanceId)
			{
				return 1;
			}
			return 0;
		}

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("ih");
			writer.WriteAttributeString("d", string.Format("{0};{1};{2};{3};{4};{5}", _TypeId, _TypeHash, _InstanceId, _InstanceHash, XmlHelper.Escape(_TypeName), XmlHelper.Escape(_InstanceName)));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(';');
			_TypeId = Convert.ToUInt32(values[0]);
			_TypeHash = Convert.ToUInt32(values[1]);
			_InstanceId = Convert.ToUInt32(values[2]);
			_InstanceHash = Convert.ToUInt32(values[3]);
			_TypeName = XmlHelper.Unescape(values[4]);
			_InstanceName = XmlHelper.Unescape(values[5]);
			reader.MoveToElement();
			reader.Read();
		}

		public XmlSchema GetSchema()
		{
			return null;
		}

		[Conditional("DEBUG")]
		public void BreakOn(InstanceHandle handle)
		{
			if (this == handle)
			{
				Debugger.Break();
			}
		}

		public static uint GetTypeId(string typeName)
		{
			return HashProvider.GetCaseSensitiveSymbolHash(typeName);
		}

		public static uint GetInstanceId(string instanceName)
		{
			return HashProvider.GetCaseInsensitiveSymbolHash(instanceName);
		}

		public uint InstanceId
		{
			get
			{
				return _InstanceId;
			}
		}

		public uint InstanceHash
		{
			get
			{
				return _InstanceHash;
			}
			set
			{
				_InstanceHash = value;
				_Name = null;
				_FullName = null;
				_FileBase = null;
			}
		}

		public string InstanceName
		{
			get
			{
				return _InstanceName;
			}
		}

		public uint TypeId
		{
			get
			{
				return _TypeId;
			}
		}

		public uint TypeHash
		{
			get
			{
				return _TypeHash;
			}
			set
			{
				_TypeHash = value;
				_Name = null;
				_FullName = null;
				_FileBase = null;
			}
		}

		public string TypeName
		{
			get
			{
				return _TypeName;
			}
			set
			{
				_TypeName = value;
				_TypeId = GetTypeId(_TypeName);
			}
		}

		public InstanceHandle(InstanceHandle src)
		{
			_InstanceId = src._InstanceId;
			_TypeId = src._TypeId;
			_InstanceHash = src._InstanceHash;
			_TypeHash = src._TypeHash;
			_InstanceName = src._InstanceName;
			_TypeName = src._TypeName;
		}

		public InstanceHandle(string typeName, string instanceName)
		{
			_InstanceId = GetInstanceId(instanceName);
			_TypeId = GetTypeId(typeName);
			_InstanceName = instanceName;
			_TypeName = typeName;
		}

		public InstanceHandle(string instanceName)
		{
			string[] parts = instanceName.Split(':');
			if (parts.Length > 2)
			{
				throw new ArgumentException("Invalid instance name.");
			}
			_InstanceName = parts[parts.Length - 1];
			_InstanceId = GetInstanceId(_InstanceName);
			if (parts.Length == 2)
			{
				_TypeName = parts[0];
				_TypeId = GetTypeId(_TypeName);
			}
		}

		public InstanceHandle(uint typeId, string instanceName)
			: this(instanceName)
		{
			_TypeId = typeId;
		}

		public InstanceHandle(uint typeId, uint instanceId)
		{
			_TypeId = typeId;
			_InstanceId = instanceId;
		}

		public string Name
		{
			get
			{
				if (string.IsNullOrEmpty(_Name))
				{
					_Name = string.Format("{0}:{1}", _TypeName, _InstanceName);
				}
				return _Name;
			}
		}

		public string FullName
		{
			get
			{
				if (string.IsNullOrEmpty(_FullName))
				{
					_FullName = string.Format("{0}:{1} [{2:x8}:{3:x8}]", _TypeName, _InstanceName, _TypeId, _InstanceId);
				}
				return _FullName;
			}
		}

		public string FileBase
		{
			get
			{
				if (string.IsNullOrEmpty(_FileBase))
				{
					_FileBase = string.Format("{0:x8}.{1:x8}.{2:x8}.{3:x8}", _TypeId, _TypeHash, _InstanceId, _InstanceHash);
				}
				return _FileBase;
			}
		}

		public override string ToString()
		{
			return FullName;
		}

		public override int GetHashCode()
		{
			return (int)(InstanceId ^ TypeId);
		}

		public override bool Equals(object obj)
		{
			if (obj == null)
			{
				return false;
			}
			InstanceHandle other = (InstanceHandle)obj;
			return _InstanceId == other._InstanceId && _TypeId == other._TypeId;
		}

		public static bool operator ==(InstanceHandle a, InstanceHandle b)
		{
			if ((object)a == null || (object)b == null)
			{
				return (object)a == null && (object)b == null;
			}
			return a._InstanceId == b._InstanceId && a._TypeId == b._TypeId;
		}

		public static bool operator !=(InstanceHandle a, InstanceHandle b)
		{
			if ((object)a == null || (object)b == null)
			{
				return (object)a != null || (object)b != null;
			}
			return a._InstanceId != b._InstanceId || a._TypeId != b._TypeId;
		}
	}
}
