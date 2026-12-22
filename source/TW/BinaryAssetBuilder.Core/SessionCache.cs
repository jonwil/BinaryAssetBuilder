using System;
using System.Collections.Generic;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	public class FileItem : IXmlSerializable
	{
		public FileHashItem HashItem;

		public AssetDeclarationDocument Document;

		public XmlSchema GetSchema()
		{
			return null;
		}

		public void WriteXml(XmlWriter writer)
		{
			writer.WriteStartElement("fi");
			HashItem.WriteXml(writer);
			if (Document != null)
			{
				Document.WriteXml(writer);
			}
			writer.WriteEndElement();
		}

		public void ReadXml(XmlReader reader)
		{
			reader.Read();
			HashItem = new FileHashItem();
			HashItem.ReadXml(reader);
			if (reader.Name == "ad")
			{
				Document = new AssetDeclarationDocument();
				Document.ReadXml(reader);
			}
			reader.Read();
		}
	}

	[Serializable]
	public class SessionCache
	{
		public class CurrentState
		{
			public Dictionary<string, FileItem> Files;

			public DateTime Created;

			public CurrentState()
			{
			}

			public void FromScratch()
			{
				Files = new Dictionary<string, FileItem>();
				Created = DateTime.Now;
			}

			public void FromLast(LastState last)
			{
			}
		}

		public class LastState
		{
		}

		[NonSerialized]
		public const uint CacheVersion = 14;

		private static Tracer _Tracer = Tracer.GetTracer("SessionCache", "Provides caching functionality functionality");

		[NonSerialized]
		private CurrentState _Current;

		private LastState _Last;

		public static SessionCache GetSessionCache()
		{
			return GetSessionCache(null);
		}

		public static SessionCache GetSessionCache(string sessionCachePath)
		{
			SessionCache cache = null;
			if (cache == null)
			{
				cache = new SessionCache();
			}
			cache.Open();
			_Tracer.TraceInfo("Session cache age is {0} days, {1} hours, {2} minutes.", cache.Age.Days, cache.Age.Hours, cache.Age.Minutes);
			return cache;
		}

		public SessionCache()
		{
		}

		public void Open()
		{
			if (_Current != null)
			{
				return;
			}
			_Current = new CurrentState();
			if (_Last != null)
			{
				_Tracer.TraceInfo("Cached session data available.");
				_Current.FromLast(_Last);
			}
			else
			{
				_Tracer.TraceInfo("Cached session data not available.");
				_Current.FromScratch();
			}
		}

		public TimeSpan Age
		{
			get
			{
				return DateTime.Now - _Current.Created;
			}
		}

		public bool TryGetFile(string path, out FileHashItem hashItem)
		{
			FileItem documentItem = null;
			TryGetFileItem(path, out documentItem, false);
			hashItem = documentItem.HashItem;
			return hashItem.Exists;
		}

		public FileItem GetDocument(string path)
		{
			FileItem documentItem = null;
			TryGetFileItem(path, out documentItem, true);
			return documentItem;
		}

		private bool TryGetFileItem(string path, out FileItem documentItem, bool isDocument)
		{
			string key = path.ToLower();
			documentItem = null;
			if (!_Current.Files.TryGetValue(key, out documentItem))
			{
				documentItem = new FileItem();
				documentItem.HashItem = new FileHashItem(key);
				if (documentItem.HashItem.Exists)
				{
					_Current.Files[key] = documentItem;
				}
			}
			if (isDocument && documentItem.Document == null)
			{
				documentItem.Document = new AssetDeclarationDocument();
			}
			return documentItem.HashItem.Exists;
		}

		public void Save(string sessionCachePath)
		{
		}
	}
}
