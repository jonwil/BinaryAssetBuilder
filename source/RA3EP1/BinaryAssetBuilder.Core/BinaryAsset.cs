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

		private static byte[] _CopyBuffer = new byte[1048576];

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
			if (File.Exists(assetPath) && (!_Instance.HasCustomData || File.Exists(customDataPath)) && ValidateCachedAsset(assetPath))
			{
				_CacheAvailability = Availability.Present;
			}
			else
			{
				_CacheAvailability = Availability.Missing;
			}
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
			string assetPath = Path.Combine(_AssetOutputDirectory, _AssetFileName);
			string customDataPath = Path.Combine(_CustomDataOutputDirectory, _CustomDataFileName);
			FileInfo asset = new FileInfo(assetPath);
			if (asset.Exists && asset.Length >= AssetHeaderSize && (File.Exists(customDataPath) || !_Instance.HasCustomData))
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
			AssetLocation location = GetLocation(AssetLocation.Memory | AssetLocation.Output, AssetLocationOption.ReturnAll);
			if (location == AssetLocation.None)
			{
				_AssetHeader = null;
			}
			else if ((location & AssetLocation.Memory) != AssetLocation.None)
			{
				_AssetHeader = new AssetHeader();
				_AssetHeader.ImportsDataSize = _Buffer.ImportsData.Length;
				_AssetHeader.InstanceDataSize = _Buffer.InstanceData.Length;
				_AssetHeader.RelocationDataSize = _Buffer.RelocationData.Length;
				_AssetHeader.TypeId = Instance.Handle.TypeId;
				_AssetHeader.TypeHash = Instance.Handle.TypeHash;
				_AssetHeader.InstanceHash = Instance.Handle.InstanceHash;
				_AssetHeader.InstanceId = Instance.Handle.InstanceId;
			}
			else if ((location & AssetLocation.Output) != AssetLocation.None)
			{
				long fileLength = 0;
				string outputPath = Path.Combine(_AssetOutputDirectory, _AssetFileName);
				using (FileStream outputStream = File.OpenRead(outputPath))
				{
					_AssetHeader = new AssetHeader();
					fileLength = outputStream.Length;
					if (fileLength >= AssetHeaderSize)
					{
						_AssetHeader.LoadFromStream(outputStream, Settings.Current.BigEndian);
					}
				}
				if (!_AssetHeader.IsValidFileLength(fileLength))
				{
					_Tracer.TraceError("Invalid asset file detected. Deleting {0}.", outputPath);
					File.Delete(outputPath);
					location = GetLocation(AssetLocation.Cache, AssetLocationOption.None);
					if ((location & AssetLocation.Cache) != AssetLocation.None)
					{
						_Tracer.TraceInfo("Checking build cache copy of asset.");
						string cachePath = Path.Combine(_CacheDirectory, _AssetFileName);
						using (FileStream cacheStream = File.OpenRead(cachePath))
						{
							_AssetHeader = new AssetHeader();
							fileLength = cacheStream.Length;
							if (fileLength >= AssetHeaderSize)
							{
								_AssetHeader.LoadFromStream(cacheStream, Settings.Current.BigEndian);
							}
						}
						if (!_AssetHeader.IsValidFileLength(fileLength))
						{
							_Tracer.TraceError("Invalid cached asset file detected. Deleting {0}.", cachePath);
							File.Delete(cachePath);
							throw new BinaryAssetBuilderException(ErrorCode.UnexpectedSize, "Can't recover from last error. Please restart to rebuild asset.");
						}
						CommitFromCache();
					}
					else
					{
						throw new BinaryAssetBuilderException(ErrorCode.UnexpectedSize, "Can't recover from last error. Please restart to rebuild asset.");
					}
				}
			}
			else
			{
				_AssetHeader = null;
			}
		}

		private void UpdateAssetHeaderFromOldInstance(OutputAsset oldInstance)
		{
			if (_AssetHeader != null)
			{
				return;
			}
			AssetLocation location = GetLocation(AssetLocation.All, AssetLocationOption.None);
			if (location == AssetLocation.None)
			{
				return;
			}
			bool suspicious = oldInstance.InstanceFileSize == 0 && oldInstance.RelocationFileSize == 0 && oldInstance.ImportsFileSize == 0;
			if (location == AssetLocation.Output)
			{
				long expectedLength = (long)AssetHeaderSize + oldInstance.InstanceFileSize + oldInstance.RelocationFileSize + oldInstance.ImportsFileSize;
				suspicious |= new FileInfo(Path.Combine(_AssetOutputDirectory, _AssetFileName)).Length != expectedLength;
			}
			if (suspicious)
			{
				_Tracer.TraceWarning("Suspicious file sizes for {0}. Reloading info from disk.", _Instance);
				UpdateAssetHeader(true);
			}
			else
			{
				_AssetHeader = new AssetHeader();
				_AssetHeader.ImportsDataSize = oldInstance.ImportsFileSize;
				_AssetHeader.InstanceDataSize = oldInstance.InstanceFileSize;
				_AssetHeader.RelocationDataSize = oldInstance.RelocationFileSize;
				_AssetHeader.TypeHash = oldInstance.Handle.TypeHash;
				_AssetHeader.TypeId = oldInstance.Handle.TypeId;
				_AssetHeader.InstanceId = oldInstance.Handle.InstanceId;
				_AssetHeader.InstanceHash = oldInstance.Handle.InstanceHash;
			}
		}

		public BinaryAsset(OutputManager parent, OutputAsset oldInstance, InstanceDeclaration instance)
		{
			_Parent = parent;
			if (Settings.Current.OldOutputFormat)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Old Output Format no longer supported");
			}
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
			if (oldInstance != null && location != AssetLocation.None)
			{
				UpdateAssetHeaderFromOldInstance(oldInstance);
			}
		}

		public AssetLocation Commit()
		{
			AssetLocation location = GetLocation(AssetLocation.All, AssetLocationOption.None);
			switch (location)
			{
			case AssetLocation.Output:
				UpdateAssetHeader(false);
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
			if (location != AssetLocation.BasePatchStream)
			{
				UpdateOutputAvailability(true);
			}
			if (_OutputAvailability == Availability.Missing)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Failure to commit asset {0}", _Instance);
			}
			if (location == AssetLocation.Memory)
			{
				CopyToCache();
			}
			else if (location == AssetLocation.Cache || Settings.Current.AlwaysTouchCache)
			{
				TouchCache();
			}
			return location;
		}

		private bool CopyAsset(string sourceAssetPath, string sourceCustomDataPath)
		{
			string assetPath = Path.Combine(_AssetOutputDirectory, _AssetFileName);
			string tempPath = assetPath + ".tmp";
			string customDataPath = Path.Combine(_CustomDataOutputDirectory, _CustomDataFileName);
			_AssetHeader = null;
			try
			{
				if (!Directory.Exists(_AssetOutputDirectory))
				{
					Directory.CreateDirectory(_AssetOutputDirectory);
				}
				File.Delete(assetPath);
				lock (_CopyBuffer)
				{
					using (FileStream input = File.OpenRead(sourceAssetPath))
					{
						using (FileStream output = File.Open(tempPath, FileMode.Create, FileAccess.Write))
						{
							long remaining = input.Length;
							while (remaining > 0)
							{
								int bytesRead = input.Read(_CopyBuffer, 0, _CopyBuffer.Length);
								if (bytesRead == 0 || (_AssetHeader == null && bytesRead < AssetHeaderSize))
								{
									throw new Exception();
								}
								if (_AssetHeader == null)
								{
									_AssetHeader = new AssetHeader();
									_AssetHeader.LoadFromBuffer(_CopyBuffer, Settings.Current.BigEndian);
									if (_AssetHeader.InstanceId != Instance.Handle.InstanceId || _AssetHeader.TypeId != Instance.Handle.TypeId || _AssetHeader.InstanceHash != Instance.Handle.InstanceHash || _AssetHeader.TypeHash != Instance.Handle.TypeHash || !_AssetHeader.IsValidFileLength(input.Length))
									{
										throw new Exception();
									}
								}
								output.Write(_CopyBuffer, 0, bytesRead);
								remaining -= bytesRead;
							}
							output.Flush();
						}
					}
				}
				if (Instance.HasCustomData)
				{
					if (!Directory.Exists(_CustomDataOutputDirectory))
					{
						Directory.CreateDirectory(_CustomDataOutputDirectory);
					}
					File.Copy(sourceCustomDataPath, customDataPath, true);
				}
				// The asset gets its name last, so that it never stands beside half of its custom data.
				File.Move(tempPath, assetPath);
			}
			catch (Exception)
			{
				if (File.Exists(assetPath))
				{
					File.Delete(assetPath);
				}
				if (File.Exists(customDataPath))
				{
					File.Delete(customDataPath);
				}
				return false;
			}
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
			if (CopyAsset(sourceAssetPath, sourceCustomDataPath))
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
			bool copied = false;
			int attempt = 0;
			do
			{
				try
				{
					if (CopyAsset(cachedAssetPath, cachedCustomDataPath))
					{
						_Tracer.Message("{0} copied from cache: {1}", DocumentProcessor.CurrentDocument, Instance);
						copied = true;
						break;
					}
				}
				catch (Exception e)
				{
					_Tracer.Message("{0} in use ({1}), re-attempting grab: {2}", DocumentProcessor.CurrentDocument, e.Message, Instance);
					copied = false;
				}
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
			if (!Directory.Exists(_AssetOutputDirectory))
			{
				Directory.CreateDirectory(_AssetOutputDirectory);
			}
			try
			{
				string assetPath = Path.Combine(_AssetOutputDirectory, _AssetFileName);
				string tempPath = assetPath + ".tmp";
				using (FileStream output = File.Open(tempPath, FileMode.Create, FileAccess.Write))
				{
					_AssetHeader = new AssetHeader();
					_AssetHeader.ImportsDataSize = _Buffer.ImportsData.Length;
					_AssetHeader.InstanceDataSize = _Buffer.InstanceData.Length;
					_AssetHeader.RelocationDataSize = _Buffer.RelocationData.Length;
					_AssetHeader.TypeId = Instance.Handle.TypeId;
					_AssetHeader.TypeHash = Instance.Handle.TypeHash;
					_AssetHeader.InstanceHash = Instance.Handle.InstanceHash;
					_AssetHeader.InstanceId = Instance.Handle.InstanceId;
					_AssetHeader.SaveToStream(output, Settings.Current.BigEndian);
					output.Write(_Buffer.InstanceData, 0, _Buffer.InstanceData.Length);
					output.Write(_Buffer.RelocationData, 0, _Buffer.RelocationData.Length);
					output.Write(_Buffer.ImportsData, 0, _Buffer.ImportsData.Length);
					output.Flush();
				}
				if (File.Exists(assetPath))
				{
					File.Delete(assetPath);
				}
				File.Move(tempPath, assetPath);
				_Buffer = null;
				_MemoryAvailability = Availability.Missing;
			}
			catch (Exception innerException)
			{
				throw new BinaryAssetBuilderException(innerException, ErrorCode.InternalError, "Failure to commit asset {0} from memory", _Instance);
			}
		}

		private void ValidateAssetCopies()
		{
		}

		private void TouchCache()
		{
			if (string.IsNullOrEmpty(_CacheDirectory) && !Directory.Exists(_CacheDirectory))
			{
				return;
			}
			try
			{
				FileInfo file = new FileInfo(Path.Combine(_CacheDirectory, _AssetFileName));
				if (file.Exists)
				{
					file.CreationTime = file.LastWriteTime = file.LastAccessTime = DateTime.Now;
				}
				if (!Instance.HasCustomData)
				{
					return;
				}
				file = new FileInfo(Path.Combine(_CacheDirectory, _CustomDataFileName));
				if (file.Exists)
				{
					file.CreationTime = file.LastWriteTime = file.LastAccessTime = DateTime.Now;
				}
			}
			catch (Exception)
			{
			}
		}

		// The file gets its name in the cache only once it is complete.
		private static void CopyFileToCache(string sourcePath, string cachePath)
		{
			string tempPath = string.Format("{0}.{1}.tmp", cachePath, System.Diagnostics.Process.GetCurrentProcess().Id);
			File.Copy(sourcePath, tempPath, true);
			try
			{
				File.Move(tempPath, cachePath);
			}
			catch (IOException)
			{
				File.Delete(tempPath);
				if (!File.Exists(cachePath))
				{
					throw;
				}
			}
		}

		private void CopyToCache()
		{
			if (string.IsNullOrEmpty(_CacheDirectory))
			{
				return;
			}
			AssetLocation location = GetLocation(AssetLocation.Output, AssetLocationOption.None);
			if (location == AssetLocation.None)
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Failure to copy asset {0} to network", _Instance);
			}
			_Tracer.Message("{0} Submitting to cache {1}", DocumentProcessor.CurrentDocument, Instance);
			try
			{
				if (!Directory.Exists(_CacheDirectory))
				{
					Directory.CreateDirectory(_CacheDirectory);
				}
				string cachePath = Path.Combine(_CacheDirectory, _AssetFileName);
				FileInfo file = new FileInfo(cachePath);
				if (!file.Exists)
				{
					CopyFileToCache(Path.Combine(_AssetOutputDirectory, _AssetFileName), cachePath);
				}
				else
				{
					file.CreationTime = file.LastWriteTime = file.LastAccessTime = DateTime.Now;
				}
				if (!Instance.HasCustomData)
				{
					return;
				}
				cachePath = Path.Combine(_CacheDirectory, _CustomDataFileName);
				file = new FileInfo(cachePath);
				if (!file.Exists)
				{
					CopyFileToCache(Path.Combine(_CustomDataOutputDirectory, _CustomDataFileName), cachePath);
				}
				else
				{
					file.CreationTime = file.LastWriteTime = file.LastAccessTime = DateTime.Now;
				}
			}
			catch (Exception)
			{
				_Tracer.Message("Failed to copy asset {0} to network", _Instance);
			}
		}
	}
}
