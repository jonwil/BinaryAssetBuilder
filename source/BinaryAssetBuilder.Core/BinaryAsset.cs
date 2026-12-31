using System;
using System.IO;
using System.Threading;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	public class BinaryAsset
	{
		private enum Availability
		{
			Invalid,
			Missing,
			Present
		}

		private static Tracer _Tracer = Tracer.GetTracer("BinaryAsset", "Provides output management for assets");

		private InstanceDeclaration _Instance;

		private string _CacheDirectory;

		private string _AssetOutputDirectory;

		private string _CustomDataOutputDirectory;

		private string _AssetFileName;

		private string _CustomDataFileName;

		private AssetBuffer _Buffer;

		private bool _IsOutputAsset;

		private Availability _MemoryAvailability;

		private Availability _CacheAvailability;

		private Availability _OutputAvailability;

		private AssetLocationInfo _LastLocationInfo;

		private Availability _LocalAvailability;

		private Availability _BasePatchStreamAvailability;

		private AssetHeader _AssetHeader;

		private OutputManager _Parent;

		public AssetBuffer Buffer
		{
			get
			{
				return _Buffer;
			}
			set
			{
				_Buffer = value;
				UpdateMemoryAvailability(true);
			}
		}

		public bool IsOutputAsset
		{
			get
			{
				return _IsOutputAsset;
			}
			set
			{
				_IsOutputAsset = value;
			}
		}

		public string FileBase
		{
			get
			{
				return _Instance.Handle.FileBase;
			}
		}

		public InstanceDeclaration Instance
		{
			get
			{
				return _Instance;
			}
			set
			{
				_Instance = value;
			}
		}

		public int InstanceFileSize
		{
			get
			{
				if (_AssetHeader == null)
				{
					UpdateAssetHeader(false);
				}
				return _AssetHeader.InstanceDataSize;
			}
		}

		public int RelocationFileSize
		{
			get
			{
				if (_AssetHeader == null)
				{
					UpdateAssetHeader(false);
				}
				return _AssetHeader.RelocationDataSize;
			}
		}

		public int ImportsFileSize
		{
			get
			{
				if (_AssetHeader == null)
				{
					UpdateAssetHeader(false);
				}
				return _AssetHeader.ImportsDataSize;
			}
		}

		public long FileSize
		{
			get
			{
				return (long)AssetHeaderSize + InstanceFileSize + RelocationFileSize + ImportsFileSize;
			}
		}

		public string AssetFileName
		{
			get
			{
				return _AssetFileName;
			}
		}

		public string AssetOutputDirectory
		{
			get
			{
				return _AssetOutputDirectory;
			}
		}

		public string CustomDataOutputDirectory
		{
			get
			{
				return _CustomDataOutputDirectory;
			}
		}

		private void UpdateMemoryAvailability(bool forceUpdate)
		{
			if (_MemoryAvailability != Availability.Invalid && !forceUpdate)
			{
				return;
			}
			if (_Buffer != null && _Buffer.InstanceData != null && _Buffer.RelocationData != null && _Buffer.ImportsData != null)
			{
				_MemoryAvailability = Availability.Present;
			}
			else
			{
				_MemoryAvailability = Availability.Missing;
			}

		}

		private void UpdateCacheAvailability(bool forceUpdate)
		{
			if (_CacheAvailability != Availability.Invalid && !forceUpdate)
			{
				return;
			}
			if (string.IsNullOrEmpty(_CacheDirectory))
			{
				_CacheAvailability = Availability.Missing;
				return;
			}
			string assetPath = Path.Combine(_CacheDirectory, _AssetFileName);
			string customDataPath = Path.Combine(_CacheDirectory, _CustomDataFileName);
			if (File.Exists(assetPath) && (!_Instance.HasCustomData || HasContent(customDataPath)) && ValidateCachedAsset(assetPath))
			{
				_CacheAvailability = Availability.Present;
			}
			else
			{
				_CacheAvailability = Availability.Missing;
			}
		}

		// A build that was cut off can leave an empty file.
		private static bool HasContent(string path)
		{
			FileInfo file = new FileInfo(path);
			return file.Exists && file.Length > 0;
		}

		// Deletes a damaged file from the cache so that the asset is compiled and cached again.
		private bool ValidateCachedAsset(string assetPath)
		{
			try
			{
				using (FileStream input = File.OpenRead(assetPath))
				{
					if (input.Length >= AssetHeaderSize)
					{
						AssetHeader header = new AssetHeader();
						header.LoadFromStream(input, Settings.Current.BigEndian);
						if (header.IsValidFileLength(input.Length) && header.TypeId == _Instance.Handle.TypeId && header.InstanceId == _Instance.Handle.InstanceId &&
							header.TypeHash == _Instance.Handle.TypeHash && header.InstanceHash == _Instance.Handle.InstanceHash)
						{
							return true;
						}
					}
				}
				_Tracer.TraceWarning("Cached asset file '{0}' is damaged. Compiling it again.", assetPath);
				File.Delete(assetPath);
				return false;
			}
			catch (IOException)
			{
				// Another build is using the file. Copying it is tried several times.
				return true;
			}
			catch (UnauthorizedAccessException)
			{
				return false;
			}
		}

		private void UpdateOutputAvailability(bool forceUpdate)
		{
			if (_OutputAvailability != Availability.Invalid && !forceUpdate)
			{
				return;
			}
			if (_Parent.GetLastFileSize(_AssetFileName) >= AssetHeaderSize && (_Parent.GetLastFileSize(_CustomDataFileName) > 0 || !_Instance.HasCustomData))
			{
				_OutputAvailability = Availability.Present;
			}
			else
			{
				_OutputAvailability = Availability.Missing;
			}

		}

		private void UpdateLocalAvailability(bool forceUpdate)
		{
			if (_LocalAvailability != Availability.Invalid && !forceUpdate)
			{
				return;
			}
			_LastLocationInfo = _Parent.DocumentProcessor.GetLastWrittenAsset(FileBase);
			if (_LastLocationInfo != null)
			{
				_LocalAvailability = Availability.Present;
			}
			else
			{
				_LocalAvailability = Availability.Missing;
			}

		}

		private void UpdateBasePatchStreamAvailability(bool forceUpdate)
		{
			if (_BasePatchStreamAvailability != Availability.Invalid && !forceUpdate)
			{
				return;
			}
			if (_Parent.BasePatchStreamAssets != null && _Parent.BasePatchStreamAssets.TryGetValue(FileBase, out _AssetHeader))
			{
				_BasePatchStreamAvailability = Availability.Present;
			}
			else
			{
				_BasePatchStreamAvailability = Availability.Missing;
			}

		}

		public AssetLocation GetLocation(AssetLocation locationFilter, AssetLocationOption options)
		{
			AssetLocation result = AssetLocation.None;
			bool forceUpdate = (options & AssetLocationOption.ForceUpdate) != 0;
			bool returnFirst = (options & AssetLocationOption.ReturnAll) == 0;
			if ((locationFilter & AssetLocation.BasePatchStream) != AssetLocation.None)
			{
				UpdateBasePatchStreamAvailability(forceUpdate);
				if (_BasePatchStreamAvailability == Availability.Present)
				{
					if (returnFirst)
					{
						return AssetLocation.BasePatchStream;
					}
					result |= AssetLocation.BasePatchStream;
				}
			}
			if ((locationFilter & AssetLocation.Output) != AssetLocation.None)
			{
				UpdateOutputAvailability(forceUpdate);
				if (_OutputAvailability == Availability.Present)
				{
					if (returnFirst)
					{
						return AssetLocation.Output;
					}
					result |= AssetLocation.Output;
				}
			}
			if ((locationFilter & AssetLocation.Memory) != AssetLocation.None)
			{
				UpdateMemoryAvailability(forceUpdate);
				if (_MemoryAvailability == Availability.Present)
				{
					if (returnFirst)
					{
						return AssetLocation.Memory;
					}
					result |= AssetLocation.Memory;
				}
			}
			if ((locationFilter & AssetLocation.Local) != AssetLocation.None)
			{
				UpdateLocalAvailability(forceUpdate);
				if (_LocalAvailability == Availability.Present)
				{
					if (returnFirst)
					{
						return AssetLocation.Local;
					}
					result |= AssetLocation.Local;
				}
			}
			if ((locationFilter & AssetLocation.Cache) != AssetLocation.None)
			{
				UpdateCacheAvailability(forceUpdate);
				if (_CacheAvailability == Availability.Present)
				{
					if (returnFirst)
					{
						return AssetLocation.Cache;
					}
					result |= AssetLocation.Cache;
				}
			}
			return result;
		}

		private const int AssetHeaderSize = 32;

		private void UpdateAssetHeader(bool forceUpdate)
		{
			if (_AssetHeader != null && !forceUpdate)
			{
				return;
			}
			if (GetLocation(AssetLocation.Memory, AssetLocationOption.None) == AssetLocation.None)
			{
				_AssetHeader = null;
				return;
			}
			_AssetHeader = new AssetHeader();
			_AssetHeader.ImportsDataSize = _Buffer.ImportsData.Length;
			_AssetHeader.InstanceDataSize = _Buffer.InstanceData.Length;
			_AssetHeader.RelocationDataSize = _Buffer.RelocationData.Length;
			_AssetHeader.TypeId = Instance.Handle.TypeId;
			_AssetHeader.TypeHash = Instance.Handle.TypeHash;
			_AssetHeader.InstanceHash = Instance.Handle.InstanceHash;
			_AssetHeader.InstanceId = Instance.Handle.InstanceId;
		}

		// Reads the header of the file in the output directory. A damaged one is deleted, so that the asset is made again.
		private void ReadOutputHeader()
		{
			string outputPath = Path.Combine(_AssetOutputDirectory, _AssetFileName);
			long fileLength;
			using (FileStream outputStream = File.OpenRead(outputPath))
			{
				fileLength = outputStream.Length;
				_AssetHeader = new AssetHeader();
				_AssetHeader.LoadFromStream(outputStream, Settings.Current.BigEndian);
			}
			if (!_AssetHeader.IsValidFileLength(fileLength))
			{
				_Tracer.TraceWarning("Asset file '{0}' is damaged. Making it again.", outputPath);
				File.Delete(outputPath);
				_AssetHeader = null;
				_OutputAvailability = Availability.Missing;
			}
		}

		private bool UpdateAssetHeaderFromOldInstance(OutputAsset oldInstance, bool isOutput)
		{
			if (_AssetHeader != null)
			{
				return true;
			}
			bool suspicious = oldInstance.InstanceFileSize == 0 && oldInstance.RelocationFileSize == 0 && oldInstance.ImportsFileSize == 0;
			if (isOutput)
			{
				long expectedLength = (long)AssetHeaderSize + oldInstance.InstanceFileSize + oldInstance.RelocationFileSize + oldInstance.ImportsFileSize;
				suspicious |= _Parent.GetLastFileSize(_AssetFileName) != expectedLength;
			}
			if (suspicious)
			{
				return false;
			}
			_AssetHeader = new AssetHeader();
			_AssetHeader.ImportsDataSize = oldInstance.ImportsFileSize;
			_AssetHeader.InstanceDataSize = oldInstance.InstanceFileSize;
			_AssetHeader.RelocationDataSize = oldInstance.RelocationFileSize;
			_AssetHeader.TypeHash = oldInstance.Handle.TypeHash;
			_AssetHeader.TypeId = oldInstance.Handle.TypeId;
			_AssetHeader.InstanceId = oldInstance.Handle.InstanceId;
			_AssetHeader.InstanceHash = oldInstance.Handle.InstanceHash;
			return true;
		}

		public BinaryAsset(OutputManager parent, OutputAsset oldInstance, InstanceDeclaration instance)
		{
			_Parent = parent;
			_Instance = instance;
			_CustomDataOutputDirectory = Path.Combine(_Parent.OutputDirectory, "cdata");
			_AssetOutputDirectory = Path.Combine(_Parent.IntermediateOutputDirectory, "assets");
			_CustomDataFileName = FileBase + ".cdata";
			_AssetFileName = FileBase + ".asset";
			if (!string.IsNullOrEmpty(_Parent.TargetPlatformCacheRoot))
			{
				ExtendedTypeInformation typeInfo = _Parent.DocumentProcessor.Plugins.GetExtendedTypeInformation(instance.Handle.TypeId);
				if (typeInfo.UseBuildCache)
				{
					_CacheDirectory = Path.Combine(_Parent.TargetPlatformCacheRoot, string.Format("{0}\\{1:x8}\\{2:x2}", instance.Handle.TypeName, instance.Handle.TypeHash, (byte)(instance.Handle.InstanceHash >> 24)));
				}
			}
			AssetLocation location = GetLocation(AssetLocation.All, AssetLocationOption.None);
			bool isOutput = location == AssetLocation.Output;
			if (location != AssetLocation.None && (oldInstance == null || !UpdateAssetHeaderFromOldInstance(oldInstance, isOutput)) && isOutput)
			{
				ReadOutputHeader();
			}
		}

		public AssetLocation Commit()
		{
			AssetLocation location = GetLocation(AssetLocation.All, AssetLocationOption.None);
			switch (location)
			{
			case AssetLocation.Output:
				break;
			case AssetLocation.Memory:
				CommitFromMemory();
				break;
			case AssetLocation.Local:
				CommitFromLocal();
				break;
			case AssetLocation.Cache:
				CommitFromCache();
				break;
			case AssetLocation.BasePatchStream:
				break;
			default:
				throw new BinaryAssetBuilderException(ErrorCode.DependencyCacheFailure, "Attempted to commit non-existing asset {0}", _Instance);
			}
			if (_OutputAvailability == Availability.Missing)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Failure to commit asset {0}", _Instance);
			}
			if (Settings.Current.AlwaysTouchCache && location != AssetLocation.Memory && location != AssetLocation.Cache)
			{
				TouchCache(_Instance.HasCustomData);
			}
			return location;
		}

		// The data of an asset file, or null if it is not this asset's.
		private byte[] ReadAsset(string path, out AssetHeader header)
		{
			byte[] data = File.ReadAllBytes(path);
			header = null;
			if (data.Length >= AssetHeaderSize)
			{
				header = new AssetHeader();
				header.LoadFromBuffer(data, Settings.Current.BigEndian);
				if (header.InstanceId == Instance.Handle.InstanceId && header.TypeId == Instance.Handle.TypeId && header.InstanceHash == Instance.Handle.InstanceHash &&
					header.TypeHash == Instance.Handle.TypeHash && header.IsValidFileLength(data.Length))
				{
					return data;
				}
			}
			return null;
		}

		private bool CopyAsset(string sourceAssetPath, string sourceCustomDataPath, string errorMessage, Action afterwards)
		{
			string assetPath = Path.Combine(_AssetOutputDirectory, _AssetFileName);
			string customDataPath = Path.Combine(_CustomDataOutputDirectory, _CustomDataFileName);
			byte[] data = null;
			try
			{
				data = ReadAsset(sourceAssetPath, out _AssetHeader);
				if (data != null && Instance.HasCustomData)
				{
					if (!Directory.Exists(_CustomDataOutputDirectory))
					{
						Directory.CreateDirectory(_CustomDataOutputDirectory);
					}
					File.Copy(sourceCustomDataPath, customDataPath, true);
				}
			}
			catch (Exception)
			{
				data = null;
			}
			if (data == null)
			{
				_AssetHeader = null;
				try
				{
					File.Delete(assetPath);
					File.Delete(customDataPath);
				}
				catch (Exception)
				{
				}
				return false;
			}
			// The asset comes last, so that it never stands beside half of its custom data.
			_Parent.WriteAsset(assetPath, new byte[][] { data }, errorMessage, afterwards);
			_OutputAvailability = Availability.Present;
			return true;
		}

		private void CommitFromLocal()
		{
			UpdateLocalAvailability(false);
			if (_LocalAvailability == Availability.Missing)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Failure to commit asset {0} from last output", _Instance);
			}
			string sourceAssetPath = Path.Combine(_LastLocationInfo.AssetOutputDirectory, _AssetFileName);
			string sourceCustomDataPath = Path.Combine(_LastLocationInfo.CustomDataOutputDirectory, _CustomDataFileName);
			_Parent.DocumentProcessor.AssetWriter.Finish();
			if (CopyAsset(sourceAssetPath, sourceCustomDataPath, string.Format("Failure to commit asset {0} from previous output", _Instance), null))
			{
				_Tracer.Message("{0} copied from previous output: {1}", DocumentProcessor.CurrentDocument, Instance);
				return;
			}
			throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Failure to commit asset {0} from previous output", _Instance);
		}

		private void CommitFromCache()
		{
			UpdateCacheAvailability(false);
			if (_CacheAvailability == Availability.Missing)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Asset not available. Failure to commit asset {0} from network", _Instance);
			}
			string cachedAssetPath = Path.Combine(_CacheDirectory, _AssetFileName);
			string cachedCustomDataPath = Path.Combine(_CacheDirectory, _CustomDataFileName);
			bool hasCustomData = _Instance.HasCustomData;
			bool copied = false;
			int attempt = 0;
			do
			{
				if (CopyAsset(cachedAssetPath, cachedCustomDataPath, string.Format("Failure to commit asset {0} from network", _Instance), delegate { TouchCache(hasCustomData); }))
				{
					_Tracer.Message("{0} copied from cache: {1}", DocumentProcessor.CurrentDocument, Instance);
					copied = true;
					break;
				}
				_Tracer.Message("{0} in use, re-attempting grab: {1}", DocumentProcessor.CurrentDocument, Instance);
				Thread.Sleep(500);
				attempt++;
			}
			while (attempt < 20);
			if (!copied)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Asset copy failed. Failure to commit asset {0} from network ({1}, {2})", _Instance, cachedAssetPath, cachedCustomDataPath);
			}
		}

		private void CommitFromMemory()
		{
			UpdateMemoryAvailability(false);
			if (_MemoryAvailability == Availability.Missing)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Failure to commit asset {0} from memory", _Instance);
			}
			if (_Instance.HasCustomData && !File.Exists(Path.Combine(_CustomDataOutputDirectory, _CustomDataFileName)))
			{
				_OutputAvailability = Availability.Missing;
				return;
			}
			UpdateAssetHeader(true);
			MemoryStream header = new MemoryStream();
			_AssetHeader.SaveToStream(header, Settings.Current.BigEndian);
			byte[][] data = new byte[][] { header.ToArray(), _Buffer.InstanceData, _Buffer.RelocationData, _Buffer.ImportsData };
			Action copyToCache = null;
			if (!string.IsNullOrEmpty(_CacheDirectory))
			{
				_Tracer.Message("{0} Submitting to cache {1}", DocumentProcessor.CurrentDocument, Instance);
				bool hasCustomData = _Instance.HasCustomData;
				copyToCache = delegate { CopyToCache(hasCustomData); };
			}
			_Parent.WriteAsset(Path.Combine(_AssetOutputDirectory, _AssetFileName), data, string.Format("Failure to commit asset {0} from memory", _Instance), copyToCache);
			_OutputAvailability = Availability.Present;
			_Buffer = null;
			_MemoryAvailability = Availability.Missing;
		}

		private static void TouchFile(string path)
		{
			FileInfo file = new FileInfo(path);
			if (file.Exists)
			{
				file.CreationTime = file.LastWriteTime = file.LastAccessTime = DateTime.Now;
			}
		}

		private void TouchCache(bool hasCustomData)
		{
			if (string.IsNullOrEmpty(_CacheDirectory))
			{
				return;
			}
			try
			{
				TouchFile(Path.Combine(_CacheDirectory, _AssetFileName));
				if (hasCustomData)
				{
					TouchFile(Path.Combine(_CacheDirectory, _CustomDataFileName));
				}
			}
			catch (Exception)
			{
			}
		}

		// The file gets its name in the cache only once it is complete.
		private static void CopyFileToCache(string sourcePath, string cachePath)
		{
			string tempPath = string.Format("{0}.{1}.{2}.tmp", cachePath, Environment.ProcessId, Environment.CurrentManagedThreadId);
			File.Copy(sourcePath, tempPath, true);
			try
			{
				File.Move(tempPath, cachePath, true);
			}
			catch (Exception e) when (e is IOException || e is UnauthorizedAccessException)
			{
				File.Delete(tempPath);
				if (!File.Exists(cachePath))
				{
					throw;
				}
			}
		}

		private void CopyToCache(bool hasCustomData)
		{
			try
			{
				Directory.CreateDirectory(_CacheDirectory);
				CopyFileToCache(Path.Combine(_AssetOutputDirectory, _AssetFileName), Path.Combine(_CacheDirectory, _AssetFileName));
				if (hasCustomData)
				{
					CopyFileToCache(Path.Combine(_CustomDataOutputDirectory, _CustomDataFileName), Path.Combine(_CacheDirectory, _CustomDataFileName));
				}
			}
			catch (Exception)
			{
				_Parent.DocumentProcessor.AssetWriter.AddMessage(string.Format("Failed to copy asset {0} to network", _Instance));
			}
		}
	}
}
