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

	bool IsValidTexture( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, nvImage<rgba_t> &image );
	System::String ^GuessProperFormat( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, bool hasAlpha, nvImage<rgba_t> &image, System::String ^inFormat );
	nvCompressionOptions GetNVCompressionOptions( System::String ^format, bool generateMipMaps );

public:
	~Plugin()
	{
		this->!Plugin();
	}

	!Plugin();

	virtual void Initialize( System::Object ^configSection, BinaryAssetBuilder::Core::TargetPlatform platform );
	virtual void ReInitialize( System::Object ^configSection, BinaryAssetBuilder::Core::TargetPlatform platform );
	void FinalizeTracker( Relo::Tracker &tracker, Endian::EndianHelper &endian, BinaryAssetBuilder::Core::AssetBuffer ^buffer );
	void CompressAndEmbed( Relo::Tracker &tracker, TextureFileData &textureData, nvImage<rgba_t> &image, nvCompressionOptions &options );
	void CompressAndEmbed3D( Relo::Tracker &tracker, TextureFileData &textureData, nvImage<rgba_t> &image, nvCompressionOptions &options );
	void EmbedPCTexture( Relo::Tracker &tracker, TextureFileData &textureData, SimpleBuffer &buffer );
	void EmbedPS3Texture( Relo::Tracker &tracker, TextureFileData &textureData, SimpleBuffer &buffer );
	void EmbedXenonTexture( Relo::Tracker &tracker, TextureFileData &textureData, XenonBundler &theBundler );
	void ProcessTexture( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, TextureFileData &textureData, Relo::Tracker &tracker );
	void HandleTextureType( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, gcroot<BinaryAssetBuilder::Core::AssetBuffer ^> buffer );
	void HandleOnDemandTextureType( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, gcroot<BinaryAssetBuilder::Core::AssetBuffer ^> buffer );
	void HandleTerrainTextureAtlas( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, gcroot<BinaryAssetBuilder::Core::AssetBuffer ^> buffer );
	virtual BinaryAssetBuilder::Core::AssetBuffer ^ProcessInstance( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	virtual unsigned int GetAllTypesHash();
	virtual unsigned int GetVersionNumber();
	virtual BinaryAssetBuilder::Core::ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId );
};

}
}
