using System;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;

namespace BinaryAssetBuilder.Core
{
	public enum InclusionType
	{
		Reference,
		Instance,
		All
	}

	public class InclusionItem : IXmlSerializable
	{
		private string _LogicalPath;

		private string _PhysicalPath;

		private InclusionType _Type;

		private AssetDeclarationDocument _Document;

		public InclusionItem()
		{
		}

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("ii");
			writer.WriteAttributeString("d", string.Format("{0};{1};{2}", XmlHelper.Escape(_LogicalPath), XmlHelper.Escape(_PhysicalPath), (int)_Type));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(';');
			_LogicalPath = XmlHelper.Unescape(values[0]);
			_PhysicalPath = XmlHelper.Unescape(values[1]);
			_Type = (InclusionType)Convert.ToInt32(values[2]);
			reader.Read();
		}

		public XmlSchema GetSchema()
		{
			return null;
		}

		public InclusionItem(string logicalPath, string physicalPath, InclusionType type)
		{
			_LogicalPath = logicalPath;
			_PhysicalPath = physicalPath;
			_Type = type;
		}

		public string LogicalPath
		{
			get
			{
				return _LogicalPath;
			}
		}

		public string PhysicalPath
		{
			get
			{
				return _PhysicalPath;
			}
			set
			{
				_PhysicalPath = value;
			}
		}

		public InclusionType Type
		{
			get
			{
				return _Type;
			}
		}

		public AssetDeclarationDocument Document
		{
			get
			{
				return _Document;
			}
			set
			{
				_Document = value;
			}
		}
	}
}
