using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	public class InstanceSet : KeyedCollection<InstanceHandle, InstanceDeclaration>
	{
		protected override InstanceHandle GetKeyForItem(InstanceDeclaration item)
		{
			return item.Handle;
		}

		public bool TryGetValue(InstanceHandle key, out InstanceDeclaration value)
		{
			if (Dictionary == null)
			{
				value = null;
				return false;
			}
			return Dictionary.TryGetValue(key, out value);
		}

		public InstanceDeclaration[] ToArray()
		{
			if (Count == 0)
			{
				return null;
			}
			List<InstanceDeclaration> instances = new List<InstanceDeclaration>();
			foreach (InstanceDeclaration instance in Items)
			{
				instances.Add(instance);
			}
			return instances.ToArray();
		}

		public InstanceSet()
		{
		}

		public InstanceSet(AssetDeclarationDocument document, InstanceDeclaration[] instances)
		{
			if (instances == null)
			{
				return;
			}
			foreach (InstanceDeclaration instance in instances)
			{
				instance.Initialize(document);
				Add(instance);
			}
		}

		public bool TryAdd(InstanceDeclaration declaration)
		{
			if (Contains(declaration.Handle))
			{
				return false;
			}
			Add(declaration);
			return true;
		}

		public void Add(InstanceSet other)
		{
			foreach (InstanceDeclaration instance in other)
			{
				TryAdd(instance);
			}
		}

		public void Add(List<InstanceDeclaration> other)
		{
			foreach (InstanceDeclaration instance in other)
			{
				TryAdd(instance);
			}
		}
	}
}
