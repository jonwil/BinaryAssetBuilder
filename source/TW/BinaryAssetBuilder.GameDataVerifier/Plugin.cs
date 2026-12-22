using System;
using System.Collections.Generic;
using System.Xml;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder.GameDataVerifier
{
	class Plugin : IAssetBuilderVerifierPlugin
	{
		private XmlNamespaceManager _NamespaceManager;

		private static Tracer _Tracer = Tracer.GetTracer("GameDataVerifier", "Verifies that Sage RTS data is logic correct");

		public void Initialize(object configSection, TargetPlatform platform)
		{
		}

		// A game object's modules must each have a name, and no two the same name.
		private bool VerifyGameObject(string gameObjectId, string srcFile, XmlNode node)
		{
			bool valid = true;
			XmlNodeList modules = node.SelectNodes("ea:Behaviors/* | ea:Draws/* | ea:AI/* | ea:Body/*", _NamespaceManager);
			Set<string> moduleNames = new Set<string>();
			foreach (XmlNode module in modules)
			{
				XmlAttribute id = module.Attributes["id"];
				if (id == null || id.Value == "")
				{
					_Tracer.TraceError("GameObject {0} has an unnamed module {1} in file {2}", gameObjectId, module.Name, srcFile);
					valid = false;
				}
				else
				{
					string moduleName = id.Value.ToLower();
					if (moduleNames.Contains(moduleName))
					{
						_Tracer.TraceError("GameObject {0} has 2 modules with the name {1} in file {2}", gameObjectId, id.Value, srcFile);
						valid = false;
					}
					else
					{
						moduleNames.Add(moduleName);
					}
				}
			}
			return valid;
		}

		public bool VerifyInstance(InstanceDeclaration declaration)
		{
			_NamespaceManager = declaration.Document.NamespaceManager;
			switch (declaration.Node.Name)
			{
				case "GameObject":
					return VerifyGameObject(declaration.Node.Attributes["id"].Value, declaration.Document.SourcePath, declaration.Node);
			}
			return true;
		}
	}
}
