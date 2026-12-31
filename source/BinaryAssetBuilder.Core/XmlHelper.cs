using System;
using System.Collections;
using System.Collections.Generic;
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

		// Makes a text fit between semicolons, as it can hold some of its own.
		public static string Escape(string text)
		{
			return Uri.EscapeDataString(text ?? "");
		}

		public static string Unescape(string text)
		{
			return Uri.UnescapeDataString(text);
		}

		public static List<string> ReadStrings(XmlReader reader, string name)
		{
			if (reader.Name != name)
			{
				return null;
			}
			return new List<string>(Array.ConvertAll(reader.ReadElementString().Split(';'), Unescape));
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

		public static void WriteStrings(XmlWriter writer, string name, List<string> strings)
		{
			if (strings == null)
			{
				return;
			}
			writer.WriteElementString(name, string.Join(";", strings.ConvertAll(Escape)));
		}
	}
}
