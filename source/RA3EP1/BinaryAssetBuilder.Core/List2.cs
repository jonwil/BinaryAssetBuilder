using System;
using System.Collections;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Threading;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	public class List2<T> : IList<T>, IList
	{
		private class ComparisonComparer : IComparer<T>
		{
			private Comparison<T> _comparison;

			public ComparisonComparer(Comparison<T> comparison)
			{
				_comparison = comparison;
			}

			public int Compare(T left, T right)
			{
				return _comparison(left, right);
			}
		}

		[Serializable]
		public struct Enumerator : IEnumerator<T>, IEnumerator
		{
			private List2<T> list;

			private int index;

			private int version;

			private T current;

			internal Enumerator(List2<T> list)
			{
				this.list = list;
				index = 0;
				version = list._version;
				current = default(T);
			}

			public void Dispose()
			{
			}

			public bool MoveNext()
			{
				if (version != list._version)
				{
					throw new Exception("Internal error");
				}
				if (index < list._size)
				{
					current = list[index];
					index++;
					return true;
				}
				index = list._size + 1;
				current = default(T);
				return false;
			}

			public T Current
			{
				get
				{
					return current;
				}
			}

			object IEnumerator.Current
			{
				get
				{
					if (index == 0 || index == list._size + 1)
					{
						throw new Exception("Internal error");
					}
					return Current;
				}
			}

			void IEnumerator.Reset()
			{
				if (version != list._version)
				{
					throw new Exception("Internal error");
				}
				index = 0;
				current = default(T);
			}
		}

		private const int _defaultCapacity = 4;

		private const int _maxBinCapacity = 16384;

		private List<List<T>> _binList;

		private int _size;

		[NonSerialized]
		private object _syncRoot;

		private int _version;

		public List2()
		{
			_binList = new List<List<T>>(0);
		}

		public List2(IEnumerable<T> collection)
			: this()
		{
			if (collection == null)
			{
				throw new Exception("Null collection");
			}
			foreach (T item in collection)
			{
				Add(item);
			}
		}

		public void Add(T item)
		{
			if (_binList.Count == 0)
			{
				_binList.Add(new List<T>());
			}
			List<T> lastBin = _binList[_binList.Count - 1];
			if (lastBin.Capacity > 8192 && lastBin.Capacity != _maxBinCapacity)
			{
				lastBin.Capacity = _maxBinCapacity;
			}
			if (lastBin.Count >= _maxBinCapacity)
			{
				lastBin = new List<T>();
				_binList.Add(lastBin);
			}
			lastBin.Add(item);
			_size++;
			_version++;
		}

		public void AddRange(IEnumerable<T> collection)
		{
			foreach (T item in collection)
			{
				Add(item);
			}
		}

		public ReadOnlyCollection<T> AsReadOnly()
		{
			return new ReadOnlyCollection<T>(this);
		}

		public int BinarySearch(T item)
		{
			return BinarySearch(0, Count, item, null);
		}

		public int BinarySearch(T item, IComparer<T> comparer)
		{
			return BinarySearch(0, Count, item, comparer);
		}

		public int BinarySearch(int index, int count, T item, IComparer<T> comparer)
		{
			if (index != 0)
			{
				throw new Exception("Sorry, List2.BinarySearch() does not support starting from a non-zero index");
			}
			int binIndex = 0;
			int result = -1;
			foreach (List<T> bin in _binList)
			{
				result = bin.BinarySearch(item, comparer);
				if (result < 0)
				{
					binIndex++;
					continue;
				}
				break;
			}
			if (result >= 0)
			{
				return binIndex * _maxBinCapacity + result;
			}
			throw new Exception("Sorry, List2.BinarySearch() was unable to find the input item, and the return value in this case does not properly follow the List.BinarySearch() contract at this time.");
		}

		public void Clear()
		{
			_binList.Clear();
			_size = 0;
			_version++;
		}

		public bool Contains(T item)
		{
			foreach (List<T> bin in _binList)
			{
				if (bin.Contains(item))
				{
					return true;
				}
			}
			return false;
		}

		public IList<TOutput> ConvertAll<TOutput>(Converter<T, TOutput> converter)
		{
			List2<TOutput> converted = new List2<TOutput>();
			int index = 0;
			foreach (List<T> bin in _binList)
			{
				foreach (T item in bin)
				{
					// SDK bug: the new list is empty, so setting its first item throws; nothing is added.
					converted[index] = converter(item);
					index++;
				}
			}
			return converted;
		}

		public void CopyTo(T[] array)
		{
			CopyTo(array, 0);
		}

		public void CopyTo(T[] array, int arrayIndex)
		{
			CopyTo(0, array, arrayIndex, Count);
		}

		public void CopyTo(int index, T[] array, int arrayIndex, int count)
		{
			for (int i = 0; i < count; i++)
			{
				array[arrayIndex + i] = this[index + i];
			}
		}

		public bool Exists(Predicate<T> match)
		{
			return FindIndex(match) != -1;
		}

		public T Find(Predicate<T> match)
		{
			foreach (List<T> bin in _binList)
			{
				foreach (T item in bin)
				{
					if (match(item))
					{
						return item;
					}
				}
			}
			return default(T);
		}

		public IList<T> FindAll(Predicate<T> match)
		{
			List2<T> matches = new List2<T>();
			foreach (List<T> bin in _binList)
			{
				foreach (T item in bin)
				{
					if (match(item))
					{
						matches.Add(item);
					}
				}
			}
			return matches;
		}

		public int FindIndex(Predicate<T> match)
		{
			return FindIndex(0, _size, match);
		}

		public int FindIndex(int startIndex, Predicate<T> match)
		{
			return FindIndex(startIndex, _size - startIndex, match);
		}

		public int FindIndex(int startIndex, int count, Predicate<T> match)
		{
			for (int i = 0; i < count; i++)
			{
				if (match(this[i + startIndex]))
				{
					return i + startIndex;
				}
			}
			return -1;
		}

		public T FindLast(Predicate<T> match)
		{
			for (int i = Count - 1; i >= 0; i--)
			{
				if (match(this[i]))
				{
					return this[i];
				}
			}
			return default(T);
		}

		public int FindLastIndex(Predicate<T> match)
		{
			return FindLastIndex(Count - 1, Count, match);
		}

		public int FindLastIndex(int startIndex, Predicate<T> match)
		{
			return FindLastIndex(startIndex, startIndex + 1, match);
		}

		public int FindLastIndex(int startIndex, int count, Predicate<T> match)
		{
			int endIndex = startIndex - count;
			for (int i = startIndex; i > endIndex; i--)
			{
				if (match(this[i]))
				{
					return i;
				}
			}
			return -1;
		}

		public void ForEach(Action<T> action)
		{
			foreach (List<T> bin in _binList)
			{
				foreach (T item in bin)
				{
					action(item);
				}
			}
		}

		public Enumerator GetEnumerator()
		{
			return new Enumerator(this);
		}

		public IList<T> GetRange(int index, int count)
		{
			List2<T> range = new List2<T>();
			for (int i = 0; i < count; i++)
			{
				range.Add(this[index + i]);
			}
			return range;
		}

		public int IndexOf(T item)
		{
			return IndexOf(item, 0, Count);
		}

		public int IndexOf(T item, int index)
		{
			return IndexOf(item, index, Count - index);
		}

		public int IndexOf(T item, int index, int count)
		{
			for (int i = 0; i < count; i++)
			{
				if (this[i + index].Equals(item))
				{
					return i + index;
				}
			}
			return -1;
		}

		public void Insert(int index, T item)
		{
			if (index == Count)
			{
				Add(item);
				return;
			}
			Add(this[Count - 1]);
			for (int i = Count - 2; i > index; i--)
			{
				this[i] = this[i - 1];
			}
			this[index] = item;
		}

		public void InsertRange(int index, IEnumerable<T> collection)
		{
			foreach (T item in collection)
			{
				Insert(index, item);
				index++;
			}
		}

		private static bool IsCompatibleObject(object value)
		{
			if (!(value is T) && (value != null || typeof(T).IsValueType))
			{
				return false;
			}
			return true;
		}

		public int LastIndexOf(T item)
		{
			return LastIndexOf(item, Count - 1, Count);
		}

		public int LastIndexOf(T item, int index)
		{
			return LastIndexOf(item, index, index + 1);
		}

		public int LastIndexOf(T item, int index, int count)
		{
			for (int i = index; i > index - count; i--)
			{
				if (this[i].Equals(item))
				{
					return i;
				}
			}
			return -1;
		}

		public bool Remove(T item)
		{
			int index = IndexOf(item);
			if (index >= 0)
			{
				RemoveAt(index);
				return true;
			}
			return false;
		}

		public int RemoveAll(Predicate<T> match)
		{
			int removed = 0;
			for (int i = 0; i < Count; i++)
			{
				if (match(this[i]))
				{
					// SDK bug: i still moves on, so the item that took the removed one's place is not tested.
					RemoveAt(i);
					removed++;
				}
			}
			return removed;
		}

		public void RemoveAt(int index)
		{
			int bin = index / _maxBinCapacity;
			int binIndex = index - bin * _maxBinCapacity;
			List<T> items = _binList[bin];
			items.RemoveAt(binIndex);
			if (bin != _binList.Count - 1)
			{
				for (bin++; bin < _binList.Count; bin++)
				{
					List<T> nextItems = _binList[bin];
					T first = nextItems[0];
					items.Add(first);
					nextItems.RemoveAt(0);
					items = nextItems;
				}
			}
			if (_binList[_binList.Count - 1].Count == 0)
			{
				_binList.RemoveAt(_binList.Count - 1);
			}
			_size--;
			_version++;
		}

		public void RemoveRange(int index, int count)
		{
			for (int i = 0; i < count; i++)
			{
				// SDK bug: the items move down after each removal, so every second item goes, some past the range.
				RemoveAt(i + index);
			}
		}

		public void Reverse()
		{
			// SDK bug: a part-filled last bin comes first, so the items are no longer where the indexer looks.
			foreach (List<T> bin in _binList)
			{
				bin.Reverse();
			}
			_binList.Reverse();
			_version++;
		}

		public void Reverse(int index, int count)
		{
			for (int i = 0; i < count / 2; i++)
			{
				// SDK bug: the mirror of i is one past the range's end.
				Swap(i + index, index + count - i);
			}
			_version++;
		}

		private void Swap(int index1, int index2)
		{
			T value = this[index1];
			this[index1] = this[index2];
			this[index2] = value;
		}

		public void Sort()
		{
			Sort(0, Count, null);
		}

		public void Sort(IComparer<T> comparer)
		{
			Sort(0, Count, comparer);
		}

		public void Sort(Comparison<T> comparison)
		{
			Sort(new ComparisonComparer(comparison));
		}

		public void Sort(int index, int count, IComparer<T> comparer)
		{
			if (index != 0 || count != Count)
			{
				throw new Exception("Sorry, List2 does not support partial sorting");
			}
			if (comparer == null)
			{
				comparer = Comparer<T>.Default;
			}
			foreach (List<T> bin in _binList)
			{
				bin.Sort(comparer);
			}
			List2<T> sorted = new List2<T>();
			int[] runningIndicies = new int[_binList.Count];
			for (int i = 0; i < Count; i++)
			{
				T smallestItem = default(T);
				int smallestBin = SortHelp_GetSmallest(runningIndicies, comparer, out smallestItem);
				sorted.Add(smallestItem);
				runningIndicies[smallestBin]++;
			}
			_binList = sorted._binList;
			_version++;
		}

		private int SortHelp_GetSmallest(int[] runningIndicies, IComparer<T> comparer, out T smallestItem)
		{
			int smallestBin = -1;
			smallestItem = default(T);
			for (int i = 0; i < runningIndicies.Length; i++)
			{
				if (runningIndicies[i] >= _binList[i].Count)
				{
					continue;
				}
				T item = _binList[i][runningIndicies[i]];
				// SDK bug: an item of a value type is never null, so default(T) is the first one compared.
				if (smallestItem == null)
				{
					smallestItem = item;
					smallestBin = i;
					continue;
				}
				int order = comparer.Compare(smallestItem, item);
				if (order > 0)
				{
					smallestItem = item;
					smallestBin = i;
				}
			}
			if (smallestBin == -1)
			{
				throw new Exception("Internal error");
			}
			return smallestBin;
		}

		IEnumerator<T> IEnumerable<T>.GetEnumerator()
		{
			return new Enumerator(this);
		}

		void ICollection.CopyTo(Array array, int arrayIndex)
		{
			for (int i = 0; i < Count; i++)
			{
				array.SetValue(this[i], arrayIndex + i);
			}
		}

		IEnumerator IEnumerable.GetEnumerator()
		{
			return new Enumerator(this);
		}

		int IList.Add(object item)
		{
			VerifyValueType(item);
			Add((T)item);
			return Count - 1;
		}

		bool IList.Contains(object item)
		{
			if (IsCompatibleObject(item))
			{
				return Contains((T)item);
			}
			return false;
		}

		int IList.IndexOf(object item)
		{
			if (IsCompatibleObject(item))
			{
				return IndexOf((T)item);
			}
			return -1;
		}

		void IList.Insert(int index, object item)
		{
			VerifyValueType(item);
			Insert(index, (T)item);
		}

		void IList.Remove(object item)
		{
			if (IsCompatibleObject(item))
			{
				Remove((T)item);
			}
		}

		public T[] ToArray()
		{
			T[] items = new T[Count];
			for (int i = 0; i < Count; i++)
			{
				items[i] = this[i];
			}
			return items;
		}

		public void TrimExcess()
		{
		}

		public bool TrueForAll(Predicate<T> match)
		{
			for (int i = 0; i < _size; i++)
			{
				if (!match(this[i]))
				{
					return false;
				}
			}
			return true;
		}

		private static void VerifyValueType(object value)
		{
			if (!IsCompatibleObject(value))
			{
				throw new Exception("Incompatible value type");
			}
		}

		public int Capacity
		{
			get
			{
				return (_binList.Count - 1) * _maxBinCapacity + _binList[_binList.Count - 1].Capacity;
			}
			set
			{
			}
		}

		public int Count
		{
			get
			{
				return _size;
			}
		}

		public T this[int index]
		{
			get
			{
				int bin = index / _maxBinCapacity;
				int binIndex = index - bin * _maxBinCapacity;
				return _binList[bin][binIndex];
			}
			set
			{
				int bin = index / _maxBinCapacity;
				int binIndex = index - bin * _maxBinCapacity;
				_binList[bin][binIndex] = value;
				_version++;
			}
		}

		bool ICollection<T>.IsReadOnly
		{
			get
			{
				return false;
			}
		}

		bool ICollection.IsSynchronized
		{
			get
			{
				return false;
			}
		}

		object ICollection.SyncRoot
		{
			get
			{
				if (_syncRoot == null)
				{
					Interlocked.CompareExchange(ref _syncRoot, new object(), null);
				}
				return _syncRoot;
			}
		}

		bool IList.IsFixedSize
		{
			get
			{
				return false;
			}
		}

		bool IList.IsReadOnly
		{
			get
			{
				return false;
			}
		}

		object IList.this[int index]
		{
			get
			{
				return this[index];
			}
			set
			{
				VerifyValueType(value);
				this[index] = (T)value;
			}
		}
	}
}
