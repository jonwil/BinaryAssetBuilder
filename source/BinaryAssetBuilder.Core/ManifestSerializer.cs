using System;
using System.Collections.Generic;
using System.IO;
using System.Threading.Tasks;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	public class OutputManager
	{
		private const int LinkedBufferSize = 65536;

		// How far LinkStream reads ahead.
		private const int MaximumReadCount = 32;

		private const int MaximumReadSize = 0x2000000;

		private static Tracer _Tracer = Tracer.GetTracer("Output Manager", "Provides manifest serialization functionality");

		private IDictionary<string, OutputAsset> _OldOutputInstances = new Dictionary<string, OutputAsset>();

		private IDictionary<string, BinaryAsset> _Assets = new Dictionary<string, BinaryAsset>();

		private int _AssetFileCount;

		private int _CustomDataFileCount;

		private string _OutputDirectory;

		private string _IntermediateOutputDirectory;

		private string _AssetDirectory;

		private string _CustomDataDirectory;

		private TargetPlatform _Platform;

		private bool _IsLinked;

		private bool _ValidOldOutputInstances;

		private string _TargetPlatformCacheRoot;

		private string _ManifestFile;

		private string _OldManifestFile;

		private string _CommittedManifestFile;

		private string _VersionFile;

		private DocumentProcessor _DocumentProcessor;

		private string _BasePatchStreamRelativePath = "";

		private string _BasePatchStream;

		private IDictionary<string, AssetHeader> _BasePatchStreamAssets;

		private Manifest _BasePatchStreamManifest;

		private bool _HasOldManifest;

		private bool _ManifestIsCurrent;

		// An empty file that lies with the assets and has the hash of the schemas they were made with in its name. The default
		// values of attributes are in the schemas, but not in the hash of an asset.
		private readonly string _SchemaMarkFile;

		private readonly bool _HasSchemaMark;

		private static InstanceHandle breakHandle = new InstanceHandle(568797146, 2920827972);

		private bool _AssetDirectoryExists;

		// The asset and custom data files of the last build and their sizes.
		private IDictionary<string, long> _LastFileSizes = new Dictionary<string, long>(StringComparer.OrdinalIgnoreCase);

		public IDictionary<string, BinaryAsset> Assets
		{
			get
			{
				return _Assets;
			}
		}

		public DocumentProcessor DocumentProcessor
		{
			get
			{
				return _DocumentProcessor;
			}
		}

		public string IntermediateOutputDirectory
		{
			get
			{
				return _IntermediateOutputDirectory;
			}
		}

		public string OutputDirectory
		{
			get
			{
				return _OutputDirectory;
			}
		}

		public string TargetPlatformCacheRoot
		{
			get
			{
				// Default values are not in the hash of an asset, so other schemas need a folder of their own.
				if (_TargetPlatformCacheRoot == null && Settings.Current.BuildCache)
				{
					_TargetPlatformCacheRoot = Path.Combine(Settings.Current.BuildCacheDirectory, _Platform.ToString(), _DocumentProcessor.SchemaSet.Hash.ToString("x8"));
				}
				return _TargetPlatformCacheRoot;
			}
		}

		public IDictionary<string, AssetHeader> BasePatchStreamAssets
		{
			get
			{
				return _BasePatchStreamAssets;
			}
		}

		public Manifest BasePatchStreamManifest
		{
			get
			{
				return _BasePatchStreamManifest;
			}
		}

		public string BasePatchStream
		{
			get
			{
				return _BasePatchStream;
			}
		}

		public OutputManager(DocumentProcessor documentProcessor, List<OutputAsset> lastOutputInstances, string outputDirectory, string intermediateOutputDirectory, string basePatchStream, string baseStreamRelativePath, string[] baseStreamSearchPaths)
		{
			_DocumentProcessor = documentProcessor;
			_OutputDirectory = outputDirectory;
			_IntermediateOutputDirectory = intermediateOutputDirectory;
			_Platform = Settings.Current.TargetPlatform;
			_IsLinked = Settings.Current.LinkedStreams;
			_AssetDirectory = Path.Combine(_IntermediateOutputDirectory, "assets");
			_CustomDataDirectory = Path.Combine(_OutputDirectory, "cdata");
			_SchemaMarkFile = Path.Combine(_AssetDirectory, string.Format("00000000.00000000.00000000.{0:x8}.asset", documentProcessor.SchemaSet.Hash));
			_ManifestFile = _OutputDirectory + ".manifest";
			_OldManifestFile = _OutputDirectory + ".old.manifest";
			string customPostfix = Settings.Current.CustomPostfix;
			_VersionFile = (string.IsNullOrEmpty(customPostfix) ? _OutputDirectory : _OutputDirectory.Substring(0, _OutputDirectory.Length - customPostfix.Length)) + ".version";
			if (File.Exists(_OldManifestFile))
			{
				File.Delete(_OldManifestFile);
			}
			if (File.Exists(_ManifestFile))
			{
				try
				{
					File.Move(_ManifestFile, _OldManifestFile);
					_HasOldManifest = true;
				}
				catch (Exception innerException)
				{
					throw new BinaryAssetBuilderException(innerException, ErrorCode.LockedFile, "Unable to delete '{0}'. Make sure no other application is writing to or reading from this file while the data build is running.", _ManifestFile);
				}
			}
			// The manifest has been moved away, so a build after one that stops here links the assets again.
			_HasSchemaMark = File.Exists(_SchemaMarkFile);
			if (!_HasSchemaMark)
			{
				DeleteLastAssets();
			}
			ListLastFiles(_AssetDirectory, "*.asset");
			ListLastFiles(_CustomDataDirectory, "*.cdata");
			if (Directory.Exists(_IntermediateOutputDirectory) && lastOutputInstances != null)
			{
				_ValidOldOutputInstances = true;
				foreach (OutputAsset lastOutputInstance in lastOutputInstances)
				{
					_OldOutputInstances.Add(lastOutputInstance.Handle.FileBase, lastOutputInstance);
				}
			}
			if (basePatchStream != null)
			{
				ProcessBasePatchStream(basePatchStream, baseStreamRelativePath, baseStreamSearchPaths);
			}
		}

		// They were made with other schemas, or nobody knows with which.
		private void DeleteLastAssets()
		{
			DirectoryInfo directory = new DirectoryInfo(_AssetDirectory);
			if (directory.Exists)
			{
				foreach (FileInfo file in GetBuiltFiles(directory, ".asset"))
				{
					DeleteOutput(file.FullName);
				}
			}
		}

		// Asking for each file by itself takes far longer.
		private void ListLastFiles(string path, string pattern)
		{
			DirectoryInfo directory = new DirectoryInfo(path);
			if (directory.Exists)
			{
				foreach (FileInfo file in directory.EnumerateFiles(pattern))
				{
					_LastFileSizes[file.Name] = file.Length;
				}
			}
		}

		// The size of an asset or custom data file of the last build, or -1.
		public long GetLastFileSize(string fileName)
		{
			long size;
			return _LastFileSizes.TryGetValue(fileName, out size) ? size : -1;
		}

		// Where the base of a patch may lie. AssetResolver makes mods and maps patches of the WorldBuilder's stream, one of the game's own.
		public static string[] GetPatchSearchPaths(string[] baseStreamSearchPaths)
		{
			List<string> searchPaths = new List<string>();
			if (baseStreamSearchPaths != null)
			{
				searchPaths.AddRange(baseStreamSearchPaths);
			}
			searchPaths.Add(Settings.Current.OutputDirectory);
			searchPaths.Add(Path.Combine(Settings.Current.OutputDirectory, Game.Current.StreamFolder));
			return searchPaths.ToArray();
		}

		private void ProcessBasePatchStream(string basePatchStream, string baseStreamRelativePath, string[] baseStreamSearchPaths)
		{
			Manifest manifest = new Manifest();
			string[] patchSearchPaths = GetPatchSearchPaths(baseStreamSearchPaths);
			string manifestPath = basePatchStream;
			if (!File.Exists(manifestPath))
			{
				foreach (string searchPath in patchSearchPaths)
				{
					string candidate = Path.Combine(searchPath, basePatchStream);
					if (File.Exists(candidate))
					{
						manifestPath = candidate;
						break;
					}
				}
			}
			if (!File.Exists(manifestPath))
			{
				throw new BinaryAssetBuilderException(ErrorCode.FileNotFound, "Specified manifest could not be found: {0}", manifestPath);
			}
			try
			{
				if (!manifest.Load(manifestPath, patchSearchPaths, false))
				{
					throw new IOException("The file cannot be opened.");
				}
			}
			catch (Exception e)
			{
				throw new BinaryAssetBuilderException(e, ErrorCode.ReferencingError, "Could not load base patch stream {0}", basePatchStream);
			}
			_BasePatchStream = basePatchStream;
			_BasePatchStreamRelativePath = baseStreamRelativePath;
			_BasePatchStreamAssets = new Dictionary<string, AssetHeader>();
			foreach (Asset asset in manifest.Assets)
			{
				AssetHeader header = new AssetHeader();
				header.ImportsDataSize = asset.ImportsDataSize;
				header.InstanceDataSize = asset.InstanceDataSize;
				header.RelocationDataSize = asset.RelocationDataSize;
				header.TypeId = asset.TypeId;
				header.TypeHash = asset.TypeHash;
				header.InstanceHash = asset.InstanceHash;
				header.InstanceId = asset.InstanceId;
				_BasePatchStreamAssets.Add(Path.GetFileName(asset.FileBasePath), header);
			}
			_BasePatchStreamManifest = manifest;
		}

		public BinaryAsset GetBinaryAsset(InstanceDeclaration instance, bool isOutputAsset)
		{
			if (instance.Handle.TypeHash == 0)
			{
				return null;
			}
			string fileBase = instance.Handle.FileBase;
			BinaryAsset asset = null;
			if (!_Assets.TryGetValue(fileBase, out asset))
			{
				OutputAsset oldInstance = null;
				_OldOutputInstances.TryGetValue(fileBase, out oldInstance);
				asset = new BinaryAsset(this, oldInstance, instance);
				_Assets.Add(fileBase, asset);
			}
			else
			{
				asset.Instance = instance;
			}
			if (isOutputAsset && !asset.IsOutputAsset)
			{
				_OldOutputInstances.Remove(asset.FileBase);
				asset.IsOutputAsset = true;
				_AssetFileCount++;
				if (asset.Instance.HasCustomData)
				{
					_CustomDataFileCount++;
				}
			}
			return asset;
		}

		public void WriteAsset(string path, byte[][] data, string errorMessage, Action afterwards)
		{
			if (!_AssetDirectoryExists)
			{
				Directory.CreateDirectory(_AssetDirectory);
				if (!_HasSchemaMark)
				{
					File.WriteAllBytes(_SchemaMarkFile, new byte[0]);
				}
				_AssetDirectoryExists = true;
			}
			_DocumentProcessor.AssetWriter.Write(path, data, errorMessage, afterwards);
		}

		public void CreateVersionFile(AssetDeclarationDocument document, string streamPostfix)
		{
			using (StreamWriter writer = File.CreateText(_VersionFile))
			{
				if (!string.IsNullOrEmpty(streamPostfix))
				{
					writer.Write(streamPostfix);
				}
				else
				{
					writer.Write("  ");
				}
			}
		}

		private static bool FilesAreEqual(string firstPath, string secondPath)
		{
			byte[] first = File.ReadAllBytes(firstPath);
			byte[] second = File.ReadAllBytes(secondPath);
			if (first.Length != second.Length)
			{
				return false;
			}
			for (int i = 0; i < first.Length; i++)
			{
				if (first[i] != second[i])
				{
					return false;
				}
			}
			return true;
		}

		public void CommitManifest(AssetDeclarationDocument document)
		{
			_DocumentProcessor.AssetWriter.Finish();
			uint allTypesHash = _DocumentProcessor.Plugins.DefaultPlugin.GetAllTypesHash();
			string directory = Path.GetDirectoryName(_ManifestFile);
			if (!Directory.Exists(directory))
			{
				Directory.CreateDirectory(directory);
			}
			MemoryStream assetEntries = new MemoryStream();
			uint assetCount = 0;
			uint totalInstanceDataSize = 0;
			uint maxRelocationChunkSize = 0;
			uint maxImportsChunkSize = 0;
			uint maxInstanceChunkSize = 0;
			int lastBasePosition = -1;
			AssetEntry entry = new AssetEntry();
			NameBuffer assetNames = new NameBuffer();
			NameBuffer sourceFileNames = new NameBuffer();
			ReferencedFileBuffer referencedManifests = new ReferencedFileBuffer();
			UInt32Buffer assetReferences = new UInt32Buffer();
			foreach (InstanceDeclaration instance in document.OutputInstances)
			{
				ExtendedTypeInformation typeInfo = _DocumentProcessor.Plugins.GetExtendedTypeInformation(instance.Handle.TypeId);
				BinaryAsset asset = GetBinaryAsset(instance, true);
				assetCount++;
				int referenceOffset = assetReferences.Length;
				foreach (InstanceHandle reference in instance.ValidatedReferencedInstances)
				{
					assetReferences.AddValue(reference.TypeId);
					assetReferences.AddValue(reference.InstanceId);
				}
				totalInstanceDataSize += (uint)asset.InstanceFileSize;
				maxInstanceChunkSize = (uint)Math.Max(asset.InstanceFileSize, maxInstanceChunkSize);
				maxRelocationChunkSize = (uint)Math.Max(asset.RelocationFileSize, maxRelocationChunkSize);
				maxImportsChunkSize = (uint)Math.Max(asset.ImportsFileSize, maxImportsChunkSize);
				entry.TypeId = instance.Handle.TypeId;
				entry.InstanceId = instance.Handle.InstanceId;
				entry.TypeHash = instance.Handle.TypeHash;
				entry.InstanceHash = instance.Handle.InstanceHash;
				entry.AssetReferenceOffset = referenceOffset;
				entry.AssetReferenceCount = instance.ValidatedReferencedInstances.Count;
				entry.NameOffset = assetNames.AddName(instance.Handle.Name);
				entry.SourceFileNameOffset = sourceFileNames.AddName(instance.Document.LogicalSourcePath);
				entry.Tokenized = typeInfo.Tokenized ? 1u : 0u;
				int basePosition = (_BasePatchStreamManifest == null) ? -1 : _BasePatchStreamManifest.GetBaseStreamPosition(entry);
				AssetLocation location = asset.GetLocation(AssetLocation.BasePatchStream, AssetLocationOption.None);
				bool keepOrder = Settings.Current.LinkedStreams && Game.Current.KeepsBaseStreamOrder;
				if (AssetLocation.BasePatchStream == location && lastBasePosition >= basePosition && basePosition >= 0 && keepOrder)
				{
					_Tracer.TraceInfo("Duplicating base stream asset {0} in patch stream due to ordering change.", instance.Handle.FullName);
				}
				if (AssetLocation.BasePatchStream == location && (!keepOrder || lastBasePosition < basePosition && basePosition >= 0))
				{
					entry.InstanceDataSize = 0;
					entry.RelocationDataSize = 0;
					entry.ImportsDataSize = 0;
					lastBasePosition = basePosition;
				}
				else
				{
					entry.InstanceDataSize = asset.InstanceFileSize;
					entry.RelocationDataSize = asset.RelocationFileSize;
					entry.ImportsDataSize = asset.ImportsFileSize;
				}
				entry.SaveToStream(assetEntries, Settings.Current.BigEndian);
			}
			if (_BasePatchStream != null)
			{
				referencedManifests.AddReference(_BasePatchStreamRelativePath + Path.GetFileName(_BasePatchStream), true);
			}
			foreach (InclusionItem inclusion in document.InclusionItems)
			{
				if (inclusion.Type == InclusionType.Reference)
				{
					string referencePath;
					if (inclusion.Document != null)
					{
						referencePath = inclusion.Document.SourcePathFromRoot + ".manifest";
					}
					else
					{
						referencePath = _DocumentProcessor.GetExpectedOutputManifest(inclusion.PhysicalPath);
					}
					if (Path.IsPathRooted(referencePath))
					{
						throw new InvalidOperationException("Reference File Paths must be relative!");
					}
					referencePath = referencePath.ToLowerInvariant();
					referencePath = referencePath.Replace('/', '\\');
					referencedManifests.AddReference(referencePath, false);
				}
			}
			byte[] entryData = assetEntries.GetBuffer();
			string temporaryFile = _ManifestFile + ".tmp";
			using (FileStream manifestStream = new FileStream(temporaryFile, FileMode.Create))
			{
				ManifestHeader header = new ManifestHeader();
				header.StreamChecksum = document.OutputChecksum;
				header.AllTypesHash = allTypesHash;
				header.IsLinked = _IsLinked;
				header.AssetCount = assetCount;
				header.TotalInstanceDataSize = totalInstanceDataSize;
				header.MaxInstanceChunkSize = maxInstanceChunkSize;
				header.MaxRelocationChunkSize = maxRelocationChunkSize;
				header.MaxImportsChunkSize = maxImportsChunkSize;
				header.AssetReferenceBufferSize = (uint)assetReferences.Length;
				header.ReferencedManifestNameBufferSize = (uint)referencedManifests.Length;
				header.AssetNameBufferSize = (uint)assetNames.Length;
				header.SourceFileNameBufferSize = (uint)sourceFileNames.Length;
				header.SaveToStream(manifestStream, Settings.Current.BigEndian);
				manifestStream.Write(entryData, 0, (int)assetEntries.Length);
				assetReferences.SaveToStream(manifestStream, Settings.Current.BigEndian);
				referencedManifests.SaveToStream(manifestStream);
				assetNames.SaveToStream(manifestStream);
				sourceFileNames.SaveToStream(manifestStream);
			}
			assetEntries.Close();
			// The checksum in the header does not cover the referenced and base manifests, so the whole file is compared.
			_ManifestIsCurrent = _HasOldManifest && FilesAreEqual(temporaryFile, _OldManifestFile);
			if (_ManifestIsCurrent && !Settings.Current.ForceManifestCommit)
			{
				File.Delete(temporaryFile);
				_CommittedManifestFile = _OldManifestFile;
				_Tracer.TraceInfo("Old manifest is up to date.");
				return;
			}
			if (_IsLinked)
			{
				// They do not fit the new manifest. If one cannot be deleted, there is no manifest and the next build links again.
				DeleteOutput(_OutputDirectory + ".bin");
				DeleteOutput(_OutputDirectory + ".imp");
				DeleteOutput(_OutputDirectory + ".relo");
			}
			if (_HasOldManifest)
			{
				_Tracer.TraceInfo("Regenerating manifest.");
				File.Delete(_OldManifestFile);
			}
			_CommittedManifestFile = temporaryFile;
		}

		// Comes after everything else. A stream with a manifest is taken as complete, also by a build after an interrupted one.
		public void PublishManifest()
		{
			File.Delete(_ManifestFile);
			File.Move(_CommittedManifestFile, _ManifestFile);
		}

		// The files of the assets in their order. Several are read at a time, ahead of the one that is linked.
		private static IEnumerable<byte[]> ReadAssets(List<BinaryAsset> assets)
		{
			Queue<Task<byte[]>> reads = new Queue<Task<byte[]>>();
			long readSize = 0;
			int next = 0;
			while (next < assets.Count || reads.Count > 0)
			{
				while (next < assets.Count && (reads.Count == 0 || (reads.Count < MaximumReadCount && readSize < MaximumReadSize)))
				{
					BinaryAsset asset = assets[next++];
					readSize += asset.FileSize;
					reads.Enqueue(Task.Run(() => File.ReadAllBytes(Path.Combine(asset.AssetOutputDirectory, asset.AssetFileName))));
				}
				byte[] data = reads.Dequeue().GetAwaiter().GetResult();
				readSize -= data.Length;
				yield return data;
			}
		}

		private static void DeleteOutput(string path)
		{
			try
			{
				File.Delete(path);
			}
			catch (IOException e)
			{
				throw new BinaryAssetBuilderException(e, ErrorCode.LockedFile, "Unable to delete '{0}'. Make sure no other application is writing to or reading from this file while the data build is running.", path);
			}
			catch (UnauthorizedAccessException e)
			{
				throw new BinaryAssetBuilderException(e, ErrorCode.LockedFile, "Unable to delete '{0}'. Make sure no other application is writing to or reading from this file while the data build is running.", path);
			}
		}

		private void MoveLinked(string linkPath, string linkPathExisting, string ext)
		{
			DeleteOutput(linkPathExisting + ext);
			File.Move(linkPath + ext, linkPathExisting + ext);
		}

		private static bool LinkedFileIsCurrent(string path, uint marker, uint checksum, long dataSize)
		{
			if (!File.Exists(path))
			{
				return false;
			}
			using (BinaryReader reader = new BinaryReader(File.OpenRead(path)))
			{
				if (Game.Current.HasLinkedFileMarkers)
				{
					return reader.BaseStream.Length == 8 + dataSize && reader.ReadUInt32() == marker && reader.ReadUInt32() == checksum;
				}
				return reader.BaseStream.Length == 4 + dataSize && reader.ReadUInt32() == checksum;
			}
		}

		private static uint SwapBytes(uint value)
		{
			return ((value & 0xFF) << 24) | ((value & 0xFF00) << 8) | ((value & 0xFF0000) >> 8) | ((value >> 24) & 0xFF);
		}

		public void LinkStream(AssetDeclarationDocument document)
		{
			string linkPath = _OutputDirectory + ".temp";
			string linkPathExisting = _OutputDirectory;
			uint binheader = 0xBABB0000;
			uint impheader = 0xBAB10000;
			uint reloheader = 0xBABE0000;
			uint checksum = document.OutputChecksum;
			if (Settings.Current.BigEndian)
			{
				binheader = SwapBytes(binheader);
				impheader = SwapBytes(impheader);
				reloheader = SwapBytes(reloheader);
				checksum = SwapBytes(checksum);
			}
			// All three files are populated in the same pass. A stale file invalidates the set.
			long instanceSize = 0;
			long importsSize = 0;
			long relocationSize = 0;
			List<BinaryAsset> assets = new List<BinaryAsset>();
			foreach (InstanceDeclaration instance in document.OutputInstances)
			{
				BinaryAsset asset = _Assets[instance.Handle.FileBase];
				if (AssetLocation.BasePatchStream != asset.GetLocation(AssetLocation.BasePatchStream, AssetLocationOption.None))
				{
					instanceSize += asset.InstanceFileSize;
					importsSize += asset.ImportsFileSize;
					relocationSize += asset.RelocationFileSize;
					assets.Add(asset);
				}
			}
			// The manifest says where each asset lies in them, so a changed one needs new files. New schemas can change the assets alone.
			if (_ManifestIsCurrent && (_HasSchemaMark || assets.Count == 0) && LinkedFileIsCurrent(linkPathExisting + ".bin", binheader, checksum, instanceSize) &&
				LinkedFileIsCurrent(linkPathExisting + ".imp", impheader, checksum, importsSize) &&
				LinkedFileIsCurrent(linkPathExisting + ".relo", reloheader, checksum, relocationSize))
			{
				_Tracer.Message("{0} Linked binary data up to date", document.SourcePathFromRoot);
				_Tracer.Message("{0} Linked import data up to date", document.SourcePathFromRoot);
				_Tracer.Message("{0} Linked relocation data up to date", document.SourcePathFromRoot);
				return;
			}

			_Tracer.Message("{0} Linking binary data", document.SourcePathFromRoot);
			_Tracer.Message("{0} Linking import data", document.SourcePathFromRoot);
			_Tracer.Message("{0} Linking relocation data", document.SourcePathFromRoot);
			using (BinaryWriter bin = new BinaryWriter(File.Create(linkPath + ".bin", LinkedBufferSize)))
			using (BinaryWriter imp = new BinaryWriter(File.Create(linkPath + ".imp", LinkedBufferSize)))
			using (BinaryWriter relo = new BinaryWriter(File.Create(linkPath + ".relo", LinkedBufferSize)))
			{
				if (Game.Current.HasLinkedFileMarkers)
				{
					bin.Write(binheader);
					imp.Write(impheader);
					relo.Write(reloheader);
				}
				bin.Write(checksum);
				imp.Write(checksum);
				relo.Write(checksum);
				AssetHeader header = new AssetHeader();
				foreach (byte[] data in ReadAssets(assets))
				{
					header.LoadFromBuffer(data, Settings.Current.BigEndian);
					if (!header.IsValidFileLength(data.Length))
					{
						throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Requested more bytes to read than available.");
					}
					int offset = data.Length - header.InstanceDataSize - header.RelocationDataSize - header.ImportsDataSize;
					bin.Write(data, offset, header.InstanceDataSize);
					offset += header.InstanceDataSize;
					relo.Write(data, offset, header.RelocationDataSize);
					offset += header.RelocationDataSize;
					imp.Write(data, offset, header.ImportsDataSize);
				}
			}
			MoveLinked(linkPath, linkPathExisting, ".bin");
			MoveLinked(linkPath, linkPathExisting, ".imp");
			MoveLinked(linkPath, linkPathExisting, ".relo");
		}

		private FileInfo[] GetBuiltFiles(DirectoryInfo directory, string extension)
		{
			List<FileInfo> files = new List<FileInfo>();
			foreach (FileInfo file in directory.GetFiles())
			{
				if ((file.Name.EndsWith(extension, StringComparison.OrdinalIgnoreCase) || file.Name.EndsWith(extension + ".tmp", StringComparison.OrdinalIgnoreCase)) && file.Name != Path.GetFileName(_SchemaMarkFile))
				{
					files.Add(file);
				}
			}
			return files.ToArray();
		}

		public void CleanOutput()
		{
			// Without an output directory the output lies beside the sources, so only files the builder makes are deleted.
			int assetFileCount = _AssetFileCount;
			int customDataFileCount = _CustomDataFileCount;
			string oldInstanceCount = "n/a";
			foreach (OutputAsset asset in _OldOutputInstances.Values)
			{
				ExtendedTypeInformation typeInfo = _DocumentProcessor.Plugins.GetExtendedTypeInformation(asset.Handle.TypeId);
				if (typeInfo.HasCustomData)
				{
					customDataFileCount++;
				}
			}
			assetFileCount += _OldOutputInstances.Count;
			oldInstanceCount = _OldOutputInstances.Count.ToString();
			DirectoryInfo assetDirectory = new DirectoryInfo(_AssetDirectory);
			if (assetDirectory.Exists)
			{
				FileInfo[] assetFiles = GetBuiltFiles(assetDirectory, ".asset");
				if (_ValidOldOutputInstances && assetFileCount == assetFiles.Length && !Settings.Current.ForceSlowCleanup)
				{
					if (_OldOutputInstances.Count == 0)
					{
						_Tracer.TraceInfo("No asset clean-up required.");
					}
					else
					{
						_Tracer.TraceInfo("Fast asset clean-up.");
					}
					foreach (OutputAsset asset in _OldOutputInstances.Values)
					{
						File.Delete(Path.Combine(_AssetDirectory, asset.Handle.FileBase) + ".asset");
					}
				}
				else
				{
					_Tracer.TraceInfo("Slow asset clean-up (expected: {0}, actual: {1}, old: {2}, current: {3})", assetFileCount, assetFiles.Length, oldInstanceCount, _AssetFileCount);
					foreach (FileInfo file in assetFiles)
					{
						string fileBase = Path.GetFileNameWithoutExtension(file.Name).ToLower();
						if (file.Extension != ".asset")
						{
							file.Delete();
							continue;
						}
						BinaryAsset existingAsset = null;
						if (_Assets.TryGetValue(fileBase, out existingAsset) && !existingAsset.IsOutputAsset)
						{
							existingAsset = null;
						}
						if (existingAsset == null)
						{
							file.Delete();
						}
					}
				}
			}
			DirectoryInfo customDataDirectory = new DirectoryInfo(_CustomDataDirectory);
			if (customDataDirectory.Exists)
			{
				FileInfo[] customDataFiles = GetBuiltFiles(customDataDirectory, ".cdata");
				if (_ValidOldOutputInstances && customDataFileCount == customDataFiles.Length && !Settings.Current.ForceSlowCleanup)
				{
					if (_OldOutputInstances.Count == 0)
					{
						_Tracer.TraceInfo("No custom data clean-up required.");
					}
					else
					{
						_Tracer.TraceInfo("Fast custom data clean-up.");
					}
					foreach (OutputAsset asset in _OldOutputInstances.Values)
					{
						ExtendedTypeInformation typeInfo = _DocumentProcessor.Plugins.GetExtendedTypeInformation(asset.Handle.TypeId);
						if (typeInfo.HasCustomData)
						{
							File.Delete(Path.Combine(_CustomDataDirectory, asset.Handle.FileBase) + ".cdata");
						}
					}
				}
				else
				{
					_Tracer.TraceInfo("Slow custom data clean-up (expected: {0}, actual: {1}, old asset count: {2})", customDataFileCount, customDataFiles.Length, oldInstanceCount, _AssetFileCount);
					foreach (FileInfo file in customDataFiles)
					{
						string fileBase = Path.GetFileNameWithoutExtension(file.Name).ToLower();
						BinaryAsset existingAsset = null;
						if (file.Extension != ".cdata" || !_Assets.TryGetValue(fileBase, out existingAsset) || !existingAsset.IsOutputAsset)
						{
							file.Delete();
						}
					}
				}
			}
		}
	}
}
