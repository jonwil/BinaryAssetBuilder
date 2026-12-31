#include "../../FileName.h"
#include "TextureUtils.h"

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

bool IsPowerOfTwo( int value )
{
	return value ? ( value & ( ~value + 1 ) ) == value : false;
}

bool HasAlphaChannel( D3DFORMAT format )
{
	switch ( format )
	{
	case D3DFMT_LIN_A8R8G8B8:
	case D3DFMT_LIN_A1R5G5B5:
	case D3DFMT_LIN_A4R4G4B4:
	case D3DFMT_LIN_A2R10G10B10:
	case D3DFMT_LIN_A8B8G8R8:
	case D3DFMT_LIN_A2B10G10R10:
	case D3DFMT_LIN_A16B16G16R16:
	case D3DFMT_LIN_A16B16G16R16F:
	case D3DFMT_LIN_A16B16G16R16F_EXPAND:
	case D3DFMT_LIN_A32B32G32R32:
	case D3DFMT_LIN_A32B32G32R32F:
	case D3DFMT_LIN_A2W10V10U10:
	case D3DFMT_LIN_DXT3:
	case D3DFMT_LIN_DXT5:
	case D3DFMT_LIN_DXT3A:
	case D3DFMT_LIN_DXT5A:
	case D3DFMT_LIN_DXT3A_1111:
		return true;
	default:
		return false;
	}
}

// XGraphics does the same, but takes far longer because it converts every pixel to floating point and back.
static bool CopyPixels( nvImage<rgba_t> &dstImage, const D3DLOCKED_RECT &source, D3DFORMAT format )
{
	unsigned int alpha;
	switch ( MAKELEFMT( format ) )
	{
	case MAKELEFMT( D3DFMT_LIN_A8R8G8B8 ):
		alpha = 0;
		break;
	case MAKELEFMT( D3DFMT_LIN_X8R8G8B8 ):
		alpha = 0xFF000000;
		break;
	default:
		return false;
	}
	unsigned int width = dstImage.width();
	for ( unsigned int y = 0; y < dstImage.height(); y++ )
	{
		const unsigned int *src = (const unsigned int *)( (const char *)source.pBits + y * source.Pitch );
		rgba_t *dst = dstImage.pixels() + y * width;
		for ( unsigned int x = 0; x < width; x++ )
		{
			unsigned int pixel = src[x];
			dst[x].u = ( pixel & 0xFF00FF00 ) | ( ( pixel >> 16 ) & 0xFF ) | ( ( pixel & 0xFF ) << 16 ) | alpha;
		}
	}
	return true;
}

void LoadImage( nvImage<rgba_t> &dstImage, bool &hasAlphaChannel, System::String ^path )
{
	if ( !g_pD3DDevice )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::InternalError, "Textures cannot be loaded because Direct3D 9 found no usable graphics device." );

	D3DTexture *pTexture;
	pin_ptr<const wchar_t> pPath = PtrToStringChars( GetExtendedPath( path ) );
	if ( FAILED( D3DXCreateTextureFromFileW( g_pD3DDevice, pPath, &pTexture ) ) )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "D3DX cannot load the texture '{0}'.", path );

	XGTEXTURE_DESC desc;
	XGGetTextureDesc( pTexture, 0, &desc );
	hasAlphaChannel = HasAlphaChannel( (D3DFORMAT)MAKELINFMT( desc.Format ) );

	D3DLOCKED_RECT lockedRect;
	pTexture->LockRect( 0, &lockedRect, NULL, 0 );
	dstImage.resize( desc.Width, desc.Height );
	if ( !CopyPixels( dstImage, lockedRect, desc.Format ) && FAILED( XGCopySurface( dstImage.pixels(), desc.Width * sizeof( rgba_t ), desc.Width, desc.Height, (D3DFORMAT)MAKELEFMT( D3DFMT_LIN_A8B8G8R8 ), NULL,
		lockedRect.pBits, lockedRect.Pitch, (D3DFORMAT)MAKELEFMT( desc.Format ), NULL, XGCOMPRESS_NO_DITHERING | XGCOMPRESS_ALPHADIVIDE, 0.0f ) ) )
	{
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "XGraphics cannot copy the texture from the loaded image to the processing image." );
	}
	pTexture->UnlockRect( 0 );

	ULONG refCount = pTexture->Release();
	if ( refCount )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "D3D Cannot release the texture memory." );
}

void SaveImage( nvImage<rgba_t> &srcImage, const char *const pPath )
{
	D3DTexture *pTexture;
	D3DXCreateTexture( g_pD3DDevice, srcImage.width(), srcImage.height(), 1, 0, (D3DFORMAT)MAKELEFMT( D3DFMT_LIN_A8R8G8B8 ), 0, &pTexture );

	XGTEXTURE_DESC desc;
	XGGetTextureDesc( pTexture, 0, &desc );

	D3DLOCKED_RECT lockedRect;
	pTexture->LockRect( 0, &lockedRect, NULL, 0 );
	if ( FAILED( XGCopySurface( lockedRect.pBits, lockedRect.Pitch, desc.Width, desc.Height, desc.Format, NULL,
		srcImage.pixels(), desc.Width * sizeof( rgba_t ), (D3DFORMAT)MAKELEFMT( D3DFMT_LIN_A8B8G8R8 ), NULL, XGCOMPRESS_NO_DITHERING | XGCOMPRESS_ALPHADIVIDE, 0.0f ) ) )
	{
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "XGraphics cannot copy the texture from the loaded image to the processing image." );
	}
	pTexture->UnlockRect( 0 );

	if ( FAILED( D3DXSaveTextureToFile( pPath, D3DXIFF_TGA, pTexture, NULL ) ) )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "D3D Cannot save the texture to file." );

	ULONG refCount = pTexture->Release();
	if ( refCount )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "D3D Cannot release the texture memory." );
}

