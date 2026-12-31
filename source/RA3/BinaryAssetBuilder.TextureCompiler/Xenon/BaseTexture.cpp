#pragma unmanaged

#include <windows.h>
#include <stdio.h>
#include <assert.h>
#include "d3d9.h"
#include "xgraphics.h"
#include "d3dx9math.h"
#include <dxtlib/dxtlib.h>
#include "XenonBundler.h"
#include "Texture.h"
#include "VolumeTexture.h"

struct FORMATSPEC
{
	CHAR *strFormat;
	DWORD dwXboxFormat;
};

#define FORMAT_LOOKUP( fmt ) { #fmt, (DWORD)fmt }

static const FORMATSPEC g_TextureFormats[] =
{
	FORMAT_LOOKUP( D3DFMT_UNKNOWN ),

	// DXT:
	FORMAT_LOOKUP( D3DFMT_DXT1 ),
	FORMAT_LOOKUP( D3DFMT_DXT2 ),
	FORMAT_LOOKUP( D3DFMT_DXT3 ),
	FORMAT_LOOKUP( D3DFMT_DXT4 ),
	FORMAT_LOOKUP( D3DFMT_DXT5 ),
	FORMAT_LOOKUP( D3DFMT_DXN ),

	// 8bpp:
	FORMAT_LOOKUP( D3DFMT_A8 ),
	FORMAT_LOOKUP( D3DFMT_L8 ),

	// 16bpp:
	FORMAT_LOOKUP( D3DFMT_R5G6B5 ),
	FORMAT_LOOKUP( D3DFMT_R6G5B5 ),
	FORMAT_LOOKUP( D3DFMT_L6V5U5 ),
	FORMAT_LOOKUP( D3DFMT_X1R5G5B5 ),
	FORMAT_LOOKUP( D3DFMT_A1R5G5B5 ),
	FORMAT_LOOKUP( D3DFMT_A4R4G4B4 ),
	FORMAT_LOOKUP( D3DFMT_X4R4G4B4 ),
	FORMAT_LOOKUP( D3DFMT_Q4W4V4U4 ),
	FORMAT_LOOKUP( D3DFMT_A8L8 ),
	FORMAT_LOOKUP( D3DFMT_G8R8 ),
	FORMAT_LOOKUP( D3DFMT_V8U8 ),
	FORMAT_LOOKUP( D3DFMT_D16 ),
	FORMAT_LOOKUP( D3DFMT_L16 ),
	FORMAT_LOOKUP( D3DFMT_R16F ),
	FORMAT_LOOKUP( D3DFMT_R16F_EXPAND ),
	FORMAT_LOOKUP( D3DFMT_UYVY ),
	FORMAT_LOOKUP( D3DFMT_LE_UYVY ),
	FORMAT_LOOKUP( D3DFMT_G8R8_G8B8 ),
	FORMAT_LOOKUP( D3DFMT_R8G8_B8G8 ),
	FORMAT_LOOKUP( D3DFMT_YUY2 ),
	FORMAT_LOOKUP( D3DFMT_LE_YUY2 ),

	// 32bpp:
	FORMAT_LOOKUP( D3DFMT_A8R8G8B8 ),
	FORMAT_LOOKUP( D3DFMT_X8R8G8B8 ),
	FORMAT_LOOKUP( D3DFMT_A8B8G8R8 ),
	FORMAT_LOOKUP( D3DFMT_X8B8G8R8 ),
	FORMAT_LOOKUP( D3DFMT_X8L8V8U8 ),
	FORMAT_LOOKUP( D3DFMT_Q8W8V8U8 ),
	FORMAT_LOOKUP( D3DFMT_A2R10G10B10 ),
	FORMAT_LOOKUP( D3DFMT_X2R10G10B10 ),
	FORMAT_LOOKUP( D3DFMT_A2B10G10R10 ),
	FORMAT_LOOKUP( D3DFMT_A2W10V10U10 ),
	FORMAT_LOOKUP( D3DFMT_A16L16 ),
	FORMAT_LOOKUP( D3DFMT_G16R16 ),
	FORMAT_LOOKUP( D3DFMT_V16U16 ),
	FORMAT_LOOKUP( D3DFMT_R10G11B11 ),
	FORMAT_LOOKUP( D3DFMT_R11G11B10 ),
	FORMAT_LOOKUP( D3DFMT_W10V11U11 ),
	FORMAT_LOOKUP( D3DFMT_W11V11U10 ),
	FORMAT_LOOKUP( D3DFMT_G16R16F ),
	FORMAT_LOOKUP( D3DFMT_G16R16F_EXPAND ),
	FORMAT_LOOKUP( D3DFMT_L32 ),
	FORMAT_LOOKUP( D3DFMT_R32F ),

	// 64bpp:
	FORMAT_LOOKUP( D3DFMT_A16B16G16R16 ),
	FORMAT_LOOKUP( D3DFMT_Q16W16V16U16 ),
	FORMAT_LOOKUP( D3DFMT_A16B16G16R16F ),
	FORMAT_LOOKUP( D3DFMT_A16B16G16R16F_EXPAND ),
	FORMAT_LOOKUP( D3DFMT_A32L32 ),
	FORMAT_LOOKUP( D3DFMT_G32R32 ),
	FORMAT_LOOKUP( D3DFMT_V32U32 ),
	FORMAT_LOOKUP( D3DFMT_G32R32F ),

	// 128bpp:
	FORMAT_LOOKUP( D3DFMT_A32B32G32R32 ),
	FORMAT_LOOKUP( D3DFMT_Q32W32V32U32 ),
	FORMAT_LOOKUP( D3DFMT_A32B32G32R32F ),

	// Front buffer formats:
	FORMAT_LOOKUP( D3DFMT_LE_X8R8G8B8 ),
	FORMAT_LOOKUP( D3DFMT_LE_A8R8G8B8 ),
	FORMAT_LOOKUP( D3DFMT_LE_X2R10G10B10 ),
	FORMAT_LOOKUP( D3DFMT_LE_A2R10G10B10 ),

	// Other:
	FORMAT_LOOKUP( D3DFMT_DXT3A ),
	FORMAT_LOOKUP( D3DFMT_DXT3A_1111 ),
	FORMAT_LOOKUP( D3DFMT_DXT5A ),
	FORMAT_LOOKUP( D3DFMT_CTX1 ),
	FORMAT_LOOKUP( D3DFMT_D24S8 ),
	FORMAT_LOOKUP( D3DFMT_D24X8 ),
	FORMAT_LOOKUP( D3DFMT_D24FS8 ),
	FORMAT_LOOKUP( D3DFMT_D32 ),
};

