using System;
using System.Collections.Generic;

namespace BinaryAssetBuilder.Core
{
	// Puts the assets of a stream in the order the games expect. The comparers only know the order of assets that
	// depend on each other, so where the others go follows from the steps of the sort. These are the steps of
	// .NET Framework 2.0, which the games' own streams were sorted with. List.Sort of a newer one gives another order.
	internal static class StreamSorter
	{
		public static void Sort(List<InstanceDeclaration> instances, IComparer<InstanceDeclaration> comparer)
		{
			InstanceDeclaration[] items = instances.ToArray();
			int partSize = Math.Min(Game.Current.StreamSortSize, Math.Max(items.Length, 1));
			int partCount = (items.Length + partSize - 1) / partSize;
			for (int part = 0; part < partCount; part++)
			{
				int start = part * partSize;
				int end = Math.Min(start + partSize, items.Length);
				QuickSort(items, start, end - 1, comparer);
			}
			if (partCount > 1)
			{
				items = Merge(items, partSize, partCount, comparer);
			}
			instances.Clear();
			instances.AddRange(items);
		}

		private static InstanceDeclaration[] Merge(InstanceDeclaration[] items, int partSize, int partCount, IComparer<InstanceDeclaration> comparer)
		{
			InstanceDeclaration[] merged = new InstanceDeclaration[items.Length];
			int[] positions = new int[partCount];
			for (int i = 0; i < merged.Length; i++)
			{
				int smallestPart = -1;
				InstanceDeclaration smallest = null;
				for (int part = 0; part < partCount; part++)
				{
					int position = part * partSize + positions[part];
					if (positions[part] == partSize || position >= items.Length)
					{
						continue;
					}
					if (smallestPart == -1 || comparer.Compare(smallest, items[position]) > 0)
					{
						smallest = items[position];
						smallestPart = part;
					}
				}
				merged[i] = smallest;
				positions[smallestPart]++;
			}
			return merged;
		}

		private static void SwapIfGreater(InstanceDeclaration[] items, IComparer<InstanceDeclaration> comparer, int a, int b)
		{
			if (a != b && comparer.Compare(items[a], items[b]) > 0)
			{
				InstanceDeclaration item = items[a];
				items[a] = items[b];
				items[b] = item;
			}
		}

		private static void QuickSort(InstanceDeclaration[] items, int left, int right, IComparer<InstanceDeclaration> comparer)
		{
			while (left < right)
			{
				int i = left;
				int j = right;
				int middle = i + ((j - i) >> 1);
				SwapIfGreater(items, comparer, i, middle);
				SwapIfGreater(items, comparer, i, j);
				SwapIfGreater(items, comparer, middle, j);
				InstanceDeclaration pivot = items[middle];
				do
				{
					while (comparer.Compare(items[i], pivot) < 0)
					{
						i++;
					}
					while (comparer.Compare(pivot, items[j]) < 0)
					{
						j--;
					}
					if (i > j)
					{
						break;
					}
					if (i < j)
					{
						InstanceDeclaration item = items[i];
						items[i] = items[j];
						items[j] = item;
					}
					i++;
					j--;
				}
				while (i <= j);
				if (j - left <= right - i)
				{
					QuickSort(items, left, j, comparer);
					left = i;
				}
				else
				{
					QuickSort(items, i, right, comparer);
					right = j;
				}
			}
		}
	}
}
