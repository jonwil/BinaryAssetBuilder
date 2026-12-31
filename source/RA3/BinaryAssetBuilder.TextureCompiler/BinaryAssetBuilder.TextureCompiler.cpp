#include "Stdafx.h"
#include "../../AnsiString.h"
#include <msclr/auto_handle.h>
#include "XmlNode.h"
#include <EASTL/vector.h>
#include <dxtlib/dxtlib.h>
#include <CompressDXT.h>
#include "Marshaler.h"
#include "SageBinaryData.cpp"
#include "SageBinaryDataEnums.cpp"
#include "Marshaler.cpp"
#include "SageBinaryDataMarshal.cpp"
#pragma unmanaged
#include "Xenon/XenonBundler.h"
#include <d3d9.h>
#include <d3dx9.h>
#include <xgraphics.h>
#include "Xenon/SimpleBuffer.h"
#pragma managed
#include "../../BinaryAssetBuilder.Utility/AssetStream.h"

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

static Direct3D *g_pD3D;
static D3DDevice *g_pD3DDevice;
static XenonBundler *g_Bundler;

}
}

#include "TextureUtils.cpp"
#include "TexturePacker.cpp"

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

NV_ERROR_CODE nvDXTWriteCallback( const void *buffer, size_t count, const MIPMapData *mipMapData, void *userData )
{
	SimpleBuffer *simpleBuffer = (SimpleBuffer *)userData;
	simpleBuffer->Append( buffer, count );
	return NV_OK;
}

}
}

#include "Plugin.h"

using namespace System;
using namespace System::IO;
using namespace System::Runtime::InteropServices;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

bool Plugin::IsValidTexture( gcroot<InstanceDeclaration ^> declaration, nvImage<rgba_t> &image )
{
	if ( image.size() <= 0 )
	{
		_Tracer->TraceWarning( "The loaded image contains no pixel data. {0} will be pink.", declaration->Handle->InstanceName );
		return false;
	}
	if ( image.size() * sizeof( rgba_t ) >= 67108864 )
	{
		_Tracer->TraceWarning( "The loaded image {0} is larger than the compression buffer, which is unsafe. {0} will be pink.", declaration->Handle->InstanceName );
		return false;
	}
	if ( !IsPowerOfTwo( image.width() ) || !IsPowerOfTwo( image.height() ) )
	{
		_Tracer->TraceWarning( "Non power of two sized textures not supported. {0} will be pink.", declaration->Handle->InstanceName );
		return false;
	}
	return true;
}

String ^Plugin::GuessProperFormat( gcroot<InstanceDeclaration ^> declaration, bool hasAlpha, nvImage<rgba_t> &image, String ^inFormat )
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

nvCompressionOptions Plugin::GetNVCompressionOptions( String ^format, bool generateMipMaps )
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
	{
		if ( _Platform == TargetPlatform::PlayStation3 )
			options.GenerateMIPMaps( 3 );
		else
			options.GenerateMIPMaps( 0 );
	}
	else
	{
		options.DoNotGenerateMIPMaps();
	}
	return options;
}

Plugin::!Plugin()
{
	if ( g_pD3DDevice )
		g_pD3DDevice->Release();
	if ( g_pD3D )
		g_pD3D->Release();
	delete g_Bundler;
	g_pD3DDevice = NULL;
	g_pD3D = NULL;
	g_Bundler = NULL;
}

void Plugin::Initialize( Object ^configSection, TargetPlatform platform )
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
}

void Plugin::FinalizeTracker( Relo::Tracker &tracker, Endian::EndianHelper &endian, AssetBuffer ^buffer )
{
	Relo::Chunk chunk;
	tracker.MakeRelocatable( &chunk, endian, 0 );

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

void Plugin::CompressAndEmbed( Relo::Tracker &tracker, TextureFileData &textureData, nvImage<rgba_t> &image, nvCompressionOptions &options )
{
	SimpleBuffer buffer( 2097152 );
	options.user_data = &buffer;
	NV_ERROR_CODE error = CompressDXT( image, &options, nvDXTWriteCallback );
	if ( error )
	{
		String ^errorString = Marshal::PtrToStringAnsi( IntPtr( (void *)getErrorString( error ) ) );
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::InternalError, "nvDXT Internal Error : " + errorString );
	}
	if ( !buffer.m_Size )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "Texture data has length 0" );
	if ( _Platform == TargetPlatform::PlayStation3 )
		EmbedPS3Texture( tracker, textureData, buffer );
	else
		EmbedPCTexture( tracker, textureData, buffer );
}

