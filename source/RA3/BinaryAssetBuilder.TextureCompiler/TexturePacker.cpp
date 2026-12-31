#include "TexturePacker.h"

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

TexturePacker::Texture::Texture()
{
	BaseImage = NULL;
	NormalImage = NULL;
	Id = 0;
	UpperLeftX = 0;
	UpperLeftY = 0;
	BottomRightX = 0;
	BottomRightY = 0;
}

TexturePacker::Texture::~Texture()
{
	DeleteSourceTextures();
	Id = 0;
	UpperLeftX = 0;
	UpperLeftY = 0;
	BottomRightX = 0;
	BottomRightY = 0;
}

void TexturePacker::Texture::DeleteSourceTextures()
{
	if ( BaseImage )
	{
		delete BaseImage;
		BaseImage = NULL;
	}
	if ( NormalImage )
	{
		delete NormalImage;
		NormalImage = NULL;
	}
}

TexturePacker::TexturePacker() :
	BaseImage( NULL ),
	NormalImage( NULL )
{
	HasNormalMaps = false;
	Packed = false;
}

// The name of a file can hold characters that the text in the atlas has not.
static System::String ^GetFileName( System::Xml::XmlNode ^tile, System::String ^name )
{
	System::Xml::XmlAttribute ^attribute = tile->Attributes[name];
	return attribute ? attribute->Value : System::String::Empty;
}

TexturePacker::TexturePacker( SageBinaryData::TerrainTextureAtlas *atlas, System::Xml::XmlNode ^node ) :
	BaseImage( NULL ),
	NormalImage( NULL )
{
	HasNormalMaps = false;
	Packed = false;
	Textures.reserve( atlas->m_Tile.m_count );
	const SageBinaryData::TerrainTextureTile *it = atlas->m_Tile.begin();
	for each ( System::Xml::XmlNode ^tile in node->SelectNodes( "*[local-name() = 'Tile']" ) )
	{
		AddTexture( GetFileName( tile, "BaseTexture" ), GetFileName( tile, "NormalTexture" ), it->m_TextureID );
		++it;
	}
}

TexturePacker::~TexturePacker()
{
	for ( unsigned int i = 0; i < Textures.size(); i++ )
	{
		if ( Textures[i] )
			delete Textures[i];
	}
	Textures.clear();
	if ( BaseImage )
	{
		delete BaseImage;
		BaseImage = NULL;
	}
	if ( NormalImage )
	{
		delete NormalImage;
		NormalImage = NULL;
	}
	Packed = false;
}

void TexturePacker::Reset()
{
	Packed = false;
	if ( BaseImage )
	{
		delete BaseImage;
		BaseImage = NULL;
	}
	if ( NormalImage )
	{
		delete NormalImage;
		NormalImage = NULL;
	}
}

void TexturePacker::AddTexture( System::String ^baseFile, System::String ^normalFile, unsigned int Id )
{
	if ( Packed )
		return;

	if ( System::IO::File::Exists( baseFile ) )
	{
		if ( !baseFile->ToLower()->Contains( "tga" ) || !normalFile->ToLower()->Contains( "tga" ) )
			throw gcnew BinaryAssetBuilderException( ErrorCode::BadTextureFile, "Terrain textures must be targas!" );

		Texture *texture = new Texture();
		texture->Id = Id;
		texture->BaseImage = new nvImage<rgba_t>();
		bool hasAlpha;
		LoadImage( *texture->BaseImage, hasAlpha, baseFile );
		if ( !hasAlpha )
			ZeroAlphaChannel( texture->BaseImage );
		if ( ( texture->BaseImage ? texture->BaseImage->width() : 0 ) != 256 || ( texture->BaseImage ? texture->BaseImage->height() : 0 ) != 256 )
			throw gcnew BinaryAssetBuilderException( ErrorCode::BadTextureFile, "The terrain texture must be 256x256 in size!" );

		if ( System::IO::File::Exists( normalFile ) )
		{
			texture->NormalImage = new nvImage<rgba_t>();
			bool normalHasAlpha;
			LoadImage( *texture->NormalImage, normalHasAlpha, normalFile );
			OneAlphaChannel( texture->NormalImage );
			HasNormalMaps = true;
		}
		else
		{
			Core::Tracer::GetTracer( "TextureCompiler", "Provides Texture Processing" )->TraceWarning( "The terrain normal texture {0} does not exist. The tile will have no normal map.", normalFile );
		}
		Textures.push_back( texture );
	}
	else
	{
		Core::Tracer::GetTracer( "TextureCompiler", "Provides Texture Processing" )->TraceWarning( "The terrain texture {0} does not exist. The atlas will not have this tile.", baseFile );
	}
}

