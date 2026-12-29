#pragma once
#include "../../AnsiString.h"

using namespace System;
using namespace System::IO;
using namespace System::Runtime::InteropServices;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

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
	static const unsigned int TextureAtlasPluginVersion_PC = 1800;
	static const unsigned int TextureAtlasPluginVersion_Xenon = 1800;
	static const unsigned int TexturePluginVersion_PC = 4200;
	static const unsigned int TexturePluginVersion_Xenon = 4600;
	static BinaryAssetBuilder::Core::Tracer ^_Tracer = BinaryAssetBuilder::Core::Tracer::GetTracer( "TextureCompiler", "Provides Texture Processing" );

	bool IsValidTexture( gcroot<InstanceDeclaration ^> declaration, nvImage<rgba_t> &image )
	{
		if ( image.size() <= 0 )
		{
			_Tracer->TraceWarning( "The loaded image contains no pixel data. {0} will be pink.", declaration->Handle->InstanceName );
			return false;
		}
		if ( !IsPowerOfTwo( image.width() ) || !IsPowerOfTwo( image.height() ) )
		{
			_Tracer->TraceWarning( "Non power of two sized textures not supported. {0} will be pink.", declaration->Handle->InstanceName );
			return false;
		}
		return true;
	}

	String ^GuessProperFormat( gcroot<InstanceDeclaration ^> declaration, bool hasAlpha, nvImage<rgba_t> &image, String ^inFormat )
	{
		if ( inFormat == "D3DFMT_DXT1" && hasAlpha )
		{
			if ( HasConstantAlphaChannel( image ) )
			{
				if ( image[0].a == 255 )
					return inFormat;
				_Tracer->TraceInfo( "Converting to DXT3 because \"{0}\" contains a constant color alpha channel.  DXT3 should be specified in the XML, or the alpha channel should be removed.", declaration->Handle->InstanceName );
				return "D3DFMT_DXT3";
			}
			else if ( Has1BitAlphaChannel( image ) )
			{
				_Tracer->TraceInfo( "Converting to DXT3 because \"{0}\" has a 1 bit alpha channel.  DXT3 should be specified in the XML, or the alpha channel should be removed.", declaration->Handle->InstanceName );
				return "D3DFMT_DXT3";
			}
			else
			{
				_Tracer->TraceInfo( "Converting to DXT5 because \"{0}\" does not have a 1-bit alpha channel.  DXT5 should be specified in the XML, or the alpha channel should be removed.", declaration->Handle->InstanceName );
				return "D3DFMT_DXT5";
			}
		}
		return inFormat;
	}

	nvCompressionOptions GetNVCompressionOptions( String ^format, bool generateMipMaps )
	{
		nvCompressionOptions options;
		if ( format == "D3DFMT_A8R8G8B8" )
			options.textureFormat = k8888;
		else if ( format == "D3DFMT_DXT5" )
			options.textureFormat = kDXT5;
		else if ( format == "D3DFMT_DXT3" )
			options.textureFormat = kDXT3;
		else if ( format == "D3DFMT_DXT1A" )
			options.textureFormat = kDXT1a;
		else if ( format == "D3DFMT_X8R8G8B8" )
			options.textureFormat = kX888;
		else if ( format == "D3DFMT_R5G6B5" )
			options.textureFormat = k565;
		else
			options.textureFormat = kDXT1;

		if ( generateMipMaps )
			options.GenerateMIPMaps( 0 );
		else
			options.DoNotGenerateMIPMaps();
		return options;
	}