void Plugin::CompressAndEmbed3D( Relo::Tracker &tracker, TextureFileData &textureData, nvImage<rgba_t> &image, nvCompressionOptions &options )
{
	SimpleBuffer buffer( 2097152 );
	options.user_data = &buffer;
	RGBAMipMappedVolumeMap volume;
	CreateVolumeRGBAImage( volume, image );
	NV_ERROR_CODE error = CompressDXT( volume, &options, nvDXTWriteCallback );
	if ( error )
	{
		String ^errorString = Marshal::PtrToStringAnsi( IntPtr( (void *)getErrorString( error ) ) );
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::InternalError, "nvDXT Internal Error : " + errorString );
	}
	if ( !buffer.m_Size )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "Texture data has length 0" );
	if ( _Platform == TargetPlatform::PlayStation3 )
		EmbedPS3Texture( tracker, textureData, buffer );
	else
		EmbedPCTexture( tracker, textureData, buffer );
}

void Plugin::EmbedPCTexture( Relo::Tracker &tracker, TextureFileData &textureData, SimpleBuffer &buffer )
{
	tracker.Push( (unsigned char **)&textureData.m_Data, buffer.m_Size );
	textureData.m_DataSize = buffer.m_Size;
	memcpy( textureData.m_Data, buffer.m_Data, buffer.m_Size );
	tracker.Pop();
}

void Plugin::EmbedPS3Texture( Relo::Tracker &tracker, TextureFileData &textureData, SimpleBuffer &buffer )
{
	tracker.Push( (unsigned char **)&textureData.m_Data, buffer.m_Size );
	textureData.m_DataSize = ReverseEndianness( buffer.m_Size );
	Tracer::WriteLine( "EmbedPS3Texture reverse endian" );
	memcpy( textureData.m_Data, buffer.m_Data, buffer.m_Size );
	tracker.Pop();
}

void Plugin::EmbedXenonTexture( Relo::Tracker &tracker, TextureFileData &textureData, XenonBundler &theBundler )
{
	textureData.m_DataSize = ReverseEndianness( sizeof( XenonTextureData ) );
	tracker.Push( (unsigned char **)&textureData.m_Data, sizeof( XenonTextureData ) );
	XenonTextureData *xenonData = (XenonTextureData *)textureData.m_Data;
	xenonData->m_Header.m_DataSize = ReverseEndianness( theBundler.m_dwHeaderSize );
	xenonData->m_Data.m_DataSize = ReverseEndianness( theBundler.m_dwDataSize );

	tracker.Push( (unsigned char **)&xenonData->m_Header.m_Data, theBundler.m_dwHeaderSize );
	memcpy( xenonData->m_Header.m_Data, theBundler.m_pHeaderData, theBundler.m_dwHeaderSize );
	tracker.Pop();

	tracker.Push( (unsigned char **)&xenonData->m_Data.m_Data, theBundler.m_dwDataSize );
	memcpy( xenonData->m_Data.m_Data, theBundler.m_pData, theBundler.m_dwDataSize );
	tracker.Pop();
	tracker.Pop();
}

static bool ParseBoolean( String ^value )
{
	return value == "1" || ( value != "0" && Boolean::Parse( value ) );
}

