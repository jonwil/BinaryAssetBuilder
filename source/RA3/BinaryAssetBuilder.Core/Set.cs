using System;
using System.Collections;
using System.Collections.Generic;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	public class Set<T> : ICollection<T>, ICollection
	{
		private struct Nop
		{
		}

		private static Nop _TheNop = new Nop();

		private IDictionary<T, Nop> _Dictionary;

		public Set()
		{
			_Dictionary = new SortedDictionary<T, Nop>();
		}

		public Set(int capacity)
		{
			_Dictionary = new SortedDictionary<T, Nop>();
		}

		public Set(Set<T> other)
		{
			_Dictionary = new SortedDictionary<T, Nop>(other._Dictionary);
		}

		public Set(IEnumerable<T> original)
		{
			_Dictionary = new SortedDictionary<T, Nop>();
			AddRange(original);
		}

		public int Count
		{
			get
			{
				return _Dictionary.Count;
			}
		}

		public void Add(T a)
		{
			_Dictionary[a] = _TheNop;
		}

		public void AddRange(IEnumerable<T> range)
		{
			foreach (T item in range)
			{
				Add(item);
			}
		}

		public Set<U> ConvertAll<U>(Converter<T, U> converter)
		{
			Set<U> result = new Set<U>(Count);
			foreach (T item in this)
			{
				result.Add(converter(item));
			}
			return result;
		}

		public void Clear()
		{
			_Dictionary.Clear();
		}

		public bool Contains(T a)
		{
			return _Dictionary.ContainsKey(a);
		}

		public void CopyTo(T[] array, int index)
		{
			_Dictionary.Keys.CopyTo(array, index);
		}

		public T[] ToArray()
		{
			T[] array = new T[_Dictionary.Keys.Count];
			_Dictionary.Keys.CopyTo(array, 0);
			return array;
		}

		public bool Remove(T a)
		{
			return _Dictionary.Remove(a);
		}

		public IEnumerator<T> GetEnumerator()
		{
			return _Dictionary.Keys.GetEnumerator();
		}

		public bool IsReadOnly
		{
			get
			{
				return false;
			}
		}

		public static Set<T> Empty
		{
			get
			{
				return new Set<T>(0);
			}
		}

		public override bool Equals(object obj)
		{
			Set<T> a = this;
			Set<T> b = obj as Set<T>;
			if (b == null)
			{
				return false;
			}
			return a == b;
		}

		public override int GetHashCode()
		{
			int hashCode = 0;
			foreach (T item in this)
			{
				hashCode ^= item.GetHashCode();
			}
			return hashCode;
		}

		void ICollection.CopyTo(Array array, int index)
		{
			((ICollection)_Dictionary.Keys).CopyTo(array, index);
		}

		object ICollection.SyncRoot
		{
			get
			{
				return ((ICollection)_Dictionary.Keys).SyncRoot;
			}
		}

		bool ICollection.IsSynchronized
		{
			get
			{
				return ((ICollection)_Dictionary.Keys).IsSynchronized;
			}
		}

		IEnumerator IEnumerable.GetEnumerator()
		{
			return ((IEnumerable)_Dictionary.Keys).GetEnumerator();
		}
	}
}