void SaveImage( CImage &srcImage, const char *const pPath )
{
	D3DTexture *pTexture;
	D3DXCreateTexture( g_pD3DDevice, srcImage.m_Width, srcImage.m_Height, 1, 0, (D3DFORMAT)MAKELEFMT( D3DFMT_LIN_A8R8G8B8 ), 0, &pTexture );
	D3DFORMAT srcFormat = (D3DFORMAT)MAKELEFMT( D3DFMT_LIN_A32B32G32R32F );

	XGTEXTURE_DESC desc;
	XGGetTextureDesc( pTexture, 0, &desc );

	D3DLOCKED_RECT lockedRect;
	pTexture->LockRect( 0, &lockedRect, NULL, 0 );
	if ( FAILED( XGCopySurface( lockedRect.pBits, lockedRect.Pitch, desc.Width, desc.Height, desc.Format, NULL,
		srcImage.m_pData, srcImage.m_Pitch, srcFormat, NULL, XGCOMPRESS_NO_DITHERING | XGCOMPRESS_ALPHADIVIDE, 0.0f ) ) )
	{
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "XGraphics cannot copy the texture from the loaded image to the processing image." );
	}
	pTexture->UnlockRect( 0 );

	if ( FAILED( D3DXSaveTextureToFile( pPath, D3DXIFF_TGA, pTexture, NULL ) ) )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "D3D Cannot save the texture to file." );

	ULONG refCount = pTexture->Release();
	if ( refCount )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "D3D Cannot release the texture memory." );
}

bool Has1BitAlphaChannel( nvImage<rgba_t> &image )
{
	unsigned int count = image.size();
	for ( unsigned int i = 0; i < count; i++ )
	{
		rgba_t &pixel = image.pixel_ref( i );
		if ( pixel.a != 0 && pixel.a != 255 )
			return false;
	}
	return true;
}

bool HasConstantAlphaChannel( nvImage<rgba_t> &image )
{
	unsigned int count = image.size();
	rgba_t &first = image.pixel_ref();
	for ( unsigned int i = 0; i < count; i++ )
	{
		rgba_t &pixel = image.pixel_ref( i );
		if ( pixel.a != first.a )
			return false;
	}
	return true;
}

void ZeroAlphaChannel( nvImage<rgba_t> *image )
{
	for ( unsigned int x = 0; x < image->width(); x++ )
	{
		for ( unsigned int y = 0; y < image->height(); y++ )
		{
			image->pixelsXY_ref( x, y ).a = 0;
		}
	}
}

void OneAlphaChannel( nvImage<rgba_t> *image )
{
	for ( unsigned int x = 0; x < image->width(); x++ )
	{
		for ( unsigned int y = 0; y < image->height(); y++ )
		{
			image->pixelsXY_ref( x, y ).a = 255;
		}
	}
}

rgba_t &GetPixel( nvImage<rgba_t> *image, double u, double v )
{
	if ( u < 0.0 )
		u = u - ceil( u ) + 1.0;
	else
		u = u - floor( u );
	if ( v < 0.0 )
		v = v - ceil( v ) + 1.0;
	else
		v = v - floor( v );
	int x = (int)( u * image->width() );
	int y = (int)( v * image->height() );
	return image->pixelsXY_ref( x, y );
}

void CreateVolumeRGBAImage( RGBAMipMappedVolumeMap &dstImage, nvImage<rgba_t> &srcImage )
{
	if ( srcImage.width() % srcImage.height() )
		throw gcnew BinaryAssetBuilderException( nullptr, ErrorCode::BadTextureFile, "The texture's width is not a direct multiple of the height.  Cannot process it as a 3D texture." );

	unsigned int height = srcImage.height();
	unsigned int width = height;
	unsigned int depth = srcImage.width() / height;
	unsigned int last = height - 1;
	dstImage.resize( width, height, depth, 1 );
	RGBAImageArray &slices = dstImage[0];
	for ( unsigned int slice = 0; slice < depth; slice++ )
	{
		unsigned int offsetX = width * slice;
		RGBAImage &dstSlice = slices[slice];
		for ( unsigned int x = 0; x < width; x++ )
		{
			for ( unsigned int y = 0; y < height; y++ )
			{
				rgba_t &srcPixel = srcImage.pixelsXY_ref( offsetX + x, y );
				dstSlice.pixelsXY_ref( x, y ) = srcPixel;
			}
		}
	}
}

}
}
