using System;
using System.Collections.Generic;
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
					string scriptText = script.FirstChild.Value;
					if (scriptText.Contains(transitionFunction))
					{
						int callStart = scriptText.LastIndexOf(transitionFunction);
						int callEnd = callStart + transitionFunction.Length;
						int nameStart = scriptText.IndexOf("(\"", callEnd) + 2;
						int nameEnd = scriptText.IndexOf("\")", nameStart);
						string stateName = scriptText.Substring(nameStart, nameEnd - nameStart);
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

			// No two animation states may have the same ConditionsYes flags, in whatever order; counts the states of each StateName.
			private static bool VerifyDrawModules_UniqueConditionsYes(XmlNode mod, string gameObjectId, ref Dictionary<string, int> stateNameAttributes)
			{
				bool valid = true;
				XmlNodeList states = mod.SelectNodes("ea:AnimationState", _NamespaceManager);
				Dictionary<string, int> conditions = new Dictionary<string, int>();
				foreach (XmlNode state in states)
				{
					XmlAttribute conditionsYes = state.Attributes["ConditionsYes"];
					if (conditionsYes != null)
					{
						string condition = conditionsYes.Value;
						if (!conditions.ContainsKey(condition))
						{
							string[] flags = condition.Split(' ');
							bool duplicate = false;
							foreach (string known in conditions.Keys)
							{
								string[] knownFlags = known.Split(' ');
								if (knownFlags.Length == flags.Length)
								{
									bool same = true;
									for (int i = 0; i < flags.Length; i++)
									{
										string flagName = flags[i];
										bool found = false;
										for (int j = 0; j < knownFlags.Length; j++)
										{
											if (flagName.Equals(knownFlags[j]))
											{
												found = true;
												break;
											}
										}
										if (!found)
										{
											same = false;
											break;
										}
									}
									if (same)
									{
										duplicate = true;
									}
								}
							}
							if (!duplicate)
							{
								conditions.Add(condition, flags.Length);
							}
							else
							{
								_Tracer.TraceWarning("GameObject {0} has duplicate ConditionYes entries for {1} in draw element {2}", gameObjectId, condition, mod.Name);
								valid = false;
							}
						}
						else
						{
							_Tracer.TraceWarning("GameObject {0} has duplicate ConditionYes entries for {1} in draw element {2}", gameObjectId, condition, mod.Name);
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
			private readonly List<uint> _UnlockableIdList = new List<uint>();

			public void Reset()
			{
				_UnlockableIdList.Clear();
			}

			public bool Verify(InstanceDeclaration declaration)
			{
				uint unlockableId = Convert.ToUInt32(declaration.Node.Attributes["UnlockableId"].Value);
				string unlockableEntitlementId = declaration.Node.Attributes["id"].Value;

				if (_UnlockableIdList.Contains(unlockableId))
				{
					_Tracer.TraceError("Duplicate UnlockableId {0} found in UnlockableEntitlement: {1}", unlockableId, unlockableEntitlementId);
					return false;
				}

				if (unlockableId != _UnlockableIdList.Count + 1)
				{
					_Tracer.TraceError("Out-of-sequence UnlockableId {0} found in UnlockableEntitlement: {1}", unlockableId, unlockableEntitlementId);
					return false;
				}

				_UnlockableIdList.Add(unlockableId);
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
