using System;
using System.Collections.Generic;
using BinaryAssetBuilder.Utility;

namespace AssetResolver
{
	// Finds the assets a stream refers to that no loaded stream has.
	class AssetFinder
	{
		private const uint BaseRenderAssetType = 0xB22F87C9;

		// W3DCollisionBox, W3DContainer and W3DMesh
		private static readonly uint[] _renderAssetTypes = { 0xE3181C04, 0xF0F08712, 0xC2B1A262 };

		private readonly bool _verbose;

		private readonly HashSet<(uint, uint)> _loaded = new HashSet<(uint, uint)>();

		private readonly Dictionary<(uint, uint), Asset> _worldBuilder = new Dictionary<(uint, uint), Asset>();

		private readonly HashSet<Asset> _missing = new HashSet<Asset>();

		private readonly Dictionary<(uint, uint), ReferenceHandle> _dangling = new Dictionary<(uint, uint), ReferenceHandle>();

		public AssetFinder(bool verbose)
		{
			_verbose = verbose;
		}

		// The references to assets of loaded streams
		public int LoadedCount { get; private set; }

		// The references to assets no stream has
		public ICollection<ReferenceHandle> Dangling => _dangling.Values;

		public void AddLoaded(IEnumerable<Asset> assets)
		{
			foreach (Asset asset in assets)
			{
				_loaded.Add((asset.TypeId, asset.InstanceId));
			}
		}

		public void AddWorldBuilder(Manifest manifest)
		{
			foreach (Asset asset in manifest.Assets)
			{
				_worldBuilder.TryAdd((asset.TypeId, asset.InstanceId), asset);
			}
		}

		// The assets only the WorldBuilder's stream has, with all they need in turn, in its order.
		public List<Asset> FindMissing(IEnumerable<Manifest> manifests)
		{
			Queue<Asset> assets = new Queue<Asset>();
			foreach (Manifest manifest in manifests)
			{
				foreach (Asset asset in manifest.Assets)
				{
					assets.Enqueue(asset);
				}
			}
			while (assets.Count > 0)
			{
				Asset asset = assets.Dequeue();
				if (_verbose)
				{
					Console.WriteLine("{0} {1}", asset.InstanceName, asset.TypeName);
				}
				foreach (ReferenceHandle reference in asset.ExternalReferences)
				{
					Asset missing = Find(reference);
					if (missing != null && _missing.Add(missing))
					{
						assets.Enqueue(missing);
					}
				}
			}
			List<Asset> result = new List<Asset>(_missing);
			result.Sort((x, y) => x.Index.CompareTo(y.Index));
			return result;
		}

		private Asset Find(ReferenceHandle reference)
		{
			uint[] types = reference.TypeId == BaseRenderAssetType ? _renderAssetTypes : new uint[] { reference.TypeId };
			foreach (uint type in types)
			{
				if (_loaded.Contains((type, reference.InstanceId)))
				{
					LoadedCount++;
					return null;
				}
			}
			Asset found = null;
			foreach (uint type in types)
			{
				if (_worldBuilder.TryGetValue((type, reference.InstanceId), out Asset asset) && (found == null || asset.Index < found.Index))
				{
					found = asset;
				}
			}
			if (found != null)
			{
				// The reference names the asset's own type from now on.
				reference.TypeId = found.TypeId;
				return found;
			}
			_dangling.TryAdd((reference.TypeId, reference.InstanceId), reference);
			return null;
		}
	}
}
