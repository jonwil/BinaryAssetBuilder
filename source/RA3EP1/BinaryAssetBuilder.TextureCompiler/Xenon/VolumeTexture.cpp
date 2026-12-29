#pragma unmanaged

#include <windows.h>
#include <stdio.h>
#include <math.h>
#include "d3d9.h"
#include "xgraphics.h"
#include "d3dx9math.h"
#include <dxtlib/dxtlib.h>
#include "XenonBundler.h"
#include "VolumeTexture.h"

CVolumeTexture::CVolumeTexture()
	: CBaseTexture()
{
	m_pImage = NULL;
	m_dwDepth = 0;
	m_dwHeight = 0;
	m_dwWidth = 0;
}

CVolumeTexture::~CVolumeTexture()
{
	if ( m_pImage )
	{
		delete m_pImage;
		m_pImage = NULL;
	}

	m_dwDepth = 0;
	m_dwHeight = 0;
	m_dwWidth = 0;
}

HRESULT CVolumeTexture::Process( nvImage<rgba_t> &image, const CHAR *strFormat, DWORD dwLevels )
{
	HRESULT hr;

	m_dwLevels = dwLevels;
	strcpy( m_strFormat, strFormat );

	hr = LoadTexture( image, strFormat );
	if ( FAILED( hr ) )
		return hr;

	return SaveTexture();
}

HRESULT CVolumeTexture::LoadTexture( nvImage<rgba_t> &image, const CHAR *strFormat )
{
	HRESULT hr;

	m_dwWidth = image.height();
	m_dwHeight = image.height();
	m_dwDepth = image.width() / m_dwHeight;

	hr = LoadImage( image, &m_pImage );
	if ( FAILED( hr ) )
	{
		g_pBundler->ErrorMsg( "Couldn't create the internal image from the in memory volume texture." );
		return hr;
	}

	return SetupTexture();
}

HRESULT CVolumeTexture::SetupTexture()
{
	if ( m_strFormat[0] == '\0' )
		lstrcpyA( m_strFormat, "D3DFMT_A8R8G8B8" );

	m_dwFormatIndex = 0;
	m_bLinear = FALSE;

	if ( FAILED( FormatFromString( m_strFormat, &m_dwFormatIndex, &m_bLinear ) ) )
	{
		g_pBundler->ErrorMsg( "Invalid texture format \"%s\"\n", m_strFormat );
		return E_FAIL;
	}

	DWORD dwXboxFormat = GetXboxFormat();
	if ( dwXboxFormat == D3DFMT_DXT4 && m_pImage->Unknown08 != 1 && m_pImage->Unknown08 != 6 )
	{
		FormatFromXboxFormat( D3DFMT_DXT1, &m_dwFormatIndex );
		lstrcpyA( m_strFormat, "D3DFMT_DXT1" );
	}

	DWORD dwLevels;
	{
		DWORD dwValue = max( m_dwWidth, m_dwHeight );
		dwLevels = 1UL + (DWORD)( logf( (FLOAT)dwValue ) / logf( 2.0f ) );

		if ( m_dwLevels < 1 || m_dwLevels > dwLevels )
			m_dwLevels = dwLevels;
	}

	return S_OK;
}

HRESULT CVolumeTexture::SaveTexture()
{
	HRESULT hr;
	DWORD dwHeaderSize = 0;
	DWORD dwDataSize = 0;

	if ( FAILED( hr = SaveHeaderInfo( &dwHeaderSize ) ) )
		return hr;

	if ( FAILED( hr = SaveImage( &dwDataSize, m_dwLevels, 1, &m_pImage ) ) )
		return hr;

	return S_OK;
}

