using System.Collections.Generic;

namespace BinaryAssetBuilder.Core
{
	public class DefinitionSet : SortedDictionary<string, Definition>
	{
		public DefinitionSet()
		{
		}

		public void AddDefinitions(DefinitionSet definitions)
		{
			Definition existing;
			foreach (Definition definition in definitions.Values)
			{
				if (TryGetValue(definition.Name, out existing) && !definition.Document.SourcePath.Equals(existing.Document.SourcePath))
				{
					throw new BinaryAssetBuilderException(ErrorCode.DuplicateDefine, "Definition {0} defined in {1} is already defined in {2}", definition.Name, definition.Document.SourcePath, existing.Document.SourcePath);
				}
				this[definition.Name] = definition;
			}
		}

		public string GetEvaluatedValue(string name)
		{
			Definition definition;
			if (!TryGetValue(name, out definition))
			{
				return null;
			}
			return definition.EvaluatedValue;
		}
	}
}
