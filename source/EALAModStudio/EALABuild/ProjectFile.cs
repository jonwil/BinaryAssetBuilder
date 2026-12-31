using System;
using System.IO;
using System.Text;
using System.Xml;

namespace EALABuild
{
	// Writes the project file of a mod for BinaryAssetBuilder: a stream for its data and one for each of its UI folders.
	static class ProjectFile
	{
		private const string ProjectNamespace = "urn:xmlns:ea.com:babproject";

		private const string AssetNamespace = "uri:ea.com:eala:asset";

		public static void Write(string modName)
		{
			string modXml = StaticPaths.convertModNameToModXMLPath(modName);
			if (!File.Exists(modXml))
			{
				return;
			}
			string projectFile = StaticPaths.convertModNameToBABProjPath(modName);
			Directory.CreateDirectory(Path.GetDirectoryName(projectFile));
			using (XmlWriter writer = CreateWriter(projectFile))
			{
				writer.WriteStartElement("BinaryAssetBuilderProject", ProjectNamespace);
				writer.WriteStartElement("Stream", ProjectNamespace);
				writer.WriteAttributeString("Source", modXml);
				writer.WriteStartElement("Configuration", ProjectNamespace);
				writer.WriteAttributeString("Name", "");
				writer.WriteAttributeString("Default", "true");
				foreach (string stream in GameInfo.Current.BaseStreams)
				{
					writer.WriteStartElement("StreamReference", ProjectNamespace);
					writer.WriteAttributeString("ReferenceName", stream + ".xml");
					writer.WriteAttributeString("ReferenceManifest", StaticPaths.convertStreamNameToManifestPath(stream));
					writer.WriteAttributeString("ReferenceConfiguration", "");
					writer.WriteEndElement();
				}
				writer.WriteEndElement();
				writer.WriteEndElement();

				string uiFolder = StaticPaths.convertModNametoUIFolderPath(modName);
				if (Directory.Exists(uiFolder))
				{
					foreach (string folder in Directory.GetDirectories(uiFolder))
					{
						writer.WriteStartElement("Stream", ProjectNamespace);
						writer.WriteAttributeString("Source", WriteUIStream(folder, modName));
						writer.WriteStartElement("Configuration", ProjectNamespace);
						writer.WriteAttributeString("Name", "");
						writer.WriteEndElement();
						writer.WriteEndElement();
					}
				}
				writer.WriteEndElement();
			}
		}

		// The stream of a UI folder is a file beside it that includes the one in it.
		private static string WriteUIStream(string folder, string modName)
		{
			string file = folder + ".xml";
			if (!File.Exists(file))
			{
				string name = Path.GetFileName(folder);
				using (XmlWriter writer = CreateWriter(file))
				{
					writer.WriteStartElement("AssetDeclaration", AssetNamespace);
					writer.WriteStartElement("Includes", AssetNamespace);
					writer.WriteStartElement("Include", AssetNamespace);
					writer.WriteAttributeString("type", "all");
					writer.WriteAttributeString("source", "DATA:" + Path.Combine(StaticPaths.convertModNameToRelativeUIFolderPath(modName), name, name + ".xml"));
				}
			}
			return file;
		}

		private static XmlWriter CreateWriter(string file)
		{
			XmlWriterSettings settings = new XmlWriterSettings();
			settings.Encoding = Encoding.UTF8;
			settings.Indent = true;
			return XmlWriter.Create(file, settings);
		}
	}
}