HRESULT CVolumeTexture::GetTextureHeader( D3DBaseTexture *pTextureHeader, UINT *pdwBaseSize, UINT *pdwMipSize )
{
	DWORD Usage = 0;
	INT ExpBias = 0;
	DWORD Flags = 0;
	if ( m_bNonPackedMipTail )
		Flags |= XGHEADEREX_NONPACKED;
	if ( m_bBorder )
		Flags |= XGHEADEREX_BORDER;

	XGSetVolumeTextureHeaderEx( m_dwWidth, m_dwHeight, m_dwDepth, m_dwLevels, Usage,
	                            (D3DFORMAT)GetXboxFormat(), ExpBias, Flags,
	                            m_dwBaseOffset, m_dwMipOffset,
	                            (D3DVolumeTexture *)pTextureHeader, pdwBaseSize, pdwMipSize );
	return S_OK;
}

HRESULT CVolumeTexture::SaveHeaderInfo( DWORD *pdwHeaderSize )
{
	HRESULT hr = 0;

	m_dwBaseOffset = g_pBundler->GetDataOffset();
	m_dwMipOffset = XGHEADER_CONTIGUOUS_MIP_OFFSET;

	D3DBaseTexture d3dtex;
	GetTextureHeader( &d3dtex );

	XGEndianSwapMemory( &d3dtex, &d3dtex, XGENDIAN_8IN32,
	                    sizeof( DWORD ), sizeof( d3dtex ) / sizeof( DWORD ) );

	g_pBundler->WriteHeader( &d3dtex, sizeof( d3dtex ) );
	( *pdwHeaderSize ) += sizeof( d3dtex );

	return S_OK;
}

// Averages a volume, stored as slices side by side, down to the next mip level.
static void ShrinkVolume( D3DXCOLOR *pBits, UINT w, UINT h, UINT d )
{
	UINT w2 = max( w / 2, 1 ), h2 = max( h / 2, 1 ), d2 = max( d / 2, 1 );
	for ( UINT y = 0; y < h2; y++ )
		for ( UINT z = 0; z < d2; z++ )
			for ( UINT x = 0; x < w2; x++ )
			{
				D3DXCOLOR sum( 0, 0, 0, 0 );
				for ( UINT i = 0; i < 8; i++ )
				{
					UINT sx = min( 2 * x + ( i & 1 ), w - 1 );
					UINT sy = min( 2 * y + ( i >> 1 & 1 ), h - 1 );
					UINT sz = min( 2 * z + ( i >> 2 ), d - 1 );
					sum += pBits[ ( sy * d + sz ) * w + sx ];
				}
				pBits[ ( y * d2 + z ) * w2 + x ] = sum * 0.125f;
			}
}

