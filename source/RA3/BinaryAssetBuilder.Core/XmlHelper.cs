using System;
using System.Collections;
using System.Xml;
using System.Xml.Serialization;

namespace BinaryAssetBuilder.Core
{
	public class XmlHelper
	{
		public static object ReadCollection(XmlReader reader, string name, Type type)
		{
			if (reader.Name != name)
			{
				return null;
			}
			reader.MoveToFirstAttribute();
			int count = reader.ReadContentAsInt();
			reader.MoveToElement();
			reader.Read();
			ArrayList items = new ArrayList();
			for (int i = 0; i < count; i++)
			{
				IXmlSerializable serializable = Activator.CreateInstance(type) as IXmlSerializable;
				if (serializable != null)
				{
					serializable.ReadXml(reader);
					items.Add(serializable);
				}
			}
			reader.Read();
			return items.ToArray(type);
		}

		public static string[] ReadStringArrayElement(XmlReader reader, string name)
		{
			if (reader.Name != name)
			{
				return null;
			}
			return reader.ReadElementString().Split(';');
		}

		public static void WriteCollection(XmlWriter writer, string name, ICollection collection)
		{
			if (collection == null)
			{
				return;
			}
			writer.WriteStartElement(name);
			writer.WriteAttributeString("c", collection.Count.ToString());
			foreach (object item in collection)
			{
				IXmlSerializable serializable = item as IXmlSerializable;
				if (serializable != null)
				{
					serializable.WriteXml(writer);
				}
			}
			writer.WriteEndElement();
		}

		public static void WriteStringArrayElement(XmlWriter writer, string name, string[] strings)
		{
			if (strings == null)
			{
				return;
			}
			writer.WriteElementString(name, string.Join(";", strings));
		}
	}
}