CBaseTexture::CBaseTexture()
{
	m_strFormat[0] = '\0';
	m_dwFormatIndex = 0;
	m_bLinear = FALSE;
	m_dwFilter = IMG_FILTER_TRIANGLE;
	m_dwLevels = 1;
	m_ColorKey = 0x00000000;

	m_bNonPackedMipTail = FALSE;
	m_bBorder = FALSE;
	m_dwBaseOffset = 0;
	m_dwMipOffset = XGHEADER_CONTIGUOUS_MIP_OFFSET;
}

CBaseTexture::~CBaseTexture()
{
}

HRESULT CBaseTexture::FormatFromString( const CHAR *strFormat, DWORD *pdwIndex, BOOL *pbLinear )
{
	if ( strFormat == NULL )
		return E_INVALIDARG;
	if ( strFormat[0] == '\0' )
		return E_INVALIDARG;

	if ( !strncmp( strFormat, "D3DFMT_LIN_", 11 ) )
	{
		if ( pbLinear )
			( *pbLinear ) = TRUE;
		strFormat += strlen( "D3DFMT_LIN_" );
	}
	else if ( !strncmp( strFormat, "D3DFMT_", 7 ) )
	{
		if ( pbLinear )
			( *pbLinear ) = FALSE;
		strFormat += strlen( "D3DFMT_" );
	}
	else
	{
		return E_INVALIDARG;
	}

	const DWORD dwNumFormats = sizeof( g_TextureFormats ) / sizeof( g_TextureFormats[0] );

	for ( DWORD i = 0; i < dwNumFormats; i++ )
	{
		if ( 0 == lstrcmpi( strFormat, g_TextureFormats[i].strFormat + 7 ) )
		{
			if ( pdwIndex )
				( *pdwIndex ) = i;
			return S_OK;
		}
	}

	return E_FAIL;
}

