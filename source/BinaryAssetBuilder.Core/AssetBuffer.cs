using System;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;

namespace BinaryAssetBuilder.Core
{
	public class AssetBuffer
	{
		private byte[] _InstanceData;

		private byte[] _RelocationData;

		private byte[] _ImportsData;

		private AssetCompletion _Completion;

		public byte[] InstanceData
		{
			set
			{
				_InstanceData = value;
			}
			get
			{
				return _InstanceData;
			}
		}

		public byte[] RelocationData
		{
			set
			{
				_RelocationData = value;
			}
			get
			{
				return _RelocationData;
			}
		}

		public byte[] ImportsData
		{
			set
			{
				_ImportsData = value;
			}
			get
			{
				return _ImportsData;
			}
		}

		// Set while the data is still missing, because the slow part is yet to be done.
		public AssetCompletion Completion
		{
			set
			{
				_Completion = value;
			}
			get
			{
				return _Completion;
			}
		}
	}

	public enum DocumentState
	{
		None,
		Shallow,
		Loaded,
		Validated,
		Complete
	}

	public enum FindLocation
	{
		None,
		Self,
		All,
		Tentative,
		External
	}

	public class OutputAsset : IXmlSerializable
	{
		public InstanceHandle Handle;

		public int InstanceFileSize;

		public int RelocationFileSize;

		public int ImportsFileSize;

		public OutputAsset()
		{
		}

		public OutputAsset(BinaryAsset asset)
		{
			Handle = new InstanceHandle(asset.Instance.Handle);
			InstanceFileSize = asset.InstanceFileSize;
			RelocationFileSize = asset.RelocationFileSize;
			ImportsFileSize = asset.ImportsFileSize;
		}

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("oa");
			writer.WriteAttributeString("d", string.Format("{0};{1};{2}", InstanceFileSize, RelocationFileSize, ImportsFileSize));
			Handle.WriteXml(writer);
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(';');
			InstanceFileSize = Convert.ToInt32(values[0]);
			RelocationFileSize = Convert.ToInt32(values[1]);
			ImportsFileSize = Convert.ToInt32(values[2]);
			reader.MoveToElement();
			reader.Read();
			Handle = new InstanceHandle();
			Handle.ReadXml(reader);
			reader.Read();
		}

		public XmlSchema GetSchema()
		{
			return null;
		}
	}
}
