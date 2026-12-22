using System;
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