HRESULT CBaseTexture::FormatFromXboxFormat( DWORD dwXboxFormat, DWORD *pdwIndex )
{
	const DWORD dwNumFormats = sizeof( g_TextureFormats ) / sizeof( g_TextureFormats[0] );

	for ( DWORD i = 0; i < dwNumFormats; i++ )
	{
		if ( dwXboxFormat == g_TextureFormats[i].dwXboxFormat )
		{
			if ( pdwIndex )
				( *pdwIndex ) = i;
			return S_OK;
		}
	}

	return E_FAIL;
}

DWORD CBaseTexture::GetXboxFormat()
{
	DWORD dwFormat = g_TextureFormats[m_dwFormatIndex].dwXboxFormat;
	if ( m_bLinear )
		dwFormat = MAKELINFMT( dwFormat );

	return dwFormat;
}

HRESULT CBaseTexture::LoadImage( nvImage<rgba_t> &image, CImage **ppImage )
{
	CImage *pColorImage = new CImage();
	pColorImage->Load( image );

	( *ppImage ) = pColorImage;

	return S_OK;
}

HRESULT ProcessDDSTexture( D3DTexture *pTexture )
{
	HRESULT hr;

	DWORD NumMipLevels = pTexture->GetLevelCount();

	XGTEXTURE_DESC BaseDesc;
	XGGetTextureDesc( pTexture, 0, &BaseDesc );

	UINT dwBaseSize;
	UINT dwMipSize;
	XGGetTextureLayout( pTexture, NULL, &dwBaseSize, NULL, NULL, 0, NULL, &dwMipSize, NULL, NULL, 0 );

	BOOL bTiled = XGIsTiledFormat( (D3DFORMAT)BaseDesc.Format );

	DWORD dwTextureSize = dwBaseSize + dwMipSize;
	BYTE *pMemory = new BYTE[ dwTextureSize ];
	ZeroMemory( pMemory, dwTextureSize );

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

		if ( MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT2 || MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT4 )
			dwCopyFlags |= XGCOMPRESS_ALPHADIVIDE;

		SrcFormat = (D3DFORMAT)BaseDesc.Format;

		DstFormat = (D3DFORMAT)( BaseDesc.Format & ~D3DFORMAT_TILED_MASK );

		if ( dwCopyFlags == XGCOMPRESS_YUV_DESTINATION )
			DstFormat = (D3DFORMAT)( ( DstFormat & ~D3DFORMAT_ENDIAN_MASK ) );
	}

	if ( FAILED( hr = g_pBundler->PadToAlignment( D3DTEXTURE_ALIGNMENT ) ) )
		return hr;

	// The pixels keep the byte order they have in the file, so the header asks for no swap.
	D3DFORMAT HeaderFormat = (D3DFORMAT)MAKELEFMT( bTiled ? DstFormat | D3DFORMAT_TILED_MASK : DstFormat );
	D3DTexture d3dtex;
	XGSetTextureHeaderEx( BaseDesc.Width, BaseDesc.Height, NumMipLevels, 0,
	                      HeaderFormat, 0, 0, 0, XGHEADER_CONTIGUOUS_MIP_OFFSET,
	                      BaseDesc.RowPitch, &d3dtex, NULL, NULL );

	D3DTexture d3dtexByteSwapped;
	XGEndianSwapMemory( &d3dtexByteSwapped, &d3dtex, XGENDIAN_8IN32, sizeof( DWORD ), sizeof( d3dtex ) / sizeof( DWORD ) );
	g_pBundler->WriteHeader( &d3dtexByteSwapped, sizeof( d3dtexByteSwapped ) );

	for ( DWORD dwLevel = 0; dwLevel < NumMipLevels; dwLevel++ )
	{
		XGTEXTURE_DESC MipDesc;
		XGGetTextureDesc( &d3dtex, dwLevel, &MipDesc );

		DWORD dwMipLevelOffset = XGGetMipLevelOffset( &d3dtex, 0, dwLevel );

		if ( dwLevel > 0 && dwMipSize > 0 )
			dwMipLevelOffset += dwBaseSize;

		D3DLOCKED_RECT lockedRect;
		pTexture->LockRect( dwLevel, &lockedRect, NULL, D3DLOCK_READONLY );
		VOID *pSrcBits = lockedRect.pBits;

		if ( bTiled )
		{
			XGCopySurface( pTempBits,
			               MipDesc.RowPitch, MipDesc.Width, MipDesc.Height, DstFormat, NULL,
			               pSrcBits, lockedRect.Pitch, SrcFormat, NULL,
			               dwCopyFlags, fAlphaThreshold );
			XGTileTextureLevel( BaseDesc.Width, BaseDesc.Height, dwLevel,
			                    XGGetGpuFormat( DstFormat ), dwTileFlags,
			                    pMemory + dwMipLevelOffset, NULL, pTempBits, MipDesc.RowPitch, NULL );
		}
		else
		{
			XGCopySurface( pMemory + dwMipLevelOffset,
			               MipDesc.RowPitch, MipDesc.Width, MipDesc.Height, DstFormat, NULL,
			               pSrcBits, lockedRect.Pitch, SrcFormat, NULL,
			               dwCopyFlags, fAlphaThreshold );
		}

		pTexture->UnlockRect( dwLevel );
	}

	if ( FAILED( g_pBundler->WriteData( pMemory, dwTextureSize ) ) )
		return E_FAIL;

	if ( pMemory )
		delete[] pMemory;
	if ( pTempBits )
		delete[] pTempBits;

	return S_OK;
}

