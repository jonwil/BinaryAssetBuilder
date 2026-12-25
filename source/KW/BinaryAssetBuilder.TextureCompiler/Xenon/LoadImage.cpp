#pragma unmanaged

#include <windows.h>
#include <stdio.h>
#include <assert.h>
#include "d3d9.h"
#include "xgraphics.h"
#include "d3dx9math.h"
#include <dxtlib/dxtlib.h>
#include "LoadImage.h"
#include "CD3DXBlt.h"

CImage::CImage()
{
	m_nFormat = IMGFMT_UNKNOWN;
	m_pData = NULL;
	m_pPalette = NULL;
}

CImage::~CImage()
{
	if ( m_pData )
		delete[] m_pData;

	if ( m_pPalette )
		delete[] m_pPalette;
}

VOID GetString( CHAR *buf, int n, CHAR *&pInData )
{
	for ( int i = 0; i < n; i++ )
	{
		CHAR c = *pInData++;
		*buf++ = c;

		if ( c == '\n' || c == 0 )
		{
			*buf = 0;
			return;
		}
	}
}

HRESULT RGBE_ReadHeader( CHAR **ppInData, int *pWidth, int *pHeight, float *pGamma, float *pExposure )
{
	char buf[128];
	float tempf;

	CHAR *pInData = *ppInData;

	// Check the file identifier
	GetString( buf, 128, pInData );
	if ( ( buf[0] != '#' ) || ( buf[1] != '?' ) )
		return E_FAIL;

	// Find the format
	for ( ;; )
	{
		GetString( buf, 128, pInData );
		if ( ( buf[0] == 0 ) || ( buf[0] == '\n' ) )
			return E_FAIL;
		else if ( strcmp( buf, "FORMAT=32-bit_rle_rgbe\n" ) == 0 )
			break;
		else if ( sscanf( buf, "GAMMA=%g", &tempf ) == 1 )
			*pGamma = tempf;
		else if ( sscanf( buf, "EXPOSURE=%g", &tempf ) == 1 )
			*pExposure = tempf;
	}

	// Check for a blank line
	GetString( buf, 128, pInData );
	if ( sscanf( buf, "EXPOSURE=%g", &tempf ) == 1 )
	{
		*pExposure = tempf;
		GetString( buf, 128, pInData );
	}
	if ( strcmp( buf, "\n" ) != 0 )
		return E_FAIL;

	// Get the width and height
	GetString( buf, 128, pInData );
	if ( sscanf( buf, "-Y %d +X %d", pHeight, pWidth ) < 2 )
		return E_FAIL;

	( *ppInData ) = pInData;

	return S_OK;
}

struct RGBE8
{
	BYTE r, g, b, e;
};

inline VOID ConvertRGBEPixel( D3DXCOLOR *pDst, RGBE8 *pSrc )
{
	FLOAT fScale = pSrc->e ? ldexpf( 1.0f, pSrc->e - (int)( 128 + 8 ) ) : 0.0f;
	pDst->r = pSrc->r * fScale;
	pDst->g = pSrc->g * fScale;
	pDst->b = pSrc->b * fScale;
	pDst->a = 1.0f;
}