public:
	~Plugin()
	{
		this->!Plugin();
	}

	!Plugin()
	{
		if ( g_pD3DDevice )
			g_pD3DDevice->Release();
		if ( g_pD3D )
			g_pD3D->Release();
		delete g_Bundler;
		delete g_Buffer;
		g_pD3DDevice = NULL;
		g_pD3D = NULL;
		g_Bundler = NULL;
		g_Buffer = NULL;
	}

	virtual void Initialize( Object ^configSection, TargetPlatform platform )
	{
		_HashCode = HashProvider::GetTypeHash( GetType() );
		_Platform = platform;

		g_pD3D = Direct3DCreate9( D3D_SDK_VERSION );
		D3DPRESENT_PARAMETERS presentParameters;
		ZeroMemory( &presentParameters, sizeof( presentParameters ) );
		presentParameters.BackBufferWidth = 640;
		presentParameters.BackBufferHeight = 480;
		presentParameters.BackBufferFormat = D3DFMT_A8R8G8B8;
		presentParameters.MultiSampleType = D3DMULTISAMPLE_NONE;
		presentParameters.MultiSampleQuality = 0;
		presentParameters.BackBufferCount = 1;
		presentParameters.EnableAutoDepthStencil = TRUE;
		presentParameters.AutoDepthStencilFormat = D3DFMT_D24S8;
		presentParameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
		presentParameters.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
		if ( g_pD3D )
			g_pD3D->CreateDevice( D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, NULL, 0, &presentParameters, &g_pD3DDevice );

		g_Bundler = new XenonBundler( 102400, 1048576 );
		g_Buffer = new SimpleBuffer( 2097152 );
	}

	void FinalizeTracker( Relo::Tracker &tracker, AssetBuffer ^buffer )
	{
		Relo::Chunk chunk;
		tracker.MakeRelocatable( &chunk );

		buffer->InstanceData = gcnew array<unsigned char>( chunk.InstanceDataSize );
		pin_ptr<unsigned char> instanceData = &buffer->InstanceData[0];
		memcpy( instanceData, chunk.InstanceData, chunk.InstanceDataSize );

		if ( chunk.RelocationDataSize > 0 )
		{
			buffer->RelocationData = gcnew array<unsigned char>( chunk.RelocationDataSize );
			pin_ptr<unsigned char> relocationData = &buffer->RelocationData[0];
			memcpy( relocationData, chunk.RelocationData, chunk.RelocationDataSize );
		}
		else
		{
			buffer->RelocationData = gcnew array<unsigned char>( 0 );
		}

		buffer->ImportsData = gcnew array<unsigned char>( 0 );
	}

	void CompressAndEmbed( Relo::Tracker &tracker, TextureFileData &textureData, nvImage<rgba_t> &image, nvCompressionOptions &options )
	{
		g_Buffer->Reset();
		options.user_data = g_Buffer;
		NV_ERROR_CODE error = nvDDS::nvDXTcompress( image, &options, nvDXTWriteCallback );
		if ( error )
		{
			String ^errorString = Marshal::PtrToStringAnsi( IntPtr( (void *)getErrorString( error ) ) );
			throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::InternalError, "nvDXT Internal Error : " + errorString );
		}
		if ( !g_Buffer->m_Size )
			throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "Texture data has length 0" );
		EmbedPCTexture( tracker, textureData, *g_Buffer );
	}

	void CompressAndEmbed3D( Relo::Tracker &tracker, TextureFileData &textureData, nvImage<rgba_t> &image, nvCompressionOptions &options )
	{
		g_Buffer->Reset();
		options.user_data = g_Buffer;
		options.textureType = kTextureTypeVolumeMap;
		RGBAMipMappedVolumeMap volume;
		CreateVolumeRGBAImage( volume, image );
		NV_ERROR_CODE error = nvDDS::nvDXTcompress( volume, &options, nvDXTWriteCallback );
		if ( error )
		{
			String ^errorString = Marshal::PtrToStringAnsi( IntPtr( (void *)getErrorString( error ) ) );
			throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::InternalError, "nvDXT Internal Error : " + errorString );
		}
		if ( !g_Buffer->m_Size )
			throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "Texture data has length 0" );
		EmbedPCTexture( tracker, textureData, *g_Buffer );
	}

	void EmbedPCTexture( Relo::Tracker &tracker, TextureFileData &textureData, SimpleBuffer &buffer )
	{
		tracker.Push( (char **)&textureData.m_Data, buffer.m_Size );
		textureData.m_DataSize = buffer.m_Size;
		memcpy( textureData.m_Data, buffer.m_Data, buffer.m_Size );
		tracker.Pop();
	}

	void EmbedXenonTexture( Relo::Tracker &tracker, TextureFileData &textureData, XenonBundler &theBundler )
	{
		textureData.m_DataSize = ReverseEndianness( sizeof( XenonTextureData ) );
		tracker.Push( (char **)&textureData.m_Data, sizeof( XenonTextureData ) );
		XenonTextureData *xenonData = (XenonTextureData *)textureData.m_Data;
		xenonData->m_Header.m_DataSize = ReverseEndianness( theBundler.m_dwHeaderSize );
		xenonData->m_Data.m_DataSize = ReverseEndianness( theBundler.m_dwDataSize );

		unsigned char *headerData = NULL;
		tracker.Push( (char **)&xenonData->m_Header.m_Data, theBundler.m_dwHeaderSize );
		memcpy( xenonData->m_Header.m_Data, theBundler.m_pHeaderData, theBundler.m_dwHeaderSize );
		tracker.Pop();

		tracker.Push( (char **)&xenonData->m_Data.m_Data, theBundler.m_dwDataSize );
		memcpy( xenonData->m_Data.m_Data, theBundler.m_pData, theBundler.m_dwDataSize );
		tracker.Pop();
		tracker.Pop();
	}

	static bool ParseBoolean( String ^value )
	{
		return value == "1" || ( value != "0" && Boolean::Parse( value ) );
	}

	void ProcessTexture( gcroot<InstanceDeclaration ^> declaration, TextureFileData &textureData, Relo::Tracker &tracker )
	{
		String ^fileName = declaration->XmlNode->Attributes["File"]->Value;
		bool isDDS = fileName->EndsWith( ".dds", StringComparison::OrdinalIgnoreCase );
		if ( !File::Exists( fileName ) )
			throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture file '{0}' does not exist.", fileName );

		textureData.m_DataSize = 0;
		textureData.m_Data = NULL;

		String ^outputFormat = declaration->Node->Attributes["OutputFormat"]->Value;
		String ^format;
		if ( outputFormat == "A8R8G8B8" )
			format = "D3DFMT_A8R8G8B8";
		else if ( outputFormat == "DXT1" )
			format = "D3DFMT_DXT1";
		else if ( outputFormat == "DXT1A" )
			format = "D3DFMT_DXT1A";
		else if ( outputFormat == "DXT3" )
			format = "D3DFMT_DXT3";
		else if ( outputFormat == "DXT5" )
			format = "D3DFMT_DXT5";
		else if ( outputFormat == "X8R8G8B8" )
			format = "D3DFMT_X8R8G8B8";
		else if ( outputFormat == "R5G6B5" )
			format = "D3DFMT_R5G6B5";

		AnsiString pathText( fileName );
		const char *path = pathText.Get();
		bool generateMipMaps = ParseBoolean( declaration->Node->Attributes["GenerateMipMaps"]->Value );
		String ^type = declaration->Node->Attributes["Type"]->Value;
		bool allowAutomaticResize = ParseBoolean( declaration->Node->Attributes["AllowAutomaticResize"]->Value );

		if ( _Platform == TargetPlatform::Xbox360 )
		{
			unsigned int levels = generateMipMaps ? 2 : 1;
			if ( format == "D3DFMT_DXT1A" )
				format = "D3DFMT_DXT1";
			if ( isDDS )
			{
				if ( FAILED( g_Bundler->ProcessDDS( path, g_pD3DDevice ) ) )
					throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture could not be converted for the Xbox 360." );
				EmbedXenonTexture( tracker, textureData, *g_Bundler );
			}
			else
			{
				nvImage<rgba_t> image;
				bool hasAlpha;
				LoadImage( image, hasAlpha, path );
				if ( IsValidTexture( declaration, image ) )
				{
					format = GuessProperFormat( declaration, hasAlpha, image, format );
					AnsiString xenonFormatText( format );
					const char *xenonFormat = xenonFormatText.Get();
					if ( type == "VolumeTexture" )
					{
						if ( image.width() % image.height() )
							throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture's width is not a direct multiple of the height.  Cannot process it as a 3D texture." );
						if ( FAILED( g_Bundler->Process3DTexture( image, xenonFormat, levels ) ) )
							throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture could not be converted for the Xbox 360." );
					}
					else if ( type == "CubeTexture" )
					{
						throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::InvalidArgument, "CubeTexture is not currently supported.  Create the cube texture as a DDS with the D3D Texture tool in the meantime." );
					}
					else if ( type == "StandardTexture" )
					{
						if ( allowAutomaticResize )
						{
							unsigned int width = image.width();
							unsigned int height = image.height();
							if ( width > 256 || height > 256 )
							{
								while ( width > 256 || height > 256 )
								{
									width = width > 1 ? width / 2 : 1;
									height = height > 1 ? height / 2 : 1;
								}
								_Tracer->TraceInfo( "Resizing the image from {0}x{1} to {2}x{3} on the Xenon only.  Specify the 'AllowAutomaticResize' field in the texture XML to override this behavior.", image.width(), image.height(), width, height );
							}
						}
						if ( FAILED( g_Bundler->Process2DTexture( image, xenonFormat, allowAutomaticResize, levels ) ) )
							throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture could not be converted for the Xbox 360." );
					}
					EmbedXenonTexture( tracker, textureData, *g_Bundler );
				}
			}
		}
		else if ( isDDS )
		{
			array<unsigned char> ^data = File::ReadAllBytes( fileName );
			if ( !data->Length )
				throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "Texture file has length 0" );
			textureData.m_DataSize = data->Length;
			tracker.Push( (char **)&textureData.m_Data, textureData.m_DataSize );
			pin_ptr<unsigned char> pinnedData = &data[0];
			memcpy( textureData.m_Data, pinnedData, textureData.m_DataSize );
			tracker.Pop();
		}
		else
		{
			nvImage<rgba_t> image;
			bool hasAlpha;
			LoadImage( image, hasAlpha, path );
			if ( IsValidTexture( declaration, image ) )
			{
				format = GuessProperFormat( declaration, hasAlpha, image, format );
				nvCompressionOptions options = GetNVCompressionOptions( format, generateMipMaps );
				if ( type == "VolumeTexture" )
					CompressAndEmbed3D( tracker, textureData, image, options );
				else if ( type == "CubeTexture" )
					throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::InvalidArgument, "CubeTexture is not currently supported.  Create the cube texture as a DDS with the D3D Texture tool in the meantime." );
				else if ( type == "StandardTexture" )
					CompressAndEmbed( tracker, textureData, image, options );
			}
		}
	}

	void HandleTextureType( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
	{
		bool isBigEndian = _Platform == TargetPlatform::Xbox360;
		Marshaler::INode *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		SageBinaryData::Texture *texture;
		Relo::Tracker tracker( &texture, isBigEndian );
		Marshaler::Marshal( node, *texture, tracker );
		ProcessTexture( declaration, texture->m_TextureData, tracker );
		FinalizeTracker( tracker, buffer );
	}

	void HandleOnDemandTextureType( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
	{
		bool isBigEndian = _Platform == TargetPlatform::Xbox360;
		Marshaler::INode *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		SageBinaryData::OnDemandTexture *texture;
		Relo::Tracker tracker( &texture, isBigEndian );
		Marshaler::Marshal( node, *texture, tracker );

		TextureFileData *textureData;
		Relo::Tracker textureTracker( &textureData, isBigEndian );
		ProcessTexture( declaration, *textureData, textureTracker );
		gcroot<AssetBuffer ^> customData = gcnew AssetBuffer();
		FinalizeTracker( textureTracker, customData );

		FileStream ^stream = File::Create( declaration->CustomDataPath );
		unsigned int relocationDataSize = textureTracker.ByteSwapped( customData->RelocationData->Length );
		AssetStream::AssetHeader header;
		memset( &header, 0, sizeof( header ) );
		header.Id.InstanceId = textureTracker.ByteSwapped( declaration->Handle->InstanceId );
		header.Id.TypeId = textureTracker.ByteSwapped( declaration->Handle->TypeId );
		header.TypeHash = textureTracker.ByteSwapped( declaration->Handle->TypeHash );
		header.InstanceHash = textureTracker.ByteSwapped( declaration->Handle->InstanceHash );
		header.InstanceDataSize = textureTracker.ByteSwapped( customData->InstanceData->Length );
		header.RelocationDataSize = textureTracker.ByteSwapped( customData->RelocationData->Length );
		header.ImportsDataSize = textureTracker.ByteSwapped( customData->ImportsData->Length );

		array<unsigned char> ^data = gcnew array<unsigned char>( sizeof( AssetStream::AssetHeader ) );
		pin_ptr<unsigned char> pinnedData = &data[0];
		memcpy( pinnedData, &header, sizeof( AssetStream::AssetHeader ) );
		stream->Write( data, 0, data->Length );
		stream->Write( customData->InstanceData, 0, customData->InstanceData->Length );
		stream->Write( customData->RelocationData, 0, customData->RelocationData->Length );
		stream->Close();

		FinalizeTracker( tracker, buffer );
	}

	void HandleTerrainTextureAtlas( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
	{
		bool isBigEndian = _Platform == TargetPlatform::Xbox360;
		Marshaler::INode *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		SageBinaryData::TerrainTextureAtlas *atlas;
		Relo::Tracker tracker( &atlas, false );
		SageBinaryData::TerrainTextureAtlasRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime, isBigEndian );
		Marshaler::Marshal( node, *atlas, tracker );
		TexturePacker packer( atlas );
		if ( packer.Textures.empty() )
		{
			FinalizeTracker( runtimeTracker, buffer );
			return;
		}
		if ( !packer.PackTextures() )
			throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "TexturePacker::PackTextures failed for some unknown reason." );

		if ( _Platform == TargetPlatform::Xbox360 )
		{
			if ( packer.BaseImage )
			{
				if ( FAILED( g_Bundler->Process2DTexture( *packer.BaseImage, "D3DFMT_DXT5", false, 3 ) ) )
					throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture could not be converted for the Xbox 360." );
				EmbedXenonTexture( runtimeTracker, runtime->m_BaseTextureData, *g_Bundler );
			}
			if ( packer.NormalImage )
			{
				nvImage<rgba_t> *normalImage = packer.NormalImage;
				if ( FAILED( g_Bundler->Process2DTexture( *normalImage, "D3DFMT_DXT1", false, 3 ) ) )
					throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture could not be converted for the Xbox 360." );
				EmbedXenonTexture( runtimeTracker, runtime->m_NormalTextureData, *g_Bundler );
			}
		}
		else
		{
			nvCompressionOptions baseOptions;
			baseOptions.textureFormat = kDXT5;
			baseOptions.numMipMapsToWrite = 5;
			CompressAndEmbed( runtimeTracker, runtime->m_BaseTextureData, *packer.BaseImage, baseOptions );
			if ( packer.NormalImage )
			{
				nvCompressionOptions normalOptions;
				normalOptions.textureFormat = k555;
				normalOptions.numMipMapsToWrite = 5;
				nvImage<rgba_t> *normalImage = packer.NormalImage;
				CompressAndEmbed( runtimeTracker, runtime->m_NormalTextureData, *normalImage, normalOptions );
			}
		}

		std::vector<TexturePacker::Texture *> &textures = packer.GetTextures();
		runtimeTracker.Push( &runtime->m_Tile.m_items, textures.size() );
		runtime->m_Tile.m_count = runtimeTracker.ByteSwapped( textures.size() );
		for ( unsigned int i = 0; i < textures.size(); i++ )
		{
			TexturePacker::Texture *texture = textures[i];
			SageBinaryData::TerrainTextureTileRuntime &tile = runtime->m_Tile.m_items[i];
			tile.m_TextureID = runtimeTracker.ByteSwapped( texture->Id );
			tile.m_UpperLeftX = runtimeTracker.ByteSwapped( texture->UpperLeftX );
			tile.m_UpperLeftY = runtimeTracker.ByteSwapped( texture->UpperLeftY );
			tile.m_BottomRightX = runtimeTracker.ByteSwapped( texture->BottomRightX );
			tile.m_BottomRightY = runtimeTracker.ByteSwapped( texture->BottomRightY );
		}
		runtimeTracker.Pop();
		FinalizeTracker( runtimeTracker, buffer );
	}

	virtual AssetBuffer ^ProcessInstance( InstanceDeclaration ^declaration )
	{
		AssetBuffer ^buffer = gcnew AssetBuffer();
		switch ( declaration->Handle->TypeId )
		{
		case SageBinaryData::Texture::TypeId:
			HandleTextureType( declaration, buffer );
			break;
		case SageBinaryData::OnDemandTexture::TypeId:
			HandleOnDemandTextureType( declaration, buffer );
			break;
		case SageBinaryData::TerrainTextureAtlas::TypeId:
			HandleTerrainTextureAtlas( declaration, buffer );
			break;
		default:
			Console::WriteLine( "Warning: Couldn't process {0}. No matching handler found.", declaration );
			return nullptr;
		}
		return buffer;
	}

	virtual unsigned int GetAllTypesHash()
	{
		return SageBinaryData::AllTypesHash;
	}

	virtual ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId )
	{
		ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
		information->HasCustomData = false;
		information->TypeId = typeId;
		switch ( typeId )
		{
		case SageBinaryData::Texture::TypeId:
			if ( _Platform == TargetPlatform::Xbox360 )
				information->ProcessingHash = SageBinaryData::Texture::TypeHash ^ TexturePluginVersion_Xenon;
			else
				information->ProcessingHash = SageBinaryData::Texture::TypeHash ^ TexturePluginVersion_PC;
			information->TypeHash = SageBinaryData::Texture::TypeHash;
			information->TypeName = gcnew String( SageBinaryData::Texture::TypeName );
			break;
		case SageBinaryData::OnDemandTexture::TypeId:
			if ( _Platform == TargetPlatform::Xbox360 )
				information->ProcessingHash = SageBinaryData::OnDemandTexture::TypeHash ^ TexturePluginVersion_Xenon;
			else
				information->ProcessingHash = SageBinaryData::OnDemandTexture::TypeHash ^ TexturePluginVersion_PC;
			information->HasCustomData = true;
			information->TypeHash = SageBinaryData::OnDemandTexture::TypeHash;
			information->TypeName = gcnew String( SageBinaryData::OnDemandTexture::TypeName );
			break;
		case SageBinaryData::TerrainTextureAtlas::TypeId:
			if ( _Platform == TargetPlatform::Xbox360 )
				information->ProcessingHash = SageBinaryData::TerrainTextureAtlasRuntime::TypeHash ^ TextureAtlasPluginVersion_Xenon;
			else
				information->ProcessingHash = SageBinaryData::TerrainTextureAtlasRuntime::TypeHash ^ TextureAtlasPluginVersion_PC;
			information->TypeHash = SageBinaryData::TerrainTextureAtlas::TypeHash;
			information->TypeName = gcnew String( SageBinaryData::TerrainTextureAtlas::TypeName );
			break;
		}
		return information;
	}
};

}
}