HRESULT ProcessDDSCubeTexture( D3DCubeTexture *pTexture )
{
	HRESULT hr;

	DWORD NumMipLevels = pTexture->GetLevelCount();

	XGTEXTURE_DESC BaseDesc;
	XGGetTextureDesc( pTexture, 0, &BaseDesc );

	UINT dwBaseSize;
	UINT dwMipSize;
	XGGetTextureLayout( pTexture, NULL, &dwBaseSize, NULL, NULL, 0, NULL, &dwMipSize, NULL, NULL, 0 );

	BOOL bTiled = XGIsTiledFormat( (D3DFORMAT)BaseDesc.Format );

	DWORD dwTextureSize = dwBaseSize + dwMipSize;
	BYTE *pMemory = new BYTE[ dwTextureSize ];
	ZeroMemory( pMemory, dwTextureSize );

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

		if ( MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT2 || MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT4 )
			dwCopyFlags |= XGCOMPRESS_ALPHADIVIDE;

		SrcFormat = (D3DFORMAT)BaseDesc.Format;

		DstFormat = (D3DFORMAT)( BaseDesc.Format & ~D3DFORMAT_TILED_MASK );

		if ( dwCopyFlags == XGCOMPRESS_YUV_DESTINATION )
			DstFormat = (D3DFORMAT)( ( DstFormat & ~D3DFORMAT_ENDIAN_MASK ) );
	}

	if ( FAILED( hr = g_pBundler->PadToAlignment( D3DTEXTURE_ALIGNMENT ) ) )
		return hr;

	// The pixels keep the byte order they have in the file, so the header asks for no swap.
	D3DFORMAT HeaderFormat = (D3DFORMAT)MAKELEFMT( bTiled ? DstFormat | D3DFORMAT_TILED_MASK : DstFormat );
	D3DCubeTexture d3dtex;
	XGSetCubeTextureHeaderEx( max( BaseDesc.Width, BaseDesc.Height ), NumMipLevels, 0,
	                          HeaderFormat, 0, 0, 0, XGHEADER_CONTIGUOUS_MIP_OFFSET,
	                          &d3dtex, NULL, NULL );

	D3DCubeTexture d3dtexByteSwapped;
	XGEndianSwapMemory( &d3dtexByteSwapped, &d3dtex, XGENDIAN_8IN32, sizeof( DWORD ), sizeof( d3dtex ) / sizeof( DWORD ) );
	g_pBundler->WriteHeader( &d3dtexByteSwapped, sizeof( d3dtexByteSwapped ) );

	for ( DWORD dwLevel = 0; dwLevel < NumMipLevels; dwLevel++ )
	{
		XGTEXTURE_DESC MipDesc;
		XGGetTextureDesc( &d3dtex, dwLevel, &MipDesc );

		for ( DWORD dwFace = 0; dwFace < 6; dwFace++ )
		{
			D3DLOCKED_RECT lockedRect;
			pTexture->LockRect( (D3DCUBEMAP_FACES)dwFace, dwLevel, &lockedRect, NULL, D3DLOCK_READONLY );

			DWORD dwMipLevelOffset = XGGetMipLevelOffset( &d3dtex, dwFace, dwLevel );

			if ( dwLevel > 0 && dwMipSize > 0 )
				dwMipLevelOffset += dwBaseSize;

			VOID *pSrcBits = lockedRect.pBits;

			if ( bTiled )
			{
				XGCopySurface( pTempBits,
				               MipDesc.RowPitch, MipDesc.Width, MipDesc.Height, DstFormat, NULL,
				               pSrcBits, lockedRect.Pitch, SrcFormat, NULL,
				               dwCopyFlags, fAlphaThreshold );
				XGTileTextureLevel( BaseDesc.Width, BaseDesc.Height, dwLevel,
				                    XGGetGpuFormat( DstFormat ), dwTileFlags,
				                    pMemory + dwMipLevelOffset, NULL, pTempBits, MipDesc.RowPitch, NULL );
			}
			else
			{
				XGCopySurface( pMemory + dwMipLevelOffset,
				               MipDesc.RowPitch, MipDesc.Width, MipDesc.Height, DstFormat, NULL,
				               pSrcBits, lockedRect.Pitch, SrcFormat, NULL,
				               dwCopyFlags, fAlphaThreshold );
			}

			pTexture->UnlockRect( (D3DCUBEMAP_FACES)dwFace, dwLevel );
		}
	}

	if ( FAILED( g_pBundler->WriteData( pMemory, dwTextureSize ) ) )
		return E_FAIL;

	if ( pMemory )
		delete[] pMemory;
	if ( pTempBits )
		delete[] pTempBits;

	return S_OK;
}

