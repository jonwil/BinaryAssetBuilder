using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	[ComVisible(false)]
	public abstract class KeyedCollection2<TKey, TItem> : Collection2<TItem>
	{
		private const int defaultThreshold = 0;

		private IEqualityComparer<TKey> comparer;

		private SortedDictionary<TKey, TItem> dict;

		private int keyCount;

		private int threshold;

		protected KeyedCollection2()
			: this(null, defaultThreshold)
		{
		}

		protected KeyedCollection2(IEqualityComparer<TKey> comparer)
			: this(comparer, defaultThreshold)
		{
		}

		protected KeyedCollection2(IEqualityComparer<TKey> comparer, int dictionaryCreationThreshold)
		{
			if (comparer == null)
			{
				comparer = EqualityComparer<TKey>.Default;
			}
			if (dictionaryCreationThreshold == -1)
			{
				dictionaryCreationThreshold = int.MaxValue;
			}
			if (dictionaryCreationThreshold < -1)
			{
				throw new Exception("Internal error");
			}
			this.comparer = comparer;
			threshold = dictionaryCreationThreshold;
		}

		private void AddKey(TKey key, TItem item)
		{
			if (dict != null)
			{
				dict.Add(key, item);
			}
			else if (keyCount == threshold)
			{
				CreateDictionary();
				dict.Add(key, item);
			}
			else
			{
				if (Contains(key))
				{
					throw new Exception("Internal error");
				}
				keyCount++;
			}
		}

		protected void ChangeItemKey(TItem item, TKey newKey)
		{
			if (!ContainsItem(item))
			{
				throw new Exception("Internal error");
			}
			TKey keyForItem = GetKeyForItem(item);
			if (!comparer.Equals(keyForItem, newKey))
			{
				if (newKey != null)
				{
					AddKey(newKey, item);
				}
				if (keyForItem != null)
				{
					RemoveKey(keyForItem);
				}
			}
		}

		protected override void ClearItems()
		{
			base.ClearItems();
			if (dict != null)
			{
				dict.Clear();
			}
			keyCount = 0;
		}

		public bool Contains(TKey key)
		{
			if (key == null)
			{
				throw new Exception("Internal error");
			}
			if (dict != null)
			{
				return dict.ContainsKey(key);
			}
			if (key != null)
			{
				foreach (TItem item in Items)
				{
					if (comparer.Equals(GetKeyForItem(item), key))
					{
						return true;
					}
				}
			}
			return false;
		}

		private bool ContainsItem(TItem item)
		{
			TKey key;
			if (dict == null || (key = GetKeyForItem(item)) == null)
			{
				return Items.Contains(item);
			}
			TItem itemInDict;
			if (dict.TryGetValue(key, out itemInDict))
			{
				return EqualityComparer<TItem>.Default.Equals(itemInDict, item);
			}
			return false;
		}

		private void CreateDictionary()
		{
			dict = new SortedDictionary<TKey, TItem>();
			foreach (TItem item in Items)
			{
				TKey key = GetKeyForItem(item);
				if (key != null)
				{
					dict.Add(key, item);
				}
			}
		}

		protected abstract TKey GetKeyForItem(TItem item);

		protected override void InsertItem(int index, TItem item)
		{
			TKey key = GetKeyForItem(item);
			if (key != null)
			{
				AddKey(key, item);
			}
			base.InsertItem(index, item);
		}

		public bool Remove(TKey key)
		{
			if (key == null)
			{
				throw new Exception("Internal error");
			}
			if (dict != null)
			{
				if (dict.ContainsKey(key))
				{
					return Remove(dict[key]);
				}
				return false;
			}
			if (key != null)
			{
				for (int i = 0; i < Items.Count; i++)
				{
					if (comparer.Equals(GetKeyForItem(Items[i]), key))
					{
						RemoveItem(i);
						return true;
					}
				}
			}
			return false;
		}

		protected override void RemoveItem(int index)
		{
			TKey key = GetKeyForItem(Items[index]);
			if (key != null)
			{
				RemoveKey(key);
			}
			base.RemoveItem(index);
		}

		private void RemoveKey(TKey key)
		{
			if (dict != null)
			{
				dict.Remove(key);
			}
			else
			{
				keyCount--;
			}
		}

		protected override void SetItem(int index, TItem item)
		{
			TKey newKey = GetKeyForItem(item);
			TKey oldKey = GetKeyForItem(Items[index]);
			if (comparer.Equals(oldKey, newKey))
			{
				if (newKey != null && dict != null)
				{
					dict[newKey] = item;
				}
			}
			else
			{
				if (newKey != null)
				{
					AddKey(newKey, item);
				}
				if (oldKey != null)
				{
					RemoveKey(oldKey);
				}
			}
			base.SetItem(index, item);
		}

		public IEqualityComparer<TKey> Comparer
		{
			get
			{
				return comparer;
			}
		}

		protected IDictionary<TKey, TItem> Dictionary
		{
			get
			{
				return dict;
			}
		}

		public TItem this[TKey key]
		{
			get
			{
				if (key == null)
				{
					throw new Exception("Internal error");
				}
				if (dict != null)
				{
					return dict[key];
				}
				foreach (TItem item in Items)
				{
					if (comparer.Equals(GetKeyForItem(item), key))
					{
						return item;
					}
				}
				throw new Exception("Internal error");
			}
		}
	}

	[Serializable]
	public class InstanceHandleSet : KeyedCollection2<InstanceHandle, InstanceHandle>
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