void TexturePacker::ComputeWidthHeight( unsigned short &width, unsigned short &height, unsigned int texCount )
{
	if ( texCount <= 1 )
	{
		width = 512;
		height = 512;
	}
	else if ( texCount <= 3 )
	{
		width = 1024;
		height = 512;
	}
	else if ( texCount <= 7 )
	{
		width = 2048;
		height = 512;
	}
	else if ( texCount <= 9 )
	{
		width = 1024;
		height = 1024;
	}
	else if ( texCount <= 21 )
	{
		width = 2048;
		height = 1024;
	}
	else
	{
		width = 2048;
		height = 2048;
	}
}

bool TexturePacker::TextureSort( Texture *texA, Texture *texB )
{
	return texA->Id < texB->Id;
}

bool TexturePacker::PackTextures()
{
	Packed = true;
	unsigned int count = Textures.size();
	if ( count > 49 )
		throw gcnew BinaryAssetBuilderException( ErrorCode::BadTextureFile, System::String::Format( "Maximum number of textures exceeded ({0}). Limit is 49.", count ) );

	unsigned short width;
	unsigned short height;
	ComputeWidthHeight( width, height, count );
	MergeTextures( width, height );
	eastl::sort( Textures.begin(), Textures.end(), TextureSort );
	for ( unsigned int i = 0; i < Textures.size(); i++ )
	{
		Texture *texture = Textures[i];
		texture->DeleteSourceTextures();
	}
	return true;
}

void TexturePacker::CopyTexture( nvImage<rgba_t> *dstImage, nvImage<rgba_t> *srcImage, unsigned short offsetX, unsigned int offsetY )
{
	int startX = offsetX - 16;
	int startY = offsetY - 16;
	// Every tile fills 256x256 pixels, also with a normal map of another size.
	const int tileSize = 256;
	for ( int x = 0; x < tileSize + 32; x++ )
	{
		for ( int y = 0; y < tileSize + 32; y++ )
		{
			rgba_t &dst = dstImage->pixelsXY_ref( x + startX, y + startY );
			rgba_t &src = GetPixel( srcImage, (double)( x - 16 ) / tileSize, (double)( y - 16 ) / tileSize );
			dst = src;
		}
	}
}

void TexturePacker::MergeTextures( unsigned short width, unsigned short height )
{
	BaseImage = new nvImage<rgba_t>();
	BaseImage->resize( width, height );
	BaseImage->SetToZero();
	if ( HasNormalMaps )
	{
		NormalImage = new nvImage<rgba_t>();
		NormalImage->resize( width, height );
		NormalImage->SetToZero();
	}

	unsigned short x = 16;
	unsigned short y = 16;
	for ( unsigned short i = 0; i < Textures.size(); i++ )
	{
		Texture *texture = Textures[i];
		texture->UpperLeftX = x;
		texture->UpperLeftY = y;
		texture->BottomRightX = x + texture->BaseImage->width();
		texture->BottomRightY = y + texture->BaseImage->height();
		CopyTexture( BaseImage, texture->BaseImage, x, y );
		if ( HasNormalMaps && texture->NormalImage )
			CopyTexture( NormalImage, texture->NormalImage, x, y );

		x += 288;
		if ( x + 288 > (unsigned short)BaseImage->width() )
		{
			x = 16;
			y += 288;
			if ( y + 288 > (unsigned short)BaseImage->height() )
				break;
		}
	}
}

}
}