HRESULT ProcessDDSVolumeTexture( D3DVolumeTexture *pTexture )
{
	HRESULT hr;

	DWORD NumMipLevels = pTexture->GetLevelCount();

	XGTEXTURE_DESC BaseDesc;
	XGGetTextureDesc( pTexture, 0, &BaseDesc );

	UINT dwBaseSize;
	UINT dwMipSize;
	XGGetTextureLayout( pTexture, NULL, &dwBaseSize, NULL, NULL, 0, NULL, &dwMipSize, NULL, NULL, 0 );

	BOOL bTiled = XGIsTiledFormat( (D3DFORMAT)BaseDesc.Format );

	DWORD dwTextureSize = dwBaseSize + dwMipSize;
	BYTE *pMemory = new BYTE[ dwTextureSize ];
	ZeroMemory( pMemory, dwTextureSize );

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

		if ( MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT2 || MAKELINFMT( BaseDesc.Format ) == D3DFMT_LIN_DXT4 )
			dwCopyFlags |= XGCOMPRESS_ALPHADIVIDE;

		SrcFormat = (D3DFORMAT)BaseDesc.Format;

		DstFormat = (D3DFORMAT)( BaseDesc.Format & ~D3DFORMAT_TILED_MASK );

		if ( dwCopyFlags == XGCOMPRESS_YUV_DESTINATION )
			DstFormat = (D3DFORMAT)( ( DstFormat & ~D3DFORMAT_ENDIAN_MASK ) );
	}

	if ( FAILED( hr = g_pBundler->PadToAlignment( D3DTEXTURE_ALIGNMENT ) ) )
		return hr;

	// The pixels keep the byte order they have in the file, so the header asks for no swap.
	D3DFORMAT HeaderFormat = (D3DFORMAT)MAKELEFMT( bTiled ? DstFormat | D3DFORMAT_TILED_MASK : DstFormat );
	D3DVolumeTexture d3dtex;
	XGSetVolumeTextureHeaderEx( BaseDesc.Width, BaseDesc.Height, BaseDesc.Depth, NumMipLevels, 0,
	                            HeaderFormat, 0, 0, 0, XGHEADER_CONTIGUOUS_MIP_OFFSET,
	                            &d3dtex, NULL, NULL );

	D3DVolumeTexture d3dtexByteSwapped;
	XGEndianSwapMemory( &d3dtexByteSwapped, &d3dtex, XGENDIAN_8IN32, sizeof( DWORD ), sizeof( d3dtex ) / sizeof( DWORD ) );
	g_pBundler->WriteHeader( &d3dtexByteSwapped, sizeof( d3dtexByteSwapped ) );

	for ( DWORD dwLevel = 0; dwLevel < NumMipLevels; dwLevel++ )
	{
		XGTEXTURE_DESC MipDesc;
		XGGetTextureDesc( &d3dtex, dwLevel, &MipDesc );

		D3DLOCKED_BOX lockedBox;
		pTexture->LockBox( dwLevel, &lockedBox, NULL, D3DLOCK_READONLY );

		DWORD dwMipLevelOffset = XGGetMipLevelOffset( &d3dtex, 0, dwLevel );

		if ( dwLevel > 0 && dwMipSize > 0 )
			dwMipLevelOffset += dwBaseSize;

		VOID *pSrcBits = lockedBox.pBits;

		if ( bTiled )
		{
			XGCopyVolume( pTempBits,
			              MipDesc.RowPitch, MipDesc.SlicePitch, MipDesc.Width, MipDesc.Height, MipDesc.Depth, DstFormat, NULL,
			              pSrcBits, lockedBox.RowPitch, lockedBox.SlicePitch, SrcFormat, NULL,
			              dwCopyFlags, fAlphaThreshold );
			XGTileVolumeTextureLevel( BaseDesc.Width, BaseDesc.Height, BaseDesc.Depth, dwLevel,
			                          XGGetGpuFormat( DstFormat ), dwTileFlags,
			                          pMemory + dwMipLevelOffset, NULL, pTempBits, MipDesc.RowPitch, MipDesc.SlicePitch, NULL );
		}
		else
		{
			XGCopyVolume( pMemory + dwMipLevelOffset,
			              MipDesc.RowPitch, MipDesc.SlicePitch, MipDesc.Width, MipDesc.Height, MipDesc.Depth, DstFormat, NULL,
			              pSrcBits, lockedBox.RowPitch, lockedBox.SlicePitch, SrcFormat, NULL,
			              dwCopyFlags, fAlphaThreshold );
		}

		pTexture->UnlockBox( dwLevel );
	}

	if ( FAILED( g_pBundler->WriteData( pMemory, dwTextureSize ) ) )
		return E_FAIL;

	if ( pMemory )
		delete[] pMemory;
	if ( pTempBits )
		delete[] pTempBits;

	return S_OK;
}