HRESULT CVolumeTexture::SaveImage( DWORD *pdwDataSize, DWORD dwLevels, DWORD dwArraySize, CImage **pImages )
{
	UINT dwBaseSize;
	UINT dwMipSize;
	D3DBaseTexture d3dtex;
	GetTextureHeader( &d3dtex, &dwBaseSize, &dwMipSize );
	D3DVolumeTexture *pTextureHeader = (D3DVolumeTexture *)&d3dtex;

	XGTEXTURE_DESC BaseDesc;
	XGGetTextureDesc( pTextureHeader, 0, &BaseDesc );

	BOOL bTiled = XGIsTiledFormat( (D3DFORMAT)BaseDesc.Format );

	BYTE *pMemory = new BYTE[ dwBaseSize + dwMipSize ];
	ZeroMemory( pMemory, dwBaseSize + dwMipSize );

	BYTE *pTempBits = NULL;
	if ( bTiled )
		pTempBits = new BYTE[ dwBaseSize + dwMipSize ];

	FLOAT fAlphaThreshold = 0.5f;
	DWORD dwCopyFlags = XGCOMPRESS_NO_DITHERING;
	DWORD dwTileFlags = 0L;
	D3DFORMAT SrcFormat;
	D3DFORMAT DstFormat;
	{
		if ( MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_UYVY || MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_YUY2 )
			dwCopyFlags |= XGCOMPRESS_YUV_DESTINATION;

		if ( MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT1 || MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT2 || MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT4 )
			dwCopyFlags |= XGCOMPRESS_ALPHADIVIDE;

		SrcFormat = (D3DFORMAT)MAKED3DFMT2( GPUTEXTUREFORMAT_32_32_32_32_FLOAT,
		                                    GPUENDIAN_NONE, FALSE,
		                                    GPUSIGN_SIGNED, GPUSIGN_SIGNED, GPUSIGN_SIGNED, GPUSIGN_SIGNED,
		                                    GPUNUMFORMAT_INTEGER,
		                                    GPUSWIZZLE_X, GPUSWIZZLE_Y, GPUSWIZZLE_Z, GPUSWIZZLE_W );

		DstFormat = (D3DFORMAT)( BaseDesc.Format & ~D3DFORMAT_TILED_MASK );

		if ( dwCopyFlags == XGCOMPRESS_YUV_DESTINATION )
			DstFormat = (D3DFORMAT)( ( DstFormat & ~D3DFORMAT_ENDIAN_MASK ) );
	}

	for ( DWORD dwLevel = 0; dwLevel < dwLevels; dwLevel++ )
	{
		D3DVolume *pVolume = NULL;
		pTextureHeader->GetVolumeLevel( dwLevel, &pVolume );

		XGTEXTURE_DESC MipLevelDesc;
		XGGetVolumeDesc( pVolume, &MipLevelDesc );
		pVolume->Release();

		DWORD dwMipLevelOffset = XGGetMipLevelOffset( pTextureHeader, 0, dwLevel );

		if ( dwLevel > 0 && dwMipSize > 0 )
			dwMipLevelOffset += dwBaseSize;

		if ( dwLevel > 0 )
			ShrinkVolume( (D3DXCOLOR *)pImages[0]->m_pData, max( m_dwWidth >> ( dwLevel - 1 ), 1 ), max( m_dwHeight >> ( dwLevel - 1 ), 1 ), max( m_dwDepth >> ( dwLevel - 1 ), 1 ) );
		VOID *pSrcBits = pImages[0]->m_pData;
		DWORD dwSrcSlicePitch = sizeof( D3DXCOLOR ) * MipLevelDesc.Width;
		DWORD dwSrcRowPitch = dwSrcSlicePitch * MipLevelDesc.Depth;

		if ( bTiled )
		{
			XGCopyVolume( pTempBits,
			              MipLevelDesc.RowPitch, MipLevelDesc.SlicePitch, MipLevelDesc.Width, MipLevelDesc.Height, MipLevelDesc.Depth, DstFormat, NULL,
			              pSrcBits, dwSrcRowPitch, dwSrcSlicePitch, SrcFormat, NULL,
			              dwCopyFlags, fAlphaThreshold );
			XGTileVolumeTextureLevel( BaseDesc.Width, BaseDesc.Height, BaseDesc.Depth, dwLevel,
			                          XGGetGpuFormat( DstFormat ), dwTileFlags,
			                          pMemory + dwMipLevelOffset, NULL, pTempBits, MipLevelDesc.RowPitch, MipLevelDesc.SlicePitch, NULL );
		}
		else
		{
			XGCopyVolume( pMemory + dwMipLevelOffset,
			              MipLevelDesc.RowPitch, MipLevelDesc.SlicePitch, MipLevelDesc.Width, MipLevelDesc.Height, MipLevelDesc.Depth, DstFormat, NULL,
			              pSrcBits, dwSrcRowPitch, dwSrcSlicePitch, SrcFormat, NULL,
			              dwCopyFlags, fAlphaThreshold );
		}
	}

	if ( FAILED( g_pBundler->WriteData( pMemory, dwBaseSize + dwMipSize ) ) )
		return E_FAIL;
	( *pdwDataSize ) += dwBaseSize + dwMipSize;

	if ( pMemory )
		delete[] pMemory;
	if ( pTempBits )
		delete[] pTempBits;

	return S_OK;
}
