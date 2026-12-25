using System;
using System.Collections.Generic;
using System.IO;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	public class OutputManager
	{
		private const int LinkedBufferSize = 65536;

		private static Tracer _Tracer = Tracer.GetTracer("Output Manager", "Provides manifest serialization functionality");

		private IDictionary<string, OutputAsset> _OldOutputInstances = new SortedDictionary<string, OutputAsset>();

		private IDictionary<string, BinaryAsset> _Assets = new SortedDictionary<string, BinaryAsset>();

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

		private string _VersionFile;

		private DocumentProcessor _DocumentProcessor;

		private string _BasePatchStreamRelativePath = "";

		private string _BasePatchStream;

		private IDictionary<string, AssetHeader> _BasePatchStreamAssets;

		private Manifest _BasePatchStreamManifest;

		private ManifestHeader _Header;

		private static InstanceHandle breakHandle = new InstanceHandle(568797146, 2920827972);

		private static byte[] _LinkedBuffer = new byte[LinkedBufferSize];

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

		public OutputManager(DocumentProcessor documentProcessor, List2<OutputAsset> lastOutputInstances, string outputDirectory, string intermediateOutputDirectory, string basePatchStream, string baseStreamRelativePath, string[] baseStreamSearchPaths)
		{
			_DocumentProcessor = documentProcessor;
			_OutputDirectory = outputDirectory;
			_IntermediateOutputDirectory = intermediateOutputDirectory;
			_Platform = Settings.Current.TargetPlatform;
			_IsLinked = Settings.Current.LinkedStreams;
			_AssetDirectory = Path.Combine(_IntermediateOutputDirectory, "assets");
			_CustomDataDirectory = Path.Combine(_OutputDirectory, "cdata");
			_TargetPlatformCacheRoot = Settings.Current.BuildCache ? Path.Combine(Settings.Current.BuildCacheDirectory, _Platform.ToString()) : null;
			_ManifestFile = _OutputDirectory + ".manifest";
			_OldManifestFile = _OutputDirectory + ".old.manifest";
			_VersionFile = _OutputDirectory.Remove(_OutputDirectory.LastIndexOf(Settings.Current.CustomPostfix)) + ".version";
			if (File.Exists(_OldManifestFile))
			{
				File.Delete(_OldManifestFile);
			}
			if (File.Exists(_ManifestFile))
			{
				try
				{
					_Header = new ManifestHeader();
					using (FileStream input = File.OpenRead(_ManifestFile))
					{
						_Header.LoadFromStream(input, Settings.Current.BigEndian);
					}
					File.Move(_ManifestFile, _OldManifestFile);
				}
				catch (Exception innerException)
				{
					throw new BinaryAssetBuilderException(innerException, ErrorCode.LockedFile, "Unable to delete '{0}'. Make sure no other application is writing to or reading from this file while the data build is running.", _ManifestFile);
				}
			}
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

		private void ProcessBasePatchStream(string basePatchStream, string baseStreamRelativePath, string[] baseStreamSearchPaths)
		{
			Manifest manifest = new Manifest();
			List<string> patchSearchPaths = new List<string>();
			if (baseStreamSearchPaths != null)
			{
				patchSearchPaths.AddRange(baseStreamSearchPaths);
			}
			patchSearchPaths.Add(Settings.Current.OutputDirectory);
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
				manifest.Load(manifestPath, patchSearchPaths.ToArray());
			}
			catch (Exception)
			{
				_Tracer.TraceError("Could not load {0}.", basePatchStream);
				return;
			}
			_BasePatchStream = basePatchStream;
			_BasePatchStreamRelativePath = baseStreamRelativePath;
			_BasePatchStreamAssets = new SortedDictionary<string, AssetHeader>();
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

		public void CommitManifest(AssetDeclarationDocument document)
		{
			uint allTypesHash = _DocumentProcessor.Plugins.DefaultPlugin.GetAllTypesHash();
			if (_Header != null)
			{
				if (!Settings.Current.ForceManifestCommit && _Header.IsLinked == Settings.Current.LinkedStreams && _Header.Version == ManifestHeader.LatestVersion && _Header.StreamChecksum == document.OutputChecksum && _Header.AllTypesHash == allTypesHash)
				{
					File.Move(_OldManifestFile, _ManifestFile);
					_Tracer.TraceInfo("Old manifest is up to date.");
					return;
				}
				File.Delete(_OldManifestFile);
				_Tracer.TraceInfo("Regenerating manifest.");
			}
			else
			{
				string directory = Path.GetDirectoryName(_ManifestFile);
				if (!Directory.Exists(directory))
				{
					Directory.CreateDirectory(directory);
				}
			}
			_Header = new ManifestHeader();
			MemoryStream assetEntries = new MemoryStream();
			uint assetCount = 0;
			uint totalInstanceDataSize = 0;
			uint maxRelocationChunkSize = 0;
			uint maxImportsChunkSize = 0;
			uint maxInstanceChunkSize = 0;
			int lastBasePosition = -1;
			SortedDictionary<string, int> assetPositions = new SortedDictionary<string, int>();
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
				entry.AssetReferenceCount = instance.ReferencedInstances.Count;
				entry.NameOffset = assetNames.AddName(instance.Handle.Name);
				entry.SourceFileNameOffset = sourceFileNames.AddName(instance.Document.LogicalSourcePath);
				entry.Tokenized = typeInfo.Tokenized ? 1u : 0u;
				int basePosition = (_BasePatchStreamManifest == null) ? -1 : _BasePatchStreamManifest.GetBaseStreamPosition(entry);
				AssetLocation location = asset.GetLocation(AssetLocation.BasePatchStream, AssetLocationOption.None);
				if (AssetLocation.BasePatchStream == location && lastBasePosition >= basePosition && basePosition >= 0 && Settings.Current.LinkedStreams)
				{
					_Tracer.TraceInfo("Duplicating base stream asset {0} in patch stream due to ordering change.", instance.Handle.FullName);
				}
				if (AssetLocation.BasePatchStream == location && (!Settings.Current.LinkedStreams || lastBasePosition < basePosition && basePosition >= 0))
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
					// SDK bug: the lower-cased and back-slashed strings are thrown away.
					referencePath.ToLower();
					referencePath.Replace('/', '\\');
					referencedManifests.AddReference(referencePath, false);
				}
			}
			byte[] entryData = assetEntries.GetBuffer();
			using (FileStream manifestStream = new FileStream(_ManifestFile, FileMode.Create))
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
		}

		private void AppendAsset(Stream source, Stream destination, int length)
		{
			while (length > 0)
			{
				int chunkSize = (length > LinkedBufferSize) ? LinkedBufferSize : length;
				int bytesRead = source.Read(_LinkedBuffer, 0, chunkSize);
				if (bytesRead != chunkSize)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Requested more bytes to read than available.");
				}
				destination.Write(_LinkedBuffer, 0, bytesRead);
				length -= bytesRead;
			}
		}

		private void MoveLinked(string linkPath, string linkPathExisting, string ext)
		{
			if (File.Exists(linkPathExisting + ext))
			{
				File.Delete(linkPathExisting + ext);
			}
			File.Move(linkPath + ext, linkPathExisting + ext);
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
				binheader = ((binheader & 0xFF) << 24) | ((binheader & 0xFF00) << 8) | ((binheader & 0xFF0000) >> 8) | ((binheader >> 24) & 0xFF);
				impheader = ((impheader & 0xFF) << 24) | ((impheader & 0xFF00) << 8) | ((impheader & 0xFF0000) >> 8) | ((impheader >> 24) & 0xFF);
				reloheader = ((reloheader & 0xFF) << 24) | ((reloheader & 0xFF00) << 8) | ((reloheader & 0xFF0000) >> 8) | ((reloheader >> 24) & 0xFF);
				checksum = ((checksum & 0xFF) << 24) | ((checksum & 0xFF00) << 8) | ((checksum & 0xFF0000) >> 8) | ((checksum >> 24) & 0xFF);
			}
			MemoryStream importsData = new MemoryStream();
			MemoryStream relocationData = new MemoryStream();
			bool outOfDate = true;
			using (FileStream existing = new FileStream(linkPathExisting + ".bin", FileMode.OpenOrCreate, FileAccess.Read))
			{
				if (existing.Length >= 4)
				{
					BinaryReader reader = new BinaryReader(existing);
					outOfDate = reader.ReadUInt32() != binheader || reader.ReadUInt32() != checksum;
				}
			}
			if (outOfDate)
			{
				using (FileStream binStream = new FileStream(linkPath + ".bin", FileMode.OpenOrCreate, FileAccess.Write, FileShare.Write, LinkedBufferSize))
				{
					_Tracer.Message("{0} Linking binary data", document.SourcePathFromRoot);
					AssetHeader header = new AssetHeader();
					binStream.SetLength(0);
					BinaryWriter writer = new BinaryWriter(binStream);
					writer.Write(binheader);
					writer.Write(checksum);
					foreach (InstanceDeclaration instance in document.OutputInstances)
					{
						BinaryAsset asset = _Assets[instance.Handle.FileBase];
						if (AssetLocation.BasePatchStream != asset.GetLocation(AssetLocation.BasePatchStream, AssetLocationOption.None))
						{
							using (FileStream assetStream = File.OpenRead(Path.Combine(asset.AssetOutputDirectory, asset.AssetFileName)))
							{
								header.LoadFromStream(assetStream, Settings.Current.BigEndian);
								AppendAsset(assetStream, binStream, header.InstanceDataSize);
								AppendAsset(assetStream, relocationData, header.RelocationDataSize);
								AppendAsset(assetStream, importsData, header.ImportsDataSize);
							}
						}
					}
					binStream.Flush();
				}
				MoveLinked(linkPath, linkPathExisting, ".bin");
			}
			else
			{
				_Tracer.Message("{0} Linked binary data up to date", document.SourcePathFromRoot);
			}
			outOfDate = true;
			using (FileStream existing = new FileStream(linkPathExisting + ".imp", FileMode.OpenOrCreate, FileAccess.Read))
			{
				if (existing.Length >= 4)
				{
					BinaryReader reader = new BinaryReader(existing);
					outOfDate = reader.ReadUInt32() != impheader || reader.ReadUInt32() != checksum;
				}
			}
			if (outOfDate)
			{
				using (FileStream impStream = new FileStream(linkPath + ".imp", FileMode.OpenOrCreate, FileAccess.Write))
				{
					_Tracer.Message("{0} Linking import data", document.SourcePathFromRoot);
					impStream.SetLength(0);
					BinaryWriter writer = new BinaryWriter(impStream);
					writer.Write(impheader);
					writer.Write(checksum);
					writer.Write(importsData.GetBuffer(), 0, (int)importsData.Length);
					impStream.Flush();
				}
				MoveLinked(linkPath, linkPathExisting, ".imp");
			}
			else
			{
				_Tracer.Message("{0} Linked import data up to date", document.SourcePathFromRoot);
			}
			outOfDate = true;
			using (FileStream existing = new FileStream(linkPathExisting + ".relo", FileMode.OpenOrCreate, FileAccess.Read))
			{
				if (existing.Length >= 4)
				{
					BinaryReader reader = new BinaryReader(existing);
					outOfDate = reader.ReadUInt32() != reloheader || reader.ReadUInt32() != checksum;
				}
			}
			if (outOfDate)
			{
				using (FileStream reloStream = new FileStream(linkPath + ".relo", FileMode.OpenOrCreate, FileAccess.Write))
				{
					_Tracer.Message("{0} Linking relocation data", document.SourcePathFromRoot);
					reloStream.SetLength(0);
					BinaryWriter writer = new BinaryWriter(reloStream);
					writer.Write(reloheader);
					writer.Write(checksum);
					writer.Write(relocationData.GetBuffer(), 0, (int)relocationData.Length);
					reloStream.Flush();
				}
				MoveLinked(linkPath, linkPathExisting, ".relo");
			}
			else
			{
				_Tracer.Message("{0} Linked relocation data up to date", document.SourcePathFromRoot);
			}
			relocationData.Close();
			importsData.Close();
		}

		public void CleanOutput()
		{
			bool sameDirectory = Path.GetFullPath(_IntermediateOutputDirectory) == Path.GetFullPath(_OutputDirectory);
			DirectoryInfo outputDirectory = new DirectoryInfo(_OutputDirectory);
			if (outputDirectory.Exists)
			{
				FileInfo[] files = outputDirectory.GetFiles();
				foreach (FileInfo file in files)
				{
					file.Delete();
				}
			}
			if (!sameDirectory)
			{
				DirectoryInfo intermediateDirectory = new DirectoryInfo(_IntermediateOutputDirectory);
				if (intermediateDirectory.Exists)
				{
					FileInfo[] files = intermediateDirectory.GetFiles();
					foreach (FileInfo file in files)
					{
						file.Delete();
					}
				}
			}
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
				FileInfo[] assetFiles = assetDirectory.GetFiles();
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
				FileInfo[] customDataFiles = customDataDirectory.GetFiles();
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
							// SDK bug: the custom data is looked for among the assets, so the old file stays.
							File.Delete(Path.Combine(_AssetDirectory, asset.Handle.FileBase) + ".cdata");
						}
					}
				}
				else
				{
					_Tracer.TraceInfo("Slow custom data clean-up (expected: {0}, actual: {1}, old asset count: {2})", customDataFileCount, customDataFiles.Length, oldInstanceCount, _AssetFileCount);
					foreach (FileInfo file in customDataFiles)
					{
						string fileBase = Path.GetFileNameWithoutExtension(file.Name).ToLower();
						if (!_Assets.ContainsKey(fileBase) || file.Extension != ".cdata")
						{
							file.Delete();
						}
					}
				}
			}
		}
	}
}
