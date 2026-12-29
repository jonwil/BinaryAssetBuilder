using System;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	public class DefinitionPair : IXmlSerializable
	{
		public string Name;

		public string EvaluatedValue;

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("dp");
			writer.WriteAttributeString("d", string.Format("{0};{1}", Name, EvaluatedValue));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			string[] values = reader.Value.Split(new char[] { ';' }, 2);
			Name = values[0];
			EvaluatedValue = values[1];
			reader.MoveToElement();
			reader.Read();
		}

		public XmlSchema GetSchema()
		{
			return null;
		}
	}

	[Serializable]
	public class Definition : IXmlSerializable
	{
		public string Name;

		public string EvaluatedValue;

		public bool IsOverride;

		[NonSerialized]
		public string OriginalValue;

		[NonSerialized]
		public AssetDeclarationDocument Document;

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("ud");
			writer.WriteAttributeString("d", string.Format("{0};{1};{2}", Name, EvaluatedValue, IsOverride));
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.MoveToAttribute("d");
			// The value can hold semicolons of its own.
			string[] values = reader.Value.Split(new char[] { ';' }, 2);
			int end = values[1].LastIndexOf(';');
			Name = values[0];
			EvaluatedValue = values[1].Substring(0, end);
			IsOverride = Convert.ToBoolean(values[1].Substring(end + 1));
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