HRESULT CBaseTexture::SaveImage( DWORD *pdwDataSize, DWORD dwNumLevels, DWORD dwArraySize, CImage **pSrcImages )
{
	UINT dwBaseSize;
	UINT dwMipSize;
	D3DBaseTexture d3dtex;
	GetTextureHeader( &d3dtex, &dwBaseSize, &dwMipSize );
	D3DBaseTexture *pTextureHeader = &d3dtex;

	XGTEXTURE_DESC BaseDesc;
	XGGetTextureDesc( pTextureHeader, 0, &BaseDesc );

	BOOL bTiled = XGIsTiledFormat( (D3DFORMAT)BaseDesc.Format );

	BYTE *pMemory = new BYTE[ dwBaseSize + dwMipSize ];
	ZeroMemory( pMemory, dwBaseSize + dwMipSize );

	BYTE *pTempBits = NULL;
	if ( bTiled )
		pTempBits = new BYTE[ dwBaseSize + dwMipSize ];

	// Static, because the exceptions below carry a pointer to it out of this function.
	static CHAR strError[256];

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

	for ( DWORD dwLevel = 0; dwLevel < dwNumLevels; dwLevel++ )
	{
		XGTEXTURE_DESC MipDesc;
		XGGetTextureDesc( pTextureHeader, dwLevel, &MipDesc );

		for ( DWORD dwArrayIndex = 0; dwArrayIndex < dwArraySize; dwArrayIndex++ )
		{
			DWORD dwMipLevelOffset = XGGetMipLevelOffset( pTextureHeader, dwArrayIndex, dwLevel );

			if ( dwLevel > 0 && dwMipSize > 0 )
				dwMipLevelOffset += dwBaseSize;

			HRESULT hr = pSrcImages[dwArrayIndex]->Resize( MipDesc.Width, MipDesc.Height, IMG_FILTER_BOX, 0 );
			if ( FAILED( hr ) )
			{
				sprintf( strError, "Image resize Error: %08x", hr );
				throw strError;
			}
			VOID *pSrcBits = pSrcImages[dwArrayIndex]->m_pData;
			DWORD dwSrcPitch = sizeof( D3DXCOLOR ) * MipDesc.Width;

			if ( bTiled )
			{
				hr = XGCopySurface( pTempBits,
				                    MipDesc.RowPitch, MipDesc.Width, MipDesc.Height, DstFormat, NULL,
				                    pSrcBits, dwSrcPitch, SrcFormat, NULL,
				                    dwCopyFlags, fAlphaThreshold );
				if ( FAILED( hr ) )
				{
					sprintf( strError, "XGCopySurface Error: %08x", hr );
					throw strError;
				}
				XGTileTextureLevel( BaseDesc.Width, BaseDesc.Height, dwLevel,
				                    XGGetGpuFormat( DstFormat ), dwTileFlags,
				                    pMemory + dwMipLevelOffset, NULL, pTempBits, MipDesc.RowPitch, NULL );
			}
			else
			{
				XGCopySurface( pMemory + dwMipLevelOffset,
				               MipDesc.RowPitch, MipDesc.Width, MipDesc.Height, DstFormat, NULL,
				               pSrcBits, dwSrcPitch, SrcFormat, NULL,
				               dwCopyFlags, fAlphaThreshold );
			}
		}
	}

	if ( BaseDesc.Width == 2048 )
	{
		BOOL bAllBlack = TRUE;
		for ( BYTE *pByte = pMemory; pByte < pMemory + dwBaseSize; pByte++ )
		{
			if ( *pByte )
			{
				bAllBlack = FALSE;
				break;
			}
		}
		if ( bAllBlack )
			throw (const char *)"Top mip map of texture is all black. That's probably wrong";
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
