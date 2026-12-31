namespace BinaryAssetBuilder.Core
{
	public interface ISessionCache
	{
		string CacheFileName { get; }

		void LoadCache(string sessionCachePath);

		void InitializeCache();

		void SaveCache(bool compressed);

		bool TryGetFile(string path, string configuration, TargetPlatform platform, out FileHashItem hashItem);

		bool TryGetDocument(string path, string configuration, TargetPlatform platform, bool autoCreateDocument, out AssetDeclarationDocument document);

		// Whether the build or the one before it has come to a document. This is for any thread, and asking makes no difference.
		bool HasDocument(string path, string configuration, TargetPlatform platform);

		void SaveDocumentToCache(string path, string configuration, TargetPlatform platform, AssetDeclarationDocument document);
	}
}
