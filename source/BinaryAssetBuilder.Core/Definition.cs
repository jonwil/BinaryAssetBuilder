using System;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;

namespace BinaryAssetBuilder.Core
{
	public class DefinitionPair : IXmlSerializable
	{
		public string Name;

		public string EvaluatedValue;

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("dp");
			writer.WriteAttributeString("d", string.Format("{0};{1}", XmlHelper.Escape(Name), XmlHelper.Escape(EvaluatedValue)));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(';');
			Name = XmlHelper.Unescape(values[0]);
			EvaluatedValue = XmlHelper.Unescape(values[1]);
			reader.MoveToElement();
			reader.Read();
		}

		public XmlSchema GetSchema()
		{
			return null;
		}
	}

	public class Definition : IXmlSerializable
	{
		public string Name;

		public string EvaluatedValue;

		public bool IsOverride;

		public string OriginalValue;

		public AssetDeclarationDocument Document;

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("ud");
			writer.WriteAttributeString("d", string.Format("{0};{1};{2}", XmlHelper.Escape(Name), XmlHelper.Escape(EvaluatedValue), IsOverride));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(';');
			Name = XmlHelper.Unescape(values[0]);
			EvaluatedValue = XmlHelper.Unescape(values[1]);
			IsOverride = Convert.ToBoolean(values[2]);
			reader.MoveToElement();
			reader.Read();
		}

		public XmlSchema GetSchema()
		{
			return null;
		}

		public override string ToString()
		{
			return string.Format("{0} = {1}", Name, (EvaluatedValue != null) ? EvaluatedValue : OriginalValue);
		}
	}
}
