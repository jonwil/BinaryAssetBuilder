using System;
using System.Collections;
using System.Configuration;
using System.Xml;
using System.Xml.Serialization;

namespace BinaryAssetBuilder
{
	public class SerializedSectionHandler : IConfigurationSectionHandler
	{
		public object Create(object parent, object configContext, XmlNode section)
		{
			XmlAttribute typeAttribute = section.Attributes["serializedType"];
			if (typeAttribute == null)
			{
				throw new ConfigurationErrorsException("Serialized type not specified.", section);
			}
			string typeName = typeAttribute.Value;
			Type type = Type.GetType(typeName, false);
			if (type == null)
			{
				throw new ConfigurationErrorsException("Serialized type not found or can not be instantiated");
			}
			XmlElement root = section.OwnerDocument.CreateElement(type.Name);
			while (section.FirstChild != null)
			{
				root.AppendChild(section.FirstChild);
			}
			while (section.Attributes.Count != 0)
			{
				root.Attributes.Append(section.Attributes[0]);
			}
			section.AppendChild(root);
			object result = null;
			try
			{
				XmlSerializer serializer = new XmlSerializer(type);
				XmlNodeReader reader = new XmlNodeReader(root);
				result = serializer.Deserialize(reader);
				reader.Close();
			}
			catch (XmlException e)
			{
				throw new ConfigurationErrorsException("XML parsing error", e);
			}
			return result;
		}
	}
}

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
				if (i == 6012)
				{
					i = 6012;
				}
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
