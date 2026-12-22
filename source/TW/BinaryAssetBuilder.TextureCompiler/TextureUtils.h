#pragma once

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

bool IsPowerOfTwo( int value );
bool HasAlphaChannel( D3DFORMAT format );
void LoadImage( nvImage<rgba_t> &dstImage, bool &hasAlphaChannel, const char *const pPath );
void SaveImage( CImage &srcImage, const char *const pPath );
void SaveImage( nvImage<rgba_t> &srcImage, const char *const pPath );
bool Has1BitAlphaChannel( nvImage<rgba_t> &image );
bool HasConstantAlphaChannel( nvImage<rgba_t> &image );
void ZeroAlphaChannel( nvImage<rgba_t> *image );
void OneAlphaChannel( nvImage<rgba_t> *image );
rgba_t &GetPixel( nvImage<rgba_t> *image, double u, double v );
void CreateVolumeRGBAImage( RGBAMipMappedVolumeMap &dstImage, nvImage<rgba_t> &srcImage );

}
}