HRESULT RGBE_ReadPixels( const BYTE *pInData, D3DXCOLOR *pOutColors, DWORD dwWidth, DWORD dwHeight )
{
	HRESULT hr = S_OK;

	// Check if the data is run-length encoded
	BYTE value[4];
	memcpy( value, pInData, 4 );

	if ( ( dwWidth < 8 || dwWidth > 0x7fff ) ||
	     ( ( value[0] != 2 ) || ( value[1] != 2 ) || ( value[2] & 0x80 ) ) )
	{
		// The data is not RLE
		RGBE8 *pInColors = (RGBE8 *)pInData;

		for ( DWORD y = 0; y < dwHeight; y++ )
			for ( DWORD x = 0; x < dwWidth; x++ )
				ConvertRGBEPixel( pOutColors++, pInColors++ );

		return S_OK;
	}

	BYTE *pScanlineBuffer = (BYTE *)malloc( sizeof( RGBE8 ) * dwWidth );
	if ( pScanlineBuffer == NULL )
		return E_FAIL;

	// Process each successive scanline
	for ( DWORD y = 0; y < dwHeight; y++ )
	{
		BYTE value[4];
		memcpy( value, pInData, 4 );
		pInData += 4;

		if ( ( ( (int)value[2] ) << 8 | value[3] ) != dwWidth )
		{
			hr = E_FAIL;
			break;
		}

		BYTE *ptr = &pScanlineBuffer[0];

		// Read each of the four channels for the scanline into the buffer
		int i;
		for ( i = 0; i < 4; i++ )
		{
			BYTE *ptr_end = &pScanlineBuffer[( i + 1 ) * dwWidth];
			while ( ptr < ptr_end )
			{
				BYTE buf[2];
				buf[0] = *pInData++;
				buf[1] = *pInData++;

				if ( buf[0] > 128 )
				{
					// A run of the same value
					int count = buf[0] - 128;
					if ( ( count == 0 ) || ( count > ptr_end - ptr ) )
					{
						hr = E_FAIL;
						break;
					}
					while ( count-- > 0 )
						*ptr++ = buf[1];
				}
				else
				{
					// A non-run
					int count = buf[0];
					if ( ( count == 0 ) || ( count > ptr_end - ptr ) )
					{
						hr = E_FAIL;
						break;
					}
					*ptr++ = buf[1];
					if ( --count > 0 )
					{
						memcpy( ptr, pInData, sizeof( *ptr ) * count );
						pInData += sizeof( *ptr ) * count;
						ptr += count;
					}
				}
			}
		}

		// Convert data from buffer into floats
		for ( DWORD x = 0; x < dwWidth; x++ )
		{
			RGBE8 rgbe;
			// SDK bug: i is 4 after the loop above, not the pixel's x.
			rgbe.r = pScanlineBuffer[i + 0 * dwWidth];
			rgbe.g = pScanlineBuffer[i + 1 * dwWidth];
			rgbe.b = pScanlineBuffer[i + 2 * dwWidth];
			rgbe.e = pScanlineBuffer[i + 3 * dwWidth];
			ConvertRGBEPixel( pOutColors++, &rgbe );
		}
	}

	free( pScanlineBuffer );

	return hr;
}

HRESULT CImage::LoadRAD( const VOID *pvData, DWORD cbData )
{
	// Examine header
	int width;
	int height;
	float gamma;
	float exposure;

	if ( FAILED( RGBE_ReadHeader( (CHAR **)&pvData, &width, &height, &gamma, &exposure ) ) )
		return E_FAIL;

	m_nFormat = IMGFMT_R32G32B32A32F;
	m_Pitch   = (DWORD)width * sizeof( D3DXCOLOR );
	m_Width   = (DWORD)width;
	m_Height  = (DWORD)height;

	m_pData = (BYTE *)new FLOAT[m_Height * m_Pitch];

	if ( FAILED( RGBE_ReadPixels( (BYTE *)pvData, (D3DXCOLOR *)m_pData, width, height ) ) )
	{
		delete m_pData;
		return E_FAIL;
	}

	return S_OK;
}