// Leaves the image to the completion if it has to be compressed.
void Plugin::ProcessTexture( TextureCompletion ^completion )
{
	InstanceDeclaration ^declaration = completion->m_Declaration;
	TextureFileData &textureData = *completion->m_TextureData;
	Relo::Tracker &tracker = completion->m_CustomDataTracker ? *completion->m_CustomDataTracker : *completion->m_Tracker;
	String ^format;
	String ^fileName = declaration->XmlNode->Attributes["File"]->Value;
	bool isDDS = fileName->EndsWith( ".dds", StringComparison::OrdinalIgnoreCase );
	if ( !File::Exists( fileName ) )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture file '{0}' does not exist.", fileName );

	textureData.m_DataSize = 0;
	textureData.m_Data = NULL;

	String ^outputFormat = declaration->Node->Attributes["OutputFormat"]->Value;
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

	if ( _Platform == TargetPlatform::PlayStation3 && format != "D3DFMT_DXT1" && format != "D3DFMT_DXT1A" && format != "D3DFMT_DXT5" && format != "D3DFMT_DXT3" )
		Tracer::WriteLine( "ProcessTexture PS3 Texture {0} forceformat {1}.", declaration, format );

	bool generateMipMaps = ParseBoolean( declaration->Node->Attributes["GenerateMipMaps"]->Value );
	String ^type = declaration->Node->Attributes["Type"]->Value;
	bool allowAutomaticResize = ParseBoolean( declaration->Node->Attributes["AllowAutomaticResize"]->Value );

	if ( _Platform == TargetPlatform::Xbox360 )
	{
		unsigned int levels = generateMipMaps ? 6 : 1;
		if ( format == "D3DFMT_DXT1A" )
			format = "D3DFMT_DXT1";
		if ( isDDS )
		{
			pin_ptr<const wchar_t> path = PtrToStringChars( GetExtendedPath( fileName ) );
			if ( FAILED( g_Bundler->ProcessDDS( path, g_pD3DDevice ) ) )
				throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture could not be converted for the Xbox 360." );
			EmbedXenonTexture( tracker, textureData, *g_Bundler );
		}
		else
		{
			nvImage<rgba_t> image;
			bool hasAlpha;
			LoadImage( image, hasAlpha, fileName );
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
							_Tracer->TraceInfo( "Resizing the image from {0}x{1} to {2}x{3} on the Xenon.  Specify the 'AllowAutomaticResize' field in the texture XML to override this behavior.", image.width(), image.height(), width, height );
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
		if ( data->Length < 128 || BitConverter::ToUInt32( data, 0 ) != MAKEFOURCC( 'D', 'D', 'S', ' ' ) || BitConverter::ToUInt32( data, 4 ) != 124 )
			_Tracer->TraceWarning( "The texture file '{0}' is not a valid DDS file. The game cannot show {1}.", fileName, declaration->Handle->InstanceName );
		textureData.m_DataSize = data->Length;
		tracker.Push( (char **)&textureData.m_Data, textureData.m_DataSize );
		pin_ptr<unsigned char> pinnedData = &data[0];
		memcpy( textureData.m_Data, pinnedData, textureData.m_DataSize );
		if ( _Platform == TargetPlatform::PlayStation3 )
		{
			textureData.m_DataSize = ReverseEndianness( textureData.m_DataSize );
			Tracer::WriteLine( "is DDS PS3 reverse endian" );
		}
		tracker.Pop();
	}
	else
	{
		completion->m_Image = new nvImage<rgba_t>();
		nvImage<rgba_t> &image = *completion->m_Image;
		bool hasAlpha;
		LoadImage( image, hasAlpha, fileName );
		bool isValid = IsValidTexture( declaration, image );
		if ( isValid )
		{
			format = GuessProperFormat( declaration, hasAlpha, image, format );
			completion->m_Options = new nvCompressionOptions( GetNVCompressionOptions( format, generateMipMaps ) );
			if ( type == "VolumeTexture" )
			{
				completion->m_Options->textureType = kTextureTypeVolumeMap;
			}
			else if ( type == "CubeTexture" )
			{
				if ( _Platform == TargetPlatform::PlayStation3 )
					Tracer::WriteLine( "CubeTexture unhandled" );
				throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::InvalidArgument, "CubeTexture is not currently supported.  Create the cube texture as a DDS with the D3D Texture tool in the meantime." );
			}
			else if ( type == "StandardTexture" )
			{
				if ( _Platform == TargetPlatform::PlayStation3 )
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
							completion->m_Options->PreScaleImage( (float)width, (float)height, kMipFilterCubic );
							_Tracer->TraceInfo( "Resizing the image from {0}x{1} to {2}x{3} on the PS3.  Specify the 'AllowAutomaticResize' field in the texture XML to override this behavior.", image.width(), image.height(), width, height );
						}
					}
					Tracer::WriteLine( "PS3 StandardTexture, Resize, CompressAndEmbed" );
				}
			}
			else
			{
				isValid = false;
			}
		}
		if ( !isValid )
		{
			delete completion->m_Image;
			completion->m_Image = NULL;
		}
	}
}

