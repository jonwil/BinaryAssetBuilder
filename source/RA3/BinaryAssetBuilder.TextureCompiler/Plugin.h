#pragma once

struct XenonTextureData
{
	TextureFileData m_Header;
	TextureFileData m_Data;
};

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

public ref class Plugin : public BinaryAssetBuilder::Core::IAssetBuilderPlugin
{
private:
	unsigned int _HashCode;
	BinaryAssetBuilder::Core::TargetPlatform _Platform;
	static const unsigned int TextureAtlasPluginVersion_PC = 1802;
	static const unsigned int TextureAtlasPluginVersion_Xenon = 1852;
	static const unsigned int TextureAtlasPluginVersion_PS3 = 1907;
	static const unsigned int TexturePluginVersion_PC = 4202;
	static const unsigned int TexturePluginVersion_Xenon = 4605;
	static const unsigned int TexturePluginVersion_PS3 = 4710;
	static BinaryAssetBuilder::Core::Tracer ^_Tracer = BinaryAssetBuilder::Core::Tracer::GetTracer( "TextureCompiler", "Provides Texture Processing" );

	// A texture whose file has been read. Its image is compressed later, in another thread.
	ref class TextureCompletion : public BinaryAssetBuilder::Core::AssetCompletion
	{
	private:
		Plugin ^m_Plugin;

	public:
		BinaryAssetBuilder::Core::InstanceDeclaration ^m_Declaration;
		BinaryAssetBuilder::Core::AssetBuffer ^m_Buffer;
		Relo::Tracker *m_Tracker;
		// Of an OnDemandTexture, which has its data in a file of its own.
		Relo::Tracker *m_CustomDataTracker;
		TextureFileData *m_TextureData;
		// Not set if there is nothing to compress.
		nvImage<rgba_t> *m_Image;
		nvCompressionOptions *m_Options;

		TextureCompletion( Plugin ^plugin, BinaryAssetBuilder::Core::InstanceDeclaration ^declaration, BinaryAssetBuilder::Core::AssetBuffer ^buffer ) :
			m_Plugin( plugin ),
			m_Declaration( declaration ),
			m_Buffer( buffer )
		{
		}

		~TextureCompletion()
		{
			this->!TextureCompletion();
		}

		!TextureCompletion()
		{
			delete m_Options;
			delete m_Image;
			delete m_CustomDataTracker;
			delete m_Tracker;
			m_Options = NULL;
			m_Image = NULL;
			m_CustomDataTracker = NULL;
			m_Tracker = NULL;
		}

		virtual void Run() override
		{
			m_Plugin->CompleteTexture( this );
		}
	};

	bool IsValidTexture( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, nvImage<rgba_t> &image );
	System::String ^GuessProperFormat( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, bool hasAlpha, nvImage<rgba_t> &image, System::String ^inFormat );
	nvCompressionOptions GetNVCompressionOptions( System::String ^format, bool generateMipMaps );
	void ProcessTexture( TextureCompletion ^completion );
	void CompileTexture( msclr::auto_handle<TextureCompletion> %completion );
	void CompleteTexture( TextureCompletion ^completion );
	void WriteCustomData( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration, Relo::Tracker &textureTracker, Endian::EndianHelper &endian );

public:
	~Plugin()
	{
		this->!Plugin();
	}

	!Plugin();

	virtual void Initialize( System::Object ^configSection, BinaryAssetBuilder::Core::TargetPlatform platform );
	void FinalizeTracker( Relo::Tracker &tracker, Endian::EndianHelper &endian, BinaryAssetBuilder::Core::AssetBuffer ^buffer );
	void CompressAndEmbed( Relo::Tracker &tracker, TextureFileData &textureData, nvImage<rgba_t> &image, nvCompressionOptions &options );
	void CompressAndEmbed3D( Relo::Tracker &tracker, TextureFileData &textureData, nvImage<rgba_t> &image, nvCompressionOptions &options );
	void EmbedPCTexture( Relo::Tracker &tracker, TextureFileData &textureData, SimpleBuffer &buffer );
	void EmbedPS3Texture( Relo::Tracker &tracker, TextureFileData &textureData, SimpleBuffer &buffer );
	void EmbedXenonTexture( Relo::Tracker &tracker, TextureFileData &textureData, XenonBundler &theBundler );
	void HandleTextureType( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, gcroot<BinaryAssetBuilder::Core::AssetBuffer ^> buffer );
	void HandleOnDemandTextureType( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, gcroot<BinaryAssetBuilder::Core::AssetBuffer ^> buffer );
	void HandleTerrainTextureAtlas( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, gcroot<BinaryAssetBuilder::Core::AssetBuffer ^> buffer );
	virtual BinaryAssetBuilder::Core::AssetBuffer ^ProcessInstance( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	virtual unsigned int GetAllTypesHash();
	virtual BinaryAssetBuilder::Core::ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId );
};

}
}
