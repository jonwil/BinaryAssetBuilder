using System;
using System.Collections.ObjectModel;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	public class InstanceHandleSet : KeyedCollection<InstanceHandle, InstanceHandle>
	{
		protected override InstanceHandle GetKeyForItem(InstanceHandle item)
		{
			return item;
		}

		public bool TryAdd(InstanceHandle handle)
		{
			if (Contains(handle))
			{
				return false;
			}
			Add(handle);
			return true;
		}
	}
}