void Plugin::HandleTextureType( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
{
	bool isBigEndian = _Platform == TargetPlatform::Win32 ? false : true;
	msclr::auto_handle<TextureCompletion> completion( gcnew TextureCompletion( this, declaration, buffer ) );
	Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
	Marshaler::NodeHolder holder( node );
	SageBinaryData::Texture *texture;
	completion->m_Tracker = new Relo::Tracker( &texture );
	Endian::EndianHelper endian( isBigEndian );
	Marshaler::Marshal( node, *texture, *completion->m_Tracker );
	Marshaler::EndianCorrect( *texture, endian );
	completion->m_TextureData = &texture->m_TextureData;
	CompileTexture( completion );
}

void Plugin::HandleOnDemandTextureType( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
{
	bool isBigEndian = _Platform == TargetPlatform::Win32 ? false : true;
	msclr::auto_handle<TextureCompletion> completion( gcnew TextureCompletion( this, declaration, buffer ) );
	Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
	Marshaler::NodeHolder holder( node );
	SageBinaryData::OnDemandTexture *texture;
	completion->m_Tracker = new Relo::Tracker( &texture );
	Endian::EndianHelper endian( isBigEndian );
	Marshaler::Marshal( node, *texture, *completion->m_Tracker );
	Marshaler::EndianCorrect( *texture, endian );
	TextureFileData *textureData;
	completion->m_CustomDataTracker = new Relo::Tracker( &textureData );
	completion->m_TextureData = textureData;
	CompileTexture( completion );
}

void Plugin::CompileTexture( msclr::auto_handle<TextureCompletion> %completion )
{
	ProcessTexture( completion.get() );
	if ( completion->m_Image )
	{
		// Four bytes of a pixel for the image and as many for the result.
		completion->MemorySize = completion->m_Image->size() * 8ll;
		completion->WorkingMemorySize = GetCompressionMemorySize( *completion->m_Image, *completion->m_Options );
		completion->m_Buffer->Completion = completion.release();
	}
	else
	{
		completion->Run();
	}
}

void Plugin::CompleteTexture( TextureCompletion ^completion )
{
	Endian::EndianHelper endian( _Platform == TargetPlatform::Win32 ? false : true );
	if ( completion->m_Image )
	{
		Relo::Tracker &tracker = completion->m_CustomDataTracker ? *completion->m_CustomDataTracker : *completion->m_Tracker;
		if ( completion->m_Options->textureType == kTextureTypeVolumeMap )
		{
			CompressAndEmbed3D( tracker, *completion->m_TextureData, *completion->m_Image, *completion->m_Options );
			if ( _Platform == TargetPlatform::PlayStation3 )
				Tracer::WriteLine( "VolumeTexture CompressAndEmbed3D" );
		}
		else
		{
			CompressAndEmbed( tracker, *completion->m_TextureData, *completion->m_Image, *completion->m_Options );
		}
		delete completion->m_Image;
		completion->m_Image = NULL;
	}
	if ( completion->m_CustomDataTracker )
		WriteCustomData( completion->m_Declaration, *completion->m_CustomDataTracker, endian );
	FinalizeTracker( *completion->m_Tracker, endian, completion->m_Buffer );
}

void Plugin::WriteCustomData( InstanceDeclaration ^declaration, Relo::Tracker &textureTracker, Endian::EndianHelper &endian )
{
	AssetBuffer ^customData = gcnew AssetBuffer();
	FinalizeTracker( textureTracker, endian, customData );

	FileStream ^stream = File::Create( declaration->CustomDataPath );
	unsigned int relocationDataSize = endian.EndianToPlatform( customData->RelocationData->Length );
	AssetStream::AssetHeader header;
	memset( &header, 0, sizeof( header ) );
	header.Id.InstanceId = endian.EndianToPlatform( declaration->Handle->InstanceId );
	header.Id.TypeId = endian.EndianToPlatform( declaration->Handle->TypeId );
	header.TypeHash = endian.EndianToPlatform( declaration->Handle->TypeHash );
	header.InstanceHash = endian.EndianToPlatform( declaration->Handle->InstanceHash );
	header.InstanceDataSize = endian.EndianToPlatform( customData->InstanceData->Length );
	header.RelocationDataSize = endian.EndianToPlatform( customData->RelocationData->Length );
	header.ImportsDataSize = endian.EndianToPlatform( customData->ImportsData->Length );

	array<unsigned char> ^data = gcnew array<unsigned char>( sizeof( AssetStream::AssetHeader ) );
	pin_ptr<unsigned char> pinnedData = &data[0];
	memcpy( pinnedData, &header, sizeof( AssetStream::AssetHeader ) );
	stream->Write( data, 0, data->Length );
	stream->Write( customData->InstanceData, 0, customData->InstanceData->Length );
	stream->Write( customData->RelocationData, 0, customData->RelocationData->Length );
	stream->Close();
}

void Plugin::HandleTerrainTextureAtlas( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
{
	bool isBigEndian = _Platform == TargetPlatform::Win32 ? false : true;
	Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
	Marshaler::NodeHolder holder( node );
	SageBinaryData::TerrainTextureAtlas *atlas;
	Relo::Tracker tracker( &atlas );
	SageBinaryData::TerrainTextureAtlasRuntime *runtime;
	Relo::Tracker runtimeTracker( &runtime );
	Endian::EndianHelper endian( isBigEndian );
	Marshaler::Marshal( node, *atlas, tracker );
	TexturePacker packer( atlas, declaration->Node );
	if ( packer.Textures.empty() )
	{
		FinalizeTracker( runtimeTracker, endian, buffer );
		return;
	}
	if ( !packer.PackTextures() )
		throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "TexturePacker::PackTextures failed for some unknown reason." );

	if ( _Platform == TargetPlatform::Xbox360 )
	{
		if ( FAILED( g_Bundler->Process2DTexture( *packer.BaseImage, "D3DFMT_DXT5", false, 3 ) ) )
			throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture could not be converted for the Xbox 360." );
		EmbedXenonTexture( runtimeTracker, runtime->m_BaseTextureData, *g_Bundler );
		if ( packer.NormalImage )
		{
			if ( FAILED( g_Bundler->Process2DTexture( *packer.NormalImage, "D3DFMT_DXT1", false, 3 ) ) )
				throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture could not be converted for the Xbox 360." );
			EmbedXenonTexture( runtimeTracker, runtime->m_NormalTextureData, *g_Bundler );
		}
	}
	else if ( _Platform == TargetPlatform::PlayStation3 )
	{
		nvCompressionOptions baseOptions;
		baseOptions.textureFormat = kDXT5;
		baseOptions.numMipMapsToWrite = 2;
		CompressAndEmbed( runtimeTracker, runtime->m_BaseTextureData, *packer.BaseImage, baseOptions );
		if ( packer.NormalImage )
		{
			nvCompressionOptions normalOptions;
			normalOptions.textureFormat = kDXT1;
			normalOptions.numMipMapsToWrite = 2;
			CompressAndEmbed( runtimeTracker, runtime->m_NormalTextureData, *packer.NormalImage, normalOptions );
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
			CompressAndEmbed( runtimeTracker, runtime->m_NormalTextureData, *packer.NormalImage, normalOptions );
		}
	}

	runtimeTracker.Push( &runtime->m_Tile.m_items, packer.Textures.size() );
	runtime->m_Tile.m_count = endian.EndianToPlatform( packer.Textures.size() );
	for ( unsigned int i = 0; i < packer.Textures.size(); i++ )
	{
		TexturePacker::Texture *texture = packer.Textures[i];
		SageBinaryData::TerrainTextureTileRuntime &tile = runtime->m_Tile.m_items[i];
		tile.m_TextureID = texture->Id;
		tile.m_UpperLeftX = texture->UpperLeftX;
		tile.m_UpperLeftY = texture->UpperLeftY;
		tile.m_BottomRightX = texture->BottomRightX;
		tile.m_BottomRightY = texture->BottomRightY;
		Marshaler::EndianCorrect( tile, endian );
	}
	runtimeTracker.Pop();
	FinalizeTracker( runtimeTracker, endian, buffer );
}

AssetBuffer ^Plugin::ProcessInstance( InstanceDeclaration ^declaration )
{
	AssetBuffer ^buffer = gcnew AssetBuffer();
	try
	{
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
			Tracer::WriteLine( "Warning: Couldn't process {0}. No matching handler found.", declaration );
			return nullptr;
		}
	}
	catch ( const char *error )
	{
		String ^errorString = Marshal::PtrToStringAnsi( IntPtr( (void *)error ) );
		throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Xenon error: " + errorString );
	}
	return buffer;
}

unsigned int Plugin::GetAllTypesHash()
{
	return SageBinaryData::AllTypesHash;
}

ExtendedTypeInformation ^Plugin::GetExtendedTypeInformation( unsigned int typeId )
{
	ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
	information->HasCustomData = false;
	information->TypeId = typeId;
	switch ( typeId )
	{
	case SageBinaryData::Texture::TypeId:
		if ( _Platform == TargetPlatform::Xbox360 )
			information->ProcessingHash = SageBinaryData::Texture::TypeHash ^ TexturePluginVersion_Xenon;
		else if ( _Platform == TargetPlatform::PlayStation3 )
			information->ProcessingHash = SageBinaryData::Texture::TypeHash ^ TexturePluginVersion_PS3;
		else
			information->ProcessingHash = SageBinaryData::Texture::TypeHash ^ TexturePluginVersion_PC;
		information->TypeHash = SageBinaryData::Texture::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::Texture::TypeName );
		break;
	case SageBinaryData::OnDemandTexture::TypeId:
		if ( _Platform == TargetPlatform::Xbox360 )
			information->ProcessingHash = SageBinaryData::OnDemandTexture::TypeHash ^ TexturePluginVersion_Xenon;
		else if ( _Platform == TargetPlatform::PlayStation3 )
			information->ProcessingHash = SageBinaryData::OnDemandTexture::TypeHash ^ TexturePluginVersion_PS3;
		else
			information->ProcessingHash = SageBinaryData::OnDemandTexture::TypeHash ^ TexturePluginVersion_PC;
		information->HasCustomData = true;
		information->TypeHash = SageBinaryData::OnDemandTexture::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::OnDemandTexture::TypeName );
		break;
	case SageBinaryData::TerrainTextureAtlas::TypeId:
		if ( _Platform == TargetPlatform::Xbox360 )
			information->ProcessingHash = SageBinaryData::TerrainTextureAtlasRuntime::TypeHash ^ TextureAtlasPluginVersion_Xenon;
		else if ( _Platform == TargetPlatform::PlayStation3 )
			information->ProcessingHash = SageBinaryData::TerrainTextureAtlasRuntime::TypeHash ^ TextureAtlasPluginVersion_PS3;
		else
			information->ProcessingHash = SageBinaryData::TerrainTextureAtlasRuntime::TypeHash ^ TextureAtlasPluginVersion_PC;
		information->TypeHash = SageBinaryData::TerrainTextureAtlas::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::TerrainTextureAtlas::TypeName );
		break;
	}
	return information;
}

}
}
