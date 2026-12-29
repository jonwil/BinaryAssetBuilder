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

		private Dictionary<string, OutputAsset> _OldOutputInstances = new Dictionary<string, OutputAsset>();

		private Dictionary<string, BinaryAsset> _Assets = new Dictionary<string, BinaryAsset>();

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

		private string _BasePatchStream;

		private Dictionary<string, AssetHeader> _BasePatchStreamAssets;

		private ManifestHeader _Header;

		private bool _ManifestIsCurrent;

		private static InstanceHandle breakHandle = new InstanceHandle(568797146, 2920827972);

		private static byte[] _LinkedBuffer = new byte[LinkedBufferSize];

		public Dictionary<string, BinaryAsset> Assets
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

		public Dictionary<string, AssetHeader> BasePatchStreamAssets
		{
			get
			{
				return _BasePatchStreamAssets;
			}
		}

		public OutputManager(DocumentProcessor documentProcessor, OutputAsset[] lastOutputInstances, string outputDirectory, string intermediateOutputDirectory, string basePatchStream)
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
			_VersionFile = _OutputDirectory + ".version";
			if (File.Exists(_OldManifestFile))
			{
				File.Delete(_OldManifestFile);
			}
			if (File.Exists(_ManifestFile))
			{
				try
				{
					ManifestHeader header = new ManifestHeader();
					using (FileStream input = File.OpenRead(_ManifestFile))
					{
						header.LoadFromStream(input, Settings.Current.BigEndian);
					}
					File.Move(_ManifestFile, _OldManifestFile);
					_Header = header;
				}
				catch (EndOfStreamException)
				{
					_Tracer.TraceWarning("Manifest '{0}' is incomplete. Rebuilding it.", _ManifestFile);
					File.Delete(_ManifestFile);
				}
				catch (Exception innerException)
				{
					throw new BinaryAssetBuilderException(innerException, ErrorCode.LockedFile, "Unable to delete '{0}'. Make sure no other application is writing to or reading from this file while the data build is running.", _ManifestFile);
				}
			}
			if (Directory.Exists(_IntermediateOutputDirectory) && lastOutputInstances != null)
			{
				_ValidOldOutputInstances = true;
				foreach (OutputAsset lastInstance in lastOutputInstances)
				{
					_OldOutputInstances.Add(lastInstance.Handle.FileBase, lastInstance);
				}
			}
			if (basePatchStream != null)
			{
				if (File.Exists(basePatchStream))
				{
					ProcessBasePatchStream(basePatchStream);
				}
				else
				{
					_Tracer.TraceWarning("Base patch stream '{0}' not found. Building a complete stream.", basePatchStream);
				}
			}
		}

		private void ProcessBasePatchStream(string basePatchStream)
		{
			Manifest manifest = new Manifest();
			string[] patchSearchPaths = new string[] { Settings.Current.OutputDirectory };
			try
			{
				manifest.Load(basePatchStream, patchSearchPaths);
			}
			catch (Exception e)
			{
				throw new BinaryAssetBuilderException(e, ErrorCode.ReferencingError, "Could not load base patch stream {0}", basePatchStream);
			}
			_BasePatchStream = basePatchStream;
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
			uint allTypesHash = 0;
			foreach (IAssetBuilderPlugin plugin in _DocumentProcessor.Plugins.AllPlugins)
			{
				uint pluginHash = plugin.GetAllTypesHash();
				if (pluginHash == 0 || (allTypesHash != 0 && pluginHash != allTypesHash))
				{
					throw new BinaryAssetBuilderException(ErrorCode.InternalError, "AllTypesHash do not match across plugins. Are plugins compiled with different include files?");
				}
				allTypesHash = pluginHash;
			}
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
			Dictionary<string, int> assetPositions = new Dictionary<string, int>();
			AssetEntry entry = new AssetEntry();
			NameBuffer assetNames = new NameBuffer();
			NameBuffer sourceFileNames = new NameBuffer();
			ReferencedFileBuffer referencedManifests = new ReferencedFileBuffer();
			UInt32Buffer assetReferences = new UInt32Buffer();
			foreach (InstanceDeclaration instance in document.OutputInstances)
			{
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
				if (AssetLocation.BasePatchStream == asset.GetLocation(AssetLocation.BasePatchStream, AssetLocationOption.None))
				{
					entry.InstanceDataSize = 0;
					entry.RelocationDataSize = 0;
					entry.ImportsDataSize = 0;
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
				referencedManifests.AddReference(Path.GetFileName(_BasePatchStream), true);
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
						referencePath = _DocumentProcessor.GetExpectedOutputManifest(document, inclusion);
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
			_ManifestIsCurrent = _Header != null && FilesAreEqual(temporaryFile, _OldManifestFile);
			if (_ManifestIsCurrent)
			{
				File.Delete(temporaryFile);
				File.Move(_OldManifestFile, _ManifestFile);
				_Tracer.TraceInfo("Old manifest is up to date.");
				return;
			}
			if (_IsLinked)
			{
				// They do not fit the new manifest. If one cannot be deleted, there is no manifest and the next build links again.
				DeleteLinked(_OutputDirectory + ".bin");
				DeleteLinked(_OutputDirectory + ".imp");
				DeleteLinked(_OutputDirectory + ".relo");
			}
			if (_Header != null)
			{
				_Tracer.TraceInfo("Regenerating manifest.");
				File.Delete(_OldManifestFile);
			}
			File.Delete(_ManifestFile);
			File.Move(temporaryFile, _ManifestFile);
		}

		private void AppendAsset(Stream source, BinaryWriter destination, int length)
		{
			while (length > 0)
			{
				int chunkSize = (length > LinkedBufferSize) ? LinkedBufferSize : length;
				int bytesRead = source.Read(_LinkedBuffer, 0, chunkSize);
				if (bytesRead == 0)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InternalError, "Requested more bytes to read than available.");
				}
				destination.Write(_LinkedBuffer, 0, bytesRead);
				length -= bytesRead;
			}
		}

		private static void DeleteLinked(string path)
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
			DeleteLinked(linkPathExisting + ext);
			File.Move(linkPath + ext, linkPathExisting + ext);
		}

		private static bool LinkedFileIsCurrent(string path, uint checksum, long dataSize)
		{
			if (!File.Exists(path))
			{
				return false;
			}
			using (BinaryReader reader = new BinaryReader(File.OpenRead(path)))
			{
				return reader.BaseStream.Length == 4 + dataSize && reader.ReadUInt32() == checksum;
			}
		}

		public void LinkStream(AssetDeclarationDocument document)
		{
			string linkPath = _OutputDirectory + ".temp";
			string linkPathExisting = _OutputDirectory;
			uint checksum = document.OutputChecksum;
			if (Settings.Current.BigEndian)
			{
				checksum = ((checksum & 0xFF) << 24) | ((checksum & 0xFF00) << 8) | ((checksum & 0xFF0000) >> 8) | ((checksum >> 24) & 0xFF);
			}
			// All three files are populated in the same pass. A stale file invalidates the set.
			long instanceSize = 0;
			long importsSize = 0;
			long relocationSize = 0;
			foreach (InstanceDeclaration instance in document.OutputInstances)
			{
				BinaryAsset asset = _Assets[instance.Handle.FileBase];
				if (AssetLocation.BasePatchStream != asset.GetLocation(AssetLocation.BasePatchStream, AssetLocationOption.None))
				{
					instanceSize += asset.InstanceFileSize;
					importsSize += asset.ImportsFileSize;
					relocationSize += asset.RelocationFileSize;
				}
			}
			// The manifest says where each asset lies in them, so a changed one needs new files.
			if (_ManifestIsCurrent && LinkedFileIsCurrent(linkPathExisting + ".bin", checksum, instanceSize) &&
				LinkedFileIsCurrent(linkPathExisting + ".imp", checksum, importsSize) &&
				LinkedFileIsCurrent(linkPathExisting + ".relo", checksum, relocationSize))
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
				bin.Write(checksum);
				imp.Write(checksum);
				relo.Write(checksum);
				AssetHeader header = new AssetHeader();
				foreach (InstanceDeclaration instance in document.OutputInstances)
				{
					BinaryAsset asset = _Assets[instance.Handle.FileBase];
					if (AssetLocation.BasePatchStream != asset.GetLocation(AssetLocation.BasePatchStream, AssetLocationOption.None))
					{
						using (FileStream assetStream = File.OpenRead(Path.Combine(asset.AssetOutputDirectory, asset.AssetFileName)))
						{
							header.LoadFromStream(assetStream, Settings.Current.BigEndian);
							AppendAsset(assetStream, bin, header.InstanceDataSize);
							AppendAsset(assetStream, relo, header.RelocationDataSize);
							AppendAsset(assetStream, imp, header.ImportsDataSize);
						}
					}
				}
			}
			MoveLinked(linkPath, linkPathExisting, ".bin");
			MoveLinked(linkPath, linkPathExisting, ".imp");
			MoveLinked(linkPath, linkPathExisting, ".relo");
		}

		private static FileInfo[] GetBuiltFiles(DirectoryInfo directory, string extension)
		{
			List<FileInfo> files = new List<FileInfo>();
			foreach (FileInfo file in directory.GetFiles())
			{
				if (file.Name.EndsWith(extension, StringComparison.OrdinalIgnoreCase) || file.Name.EndsWith(extension + ".tmp", StringComparison.OrdinalIgnoreCase))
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
				if (_ValidOldOutputInstances && assetFileCount == assetFiles.Length)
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
				if (_ValidOldOutputInstances && customDataFileCount == customDataFiles.Length)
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
