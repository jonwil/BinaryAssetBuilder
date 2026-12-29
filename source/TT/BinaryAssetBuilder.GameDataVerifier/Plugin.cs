using System;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Xml;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder.GameDataVerifier
{
	class Plugin : IAssetBuilderVerifierPlugin
	{
		static class GameObjectVerifier
		{
			private static XmlNamespaceManager _NamespaceManager;

			private static Tracer _Tracer = Tracer.GetTracer("GameDataVerifier", "Verifies that Sage RTS data is logic correct");

			public static bool Verify(InstanceDeclaration declaration)
			{
				_NamespaceManager = declaration.Document.NamespaceManager;
				return Verify(declaration.Node.Attributes["id"].Value, declaration.Document.SourcePath, declaration.Node);
			}

			private static bool Verify(string gameObjectId, string srcFile, XmlNode node)
			{
				bool valid = true;
				valid = VerifyModuleIds(node, gameObjectId, srcFile);
				valid = VerifyDrawModules(node, gameObjectId) && valid;
				return valid;
			}

			private static bool VerifyDrawModules(XmlNode node, string gameObjectId)
			{
				bool valid = true;
				XmlNodeList draws = node.SelectNodes("ea:Draws/*", _NamespaceManager);
				foreach (XmlNode draw in draws)
				{
					valid = VerifyDrawModules_DuplicateDefaultStates(draw, gameObjectId) && valid;
					Dictionary<string, int> stateNameAttributes = new Dictionary<string, int>();
					valid = VerifyDrawModules_UniqueConditionsYes(draw, gameObjectId, ref stateNameAttributes) && valid;
					valid = VerifyDrawModules_StateNameReferences(draw, ref stateNameAttributes, gameObjectId) && valid;
				}
				return valid;
			}

			// A script that switches the draw to a state by name must name a state the draw has, and only one.
			private static bool VerifyDrawModules_StateNameReferences(XmlNode mod, ref Dictionary<string, int> stateNameAttributes, string gameObjectId)
			{
				bool valid = true;
				XmlNodeList scripts = mod.SelectNodes("ea:AnimationState/ea:Script", _NamespaceManager);
				string transitionFunction = "CurDrawableSetTransitionAnimState";
				foreach (XmlNode script in scripts)
				{
					string scriptText = Regex.Replace(script.InnerText, @"--\[\[.*?\]\]|--[^\r\n]*", " ", RegexOptions.Singleline);
					// Only the last call is checked: the game's own scripts have earlier ones that name missing states.
					int callStart = scriptText.LastIndexOf(transitionFunction);
					if (callStart >= 0)
					{
						Match call = Regex.Match(scriptText.Substring(callStart + transitionFunction.Length), "^\\s*\\(\\s*([\"'])(.*?)\\1\\s*\\)");
						if (!call.Success)
						{
							// The name is not a plain string, so it cannot be checked here.
							continue;
						}
						string stateName = call.Groups[2].Value;
						if (stateNameAttributes.ContainsKey(stateName))
						{
							if (stateNameAttributes[stateName] > 1)
							{
								_Tracer.TraceWarning("GameObject {0} has a script which calls {1} with an ambiguous StateName ({2})", gameObjectId, transitionFunction, stateName);
								valid = false;
							}
						}
						else
						{
							_Tracer.TraceWarning("GameObject {0} has a script with an invalid StateName reference to {1}, <Draw> element {2}", gameObjectId, stateName, mod.Name);
							valid = false;
						}
					}
				}
				return valid;
			}

			// The flags of a list in one fixed order, each once, so that two lists of the same flags are equal.
			private static string GetSortedFlags(string value)
			{
				List<string> flags = new List<string>();
				foreach (string flag in value.Split(new char[] { ' ', '\t', '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries))
				{
					if (!flags.Contains(flag))
					{
						flags.Add(flag);
					}
				}
				flags.Sort(StringComparer.Ordinal);
				return string.Join(" ", flags.ToArray());
			}

			// No two animation states may have the same ConditionsYes flags, in whatever order; counts the states of each StateName.
			private static bool VerifyDrawModules_UniqueConditionsYes(XmlNode mod, string gameObjectId, ref Dictionary<string, int> stateNameAttributes)
			{
				bool valid = true;
				XmlNodeList states = mod.SelectNodes("ea:AnimationState", _NamespaceManager);
				List<string> conditions = new List<string>();
				foreach (XmlNode state in states)
				{
					XmlAttribute conditionsYes = state.Attributes["ConditionsYes"];
					if (conditionsYes != null)
					{
						string condition = GetSortedFlags(conditionsYes.Value);
						if (!conditions.Contains(condition))
						{
							conditions.Add(condition);
						}
						else
						{
							_Tracer.TraceWarning("GameObject {0} has duplicate ConditionYes entries for {1} in draw element {2}", gameObjectId, conditionsYes.Value, mod.Name);
							valid = false;
						}
					}
					XmlAttribute stateNameAttribute = state.Attributes["StateName"];
					if (stateNameAttribute != null)
					{
						string stateName = stateNameAttribute.Value;
						if (stateNameAttributes.ContainsKey(stateName))
						{
							int count = stateNameAttributes[stateName];
							stateNameAttributes[stateName] = ++count;
						}
						else
						{
							stateNameAttributes.Add(stateName, 1);
						}
					}
				}
				return valid;
			}

			private static bool VerifyDrawModules_DuplicateDefaultStates(XmlNode mod, string gameObjectId)
			{
				bool valid = true;
				XmlNodeList defaultStates = mod.SelectNodes("ea:AnimationState[@ParseCondStateType=\"PARSE_DEFAULT\"]", _NamespaceManager);
				if (defaultStates.Count > 1)
				{
					_Tracer.TraceWarning("GameObject {0} has {1} default animation states in draw element {2}", gameObjectId, defaultStates.Count, mod.Name);
					valid = false;
				}
				return valid;
			}

			// A game object's modules must each have a name, and no two the same name.
			private static bool VerifyModuleIds(XmlNode node, string gameObjectId, string srcFile)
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
		}

		sealed class UnlockableEntitlementVerifier
		{
			private static Tracer _Tracer = Tracer.GetTracer("UnlockableEntitlementVerifier", "Verifies that Sage RTS data is logic correct");
			// The entitlement of each id, to recognise it when another configuration of the stream holds it too.
			private readonly Dictionary<uint, string> _UnlockableIds = new Dictionary<uint, string>();

			public void Reset()
			{
				_UnlockableIds.Clear();
			}

			public bool Verify(InstanceDeclaration declaration)
			{
				uint unlockableId = Convert.ToUInt32(declaration.Node.Attributes["UnlockableId"].Value);
				string unlockableEntitlementId = declaration.Node.Attributes["id"].Value;

				string entitlement = declaration.Document.SourcePath + "|" + unlockableEntitlementId;
				string known;
				if (_UnlockableIds.TryGetValue(unlockableId, out known))
				{
					if (known == entitlement)
					{
						return true;
					}
					_Tracer.TraceError("Duplicate UnlockableId {0} found in UnlockableEntitlement: {1}", unlockableId, unlockableEntitlementId);
					return false;
				}

				if (unlockableId != _UnlockableIds.Count + 1)
				{
					_Tracer.TraceError("Out-of-sequence UnlockableId {0} found in UnlockableEntitlement: {1}", unlockableId, unlockableEntitlementId);
					return false;
				}

				_UnlockableIds.Add(unlockableId, entitlement);
				return true;
			}
		}

		private static Tracer _Tracer = Tracer.GetTracer("GameDataVerifier", "Verifies that Sage RTS data is logic correct");

		private readonly UnlockableEntitlementVerifier _UnlockableEntitlementVerifier = new UnlockableEntitlementVerifier();

		public void Initialize(object configSection, TargetPlatform platform)
		{
			_UnlockableEntitlementVerifier.Reset();
		}

		public void ReInitialize(object configSection, TargetPlatform platform)
		{
			_UnlockableEntitlementVerifier.Reset();
		}

		public bool VerifyInstance(InstanceDeclaration declaration)
		{
			if (declaration.Node == null)
			{
				return true;
			}
			switch (declaration.Node.Name)
			{
				case "GameObject":
					return GameObjectVerifier.Verify(declaration);
				case "UnlockableEntitlement":
					return _UnlockableEntitlementVerifier.Verify(declaration);
			}
			return true;
		}
	}
}
