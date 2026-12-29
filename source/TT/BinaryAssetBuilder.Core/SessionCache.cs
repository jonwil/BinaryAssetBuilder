using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Text;
using System.Xml;
using EALA.Metrics;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	public class SessionCache : ISessionCache
	{
		private class FileConfig
		{
			public FileItem LastCached;

			public List<FileItem> All = new List<FileItem>();
		}

		private class CurrentState
		{
			public IDictionary<string, FileConfig> FileConfigs;

			public IDictionary<string, FileItem> Files;

			public DateTime Created;

			public uint AssetCompilersVersion;

			public CurrentState()
			{
			}

			public void FromScratch()
			{
				FileConfigs = new SortedDictionary<string, FileConfig>();
				Files = new SortedDictionary<string, FileItem>();
				Created = DateTime.Now;
				AssetCompilersVersion = 0;
			}

			public void FromLast(LastState last)
			{
				FileConfigs = new SortedDictionary<string, FileConfig>();
				Files = new SortedDictionary<string, FileItem>();
				Created = last.Created;
				AssetCompilersVersion = last.AssetCompilersVersion;
				foreach (FileItem file in last.Files)
				{
					string path = file.HashItem.Path.ToLower();
					FileConfig config;
					if (!FileConfigs.TryGetValue(path, out config))
					{
						config = new FileConfig();
						FileConfigs[path] = config;
					}
					config.All.Add(file);
					if (file.Document != null)
					{
						config.LastCached = file;
					}
					string postfix = GetPostfix(file.HashItem.BuildConfiguration, file.HashItem.TargetPlatform);
					Files[path + postfix] = file;
				}
			}
		}

		[Serializable]
		private class LastState
		{
			private FileItem[] _files;

			private uint _version;

			private uint _assetCompilersVersion;

			private DateTime _created;

			private uint _documentProcessorVersion;

			public FileItem[] Files
			{
				get
				{
					// A project without streams has none.
					return _files ?? new FileItem[0];
				}
				set
				{
					_files = value;
				}
			}

			public uint Version
			{
				get
				{
					return _version;
				}
				set
				{
					_version = value;
				}
			}

			public uint AssetCompilersVersion
			{
				get
				{
					return _assetCompilersVersion;
				}
			}

			public DateTime Created
			{
				get
				{
					return _created;
				}
				set
				{
					_created = value;
				}
			}

			public uint DocumentProcessorVersion
			{
				get
				{
					return _documentProcessorVersion;
				}
				set
				{
					_documentProcessorVersion = value;
				}
			}

			public LastState()
			{
			}

			public void FromCurrent(CurrentState current)
			{
				if (current.Files.Count > 0)
				{
					List<FileItem> files = new List<FileItem>();
					foreach (FileItem file in current.Files.Values)
					{
						if (file.HashItem.Exists)
						{
							files.Add(file);
						}
					}
					Files = files.ToArray();
				}
				else
				{
					Files = null;
				}
				Created = current.Created;
				Version = CacheVersion;
				DocumentProcessorVersion = DocumentProcessor.Version;
				_assetCompilersVersion = current.AssetCompilersVersion;
			}

			public void ReadXml(XmlReader reader)
			{
				reader.MoveToAttribute("d");
				string[] fields = reader.Value.Split(';');
				Created = Convert.ToDateTime(fields[0]);
				Version = Convert.ToUInt32(fields[1]);
				DocumentProcessorVersion = Convert.ToUInt32(fields[2]);
				_assetCompilersVersion = Convert.ToUInt32(fields[3]);
				reader.MoveToElement();
				reader.Read();
				Files = XmlHelper.ReadCollection(reader, "fic", typeof(FileItem)) as FileItem[];
				reader.Read();
			}

			public void WriteXml(XmlWriter writer)
			{
				writer.WriteStartElement("sc");
				writer.WriteAttributeString("d", string.Format("{0};{1};{2};{3}", Created, Version, DocumentProcessorVersion, AssetCompilersVersion));
				XmlHelper.WriteCollection(writer, "fic", _files);
				writer.WriteEndElement();
			}
		}

		[NonSerialized]
		private const uint CacheVersion = 18;

		[NonSerialized]
		private Tracer _Tracer = Tracer.GetTracer("SessionCache", "Provides caching functionality");

		[NonSerialized]
		private CurrentState _Current;

		private LastState _Last;

		private List<string> _dirtyStreams;

		private string _cacheFileName;

		private TimeSpan Age
		{
			get
			{
				return DateTime.Now - _Last.Created;
			}
		}

		public virtual List<string> DirtyStreams
		{
			get
			{
				return _dirtyStreams;
			}
		}

		public virtual string CacheFileName
		{
			get
			{
				return _cacheFileName;
			}
		}

		public virtual uint AssetCompilersVersion
		{
			get
			{
				return _Current.AssetCompilersVersion;
			}
			set
			{
				_Current.AssetCompilersVersion = value;
			}
		}

		public SessionCache()
		{
		}

		public virtual void LoadCache(string sessionCachePath)
		{
			if (!string.IsNullOrEmpty(sessionCachePath))
			{
				try
				{
					if (File.Exists(sessionCachePath + ".deflate"))
					{
						_Tracer.TraceInfo("Loading compressed XML cache");
						using (Stream stream = new FileStream(sessionCachePath + ".deflate", FileMode.Open, FileAccess.Read, FileShare.Read))
						{
							DeflateStream decompressed = new DeflateStream(stream, CompressionMode.Decompress);
							XmlReader reader = XmlReader.Create(decompressed);
							reader.Read();
							_Last = new LastState();
							_Last.ReadXml(reader);
						}
					}
					else if (File.Exists(sessionCachePath))
					{
						_Tracer.TraceInfo("Loading XML cache");
						using (Stream stream = new FileStream(sessionCachePath, FileMode.Open, FileAccess.Read, FileShare.Read))
						{
							XmlReader reader = XmlReader.Create(stream);
							reader.Read();
							_Last = new LastState();
							_Last.ReadXml(reader);
						}
					}
				}
				catch (Exception ex)
				{
					_Last = null;
					SetAside(sessionCachePath);
					SetAside(sessionCachePath + ".deflate");
					_Tracer.TraceWarning("Session cache file {1} could not be opened: {0} \nBuilding everything again.", ex.Message, sessionCachePath);
				}
			}
			_cacheFileName = sessionCachePath;
			if (_Last != null)
			{
				_Tracer.TraceInfo("Session cache age is {0} days, {1} hours, {2} minutes.", Age.Days, Age.Hours, Age.Minutes);
			}
		}

		private static void SetAside(string path)
		{
			try
			{
				if (File.Exists(path))
				{
					File.Delete(path + ".corrupt");
					File.Move(path, path + ".corrupt");
				}
			}
			catch (Exception)
			{
			}
		}

		public virtual void InitializeCache(List<string> knownChangedFiles)
		{
			_Current = new CurrentState();
			_dirtyStreams = new List<string>();
			checkFiles(knownChangedFiles);
			if (_Last != null)
			{
				_Tracer.TraceInfo("Cached session data available.");
				_Current.FromLast(_Last);
			}
			else
			{
				_Tracer.TraceInfo("Cached session data not available.");
				_Current.FromScratch();
				_dirtyStreams = null;
			}
		}

		private void checkFiles(List<string> knownChangedFiles)
		{
			bool checkAll = knownChangedFiles.Count == 0;
			if (_Last != null)
			{
				if (_Last.Version != CacheVersion)
				{
					_Tracer.TraceInfo("Session cache outdated. Version is {0}. Expected version is {1}.", _Last.Version, CacheVersion);
					_Last = null;
					return;
				}
				if (_Last.DocumentProcessorVersion != DocumentProcessor.Version)
				{
					_Tracer.TraceInfo("DocumentProcessor version mismatch. Version is {0}. Expected version is {1}.", _Last.DocumentProcessorVersion, DocumentProcessor.Version);
					_Last = null;
					return;
				}
				_Tracer.TraceInfo("Checking {0} files for updates.", _Last.Files.Length);
				int dirtyCount = 0;
				foreach (FileItem file in _Last.Files)
				{
					if (file.Document != null)
					{
						file.Document.ResetState();
					}
					if (file.HashItem != null)
					{
						file.HashItem.Reset();
					}
					if (!file.HashItem.IsDirty)
					{
						continue;
					}
					if (_dirtyStreams != null)
					{
						if (file.Document == null || file.Document.StreamHints.Count == 0)
						{
							_Tracer.TraceInfo("Building all streams because {0} has no stream hints.", file.HashItem.Path);
							_dirtyStreams = null;
						}
						else
						{
							foreach (string streamHint in file.Document.StreamHints)
							{
								if (!_dirtyStreams.Contains(streamHint))
								{
									_dirtyStreams.Add(streamHint);
								}
							}
						}
					}
					dirtyCount++;
					string changedPath = file.HashItem.Path;
					if (!checkAll && !knownChangedFiles.Exists(delegate(string known) { return string.Equals(known, changedPath, StringComparison.OrdinalIgnoreCase); }))
					{
						// The file is found dirty here all the same, so the build is right without the monitor.
						_Tracer.TraceInfo("PathMonitor did not report the change of {0}.", changedPath);
					}
				}
			}
		}

		public virtual void SaveCache(bool compressed)
		{
			MakeCacheable();
			string directoryName = Path.GetDirectoryName(CacheFileName);
			if (!Directory.Exists(directoryName))
			{
				Directory.CreateDirectory(directoryName);
			}
			string fileName = CacheFileName;
			if (compressed)
			{
				fileName += ".deflate";
			}
			using (Stream stream = new FileStream(fileName + ".tmp", FileMode.Create, FileAccess.Write, FileShare.None))
			{
				Stream output = stream;
				if (compressed)
				{
					output = new DeflateStream(stream, CompressionMode.Compress);
				}
				XmlTextWriter writer = new XmlTextWriter(output, Encoding.UTF8);
				_Last.WriteXml(writer);
				writer.Flush();
				MetricManager.Submit("BAB.SessionCacheSize", stream.Position);
				writer.Close();
			}
			if (File.Exists(fileName))
			{
				if (File.Exists(fileName + ".old"))
				{
					File.Delete(fileName + ".old");
				}
				File.Move(fileName, fileName + ".old");
			}
			File.Move(fileName + ".tmp", fileName);
			// LoadCache prefers the compressed file, so the other form must not stay behind.
			File.Delete(compressed ? CacheFileName : CacheFileName + ".deflate");
		}

		public virtual bool TryGetFile(string path, string configuration, TargetPlatform platform, out FileHashItem hashItem)
		{
			FileItem documentItem = null;
			TryGetFileItem(path, configuration, platform, out documentItem, false);
			hashItem = documentItem.HashItem;
			return hashItem.Exists;
		}

		public virtual bool TryGetDocument(string path, string configuration, TargetPlatform platform, bool autoCreateDocument, out AssetDeclarationDocument document)
		{
			FileItem documentItem = null;
			TryGetFileItem(path, configuration, platform, out documentItem, autoCreateDocument);
			document = documentItem.Document;
			return documentItem.HashItem.Exists;
		}

		public virtual void SaveDocumentToCache(string path, string configuration, TargetPlatform platform, AssetDeclarationDocument document)
		{
			path = path.ToLower();
			configuration = (configuration != null) ? configuration.ToLower() : null;
			string key = path + GetPostfix(configuration, platform);
			FileItem cachedItem;
			if (_Current.Files.TryGetValue(key, out cachedItem))
			{
				cachedItem.Document = document;
			}
		}

		private static string GetPostfix(string configuration, TargetPlatform platform)
		{
			string postfix = string.IsNullOrEmpty(configuration) ? "" : ":" + configuration;
			if (platform != TargetPlatform.Win32)
			{
				postfix = postfix + ":" + (int)platform;
			}
			return postfix;
		}

		private bool TryGetFileItem(string path, string configuration, TargetPlatform platform, out FileItem documentItem, bool autoCreateDocument)
		{
			path = path.ToLower();
			configuration = (configuration != null) ? configuration.ToLower() : null;
			string key = path + GetPostfix(configuration, platform);
			string configKey = path;
			documentItem = null;
			if (!_Current.Files.TryGetValue(key, out documentItem))
			{
				documentItem = new FileItem();
				documentItem.HashItem = new FileHashItem(path, configuration, platform);
				if (documentItem.HashItem.Exists)
				{
					_Current.Files[key] = documentItem;
					FileConfig configs;
					if (!_Current.FileConfigs.TryGetValue(configKey, out configs))
					{
						configs = new FileConfig();
						_Current.FileConfigs[configKey] = configs;
					}
					configs.All.Add(documentItem);
					if (documentItem.Document != null)
					{
						configs.LastCached = documentItem;
					}
				}
			}
			if (autoCreateDocument && documentItem.Document == null)
			{
				documentItem.Document = new AssetDeclarationDocument();
				FileConfig configs;
				if (!_Current.FileConfigs.TryGetValue(configKey, out configs))
				{
					configs = new FileConfig();
					_Current.FileConfigs[configKey] = configs;
				}
				configs.LastCached = documentItem;
			}
			return documentItem.HashItem.Exists;
		}

		private void MakeCacheable()
		{
			_Last = new LastState();
			_Last.FromCurrent(_Current);
		}
	}
}