HRESULT CImage::ConvertToFloat()
{
	if ( m_nFormat != IMGFMT_R32G32B32A32F )
	{
		D3DXCOLOR *pDstData = new D3DXCOLOR[ m_Width * m_Height ];

		D3DFORMAT SrcFormat;
		switch ( m_nFormat )
		{
			case IMGFMT_A8R8G8B8:   SrcFormat = D3DFMT_LIN_A8R8G8B8; break;
			case IMGFMT_X8R8G8B8:   SrcFormat = D3DFMT_LIN_X8R8G8B8; break;
			case IMGFMT_R5G6B5:     SrcFormat = D3DFMT_LIN_R5G6B5;   break;
			case IMGFMT_X1R5G5B5:   SrcFormat = D3DFMT_LIN_X1R5G5B5; break;
			case IMGFMT_A1R5G5B5:   SrcFormat = D3DFMT_LIN_A1R5G5B5; break;
			case IMGFMT_A4R4G4B4:   SrcFormat = D3DFMT_LIN_A4R4G4B4; break;
			case IMGFMT_A8:         SrcFormat = D3DFMT_LIN_A8;       break;
			case IMGFMT_X4R4G4B4:   SrcFormat = D3DFMT_LIN_X4R4G4B4; break;
			case IMGFMT_L8:         SrcFormat = D3DFMT_LIN_L8;       break;
			case IMGFMT_A8L8:       SrcFormat = D3DFMT_LIN_A8L8;     break;
		}

		// Remove the endianness from the formats so XGCopySurface doesn't
		// rearrange our data.
		SrcFormat = (D3DFORMAT)( (SrcFormat & ~D3DFORMAT_ENDIAN_MASK) | (GPUENDIAN_NONE << D3DFORMAT_ENDIAN_SHIFT) );

		// Destination format is made to match the D3DXCOLOR structure
		D3DFORMAT DstFormat = (D3DFORMAT)MAKED3DFMT2( GPUTEXTUREFORMAT_32_32_32_32_FLOAT,
		                                            GPUENDIAN_NONE, FALSE,
		                                            GPUSIGN_SIGNED, GPUSIGN_SIGNED, GPUSIGN_SIGNED, GPUSIGN_SIGNED,
		                                            GPUNUMFORMAT_INTEGER,
		                                            GPUSWIZZLE_X, GPUSWIZZLE_Y, GPUSWIZZLE_Z, GPUSWIZZLE_W );

		// Use XGCopy to change the format
		XGCopySurface( pDstData, m_Width * sizeof( D3DXCOLOR ), m_Width, m_Height,
		               DstFormat, NULL,
		               m_pData, m_Pitch, SrcFormat, NULL, 0L, 0.0f );

		delete[] m_pData;
		m_pData   = pDstData;
		m_Pitch   = m_Width * sizeof( D3DXCOLOR );
		m_nFormat = IMGFMT_R32G32B32A32F;
	}

	return S_OK;
}

HRESULT CImage::Resize( DWORD dwNewWidth, DWORD dwNewHeight, DWORD dwFilter, DWORD dwColorKey )
{
	if ( m_Width == dwNewWidth && m_Height == dwNewHeight )
		return S_OK;

	HRESULT hr;

	D3DXCOLOR *pNewData = new D3DXCOLOR[ dwNewWidth * dwNewHeight ];

	if ( IMG_FILTER_DEFAULT == dwFilter )
		dwFilter = IMG_FILTER_TRIANGLE | IMG_FILTER_DITHER;

	CXD3DXBlt Blt;
	if ( FAILED( hr = Blt.Blt( pNewData, dwNewWidth, dwNewHeight,
	                           m_pData, m_Width, m_Height,
	                           dwColorKey, dwFilter ) ) )
		return hr;

	if ( m_pData )
		delete[] m_pData;

	m_nFormat = IMGFMT_R32G32B32A32F;
	m_Width = dwNewWidth;
	m_Height = dwNewHeight;
	m_Pitch = dwNewWidth * sizeof( D3DXCOLOR );
	m_pData = pNewData;

	return S_OK;
}

HRESULT CImage::Clone( CImage **ppClonedImage )
{
	D3DXCOLOR *pNewData = new D3DXCOLOR[ m_Width * m_Height ];

	CXD3DXBlt Blt;
	if ( FAILED( Blt.Blt( pNewData, m_Width, m_Height,
	                      m_pData, m_Width, m_Height,
	                      0x00000000, IMG_FILTER_NONE ) ) )
		// SDK bug: pNewData is lost when the blit fails.
		return E_FAIL;

	CImage *pClonedImage = new CImage();
	pClonedImage->m_Width    = m_Width;
	pClonedImage->m_Height   = m_Height;
	pClonedImage->m_nFormat  = IMGFMT_R32G32B32A32F;
	pClonedImage->m_Pitch    = m_Width * sizeof( D3DXCOLOR );
	pClonedImage->m_pData    = pNewData;
	pClonedImage->m_pPalette = NULL;

	( *ppClonedImage ) = pClonedImage;

	return S_OK;
}
