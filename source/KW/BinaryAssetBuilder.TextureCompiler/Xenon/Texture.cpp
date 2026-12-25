#pragma unmanaged

#include <windows.h>
#include <stdio.h>
#include <math.h>
#include "d3d9.h"
#include "xgraphics.h"
#include "d3dx9math.h"
#include <dxtlib/dxtlib.h>
#include "XenonBundler.h"
#include "Texture.h"

CTexture2D::CTexture2D()
	: CBaseTexture()
{
	m_strSource[0] = 0;
	m_strAlphaSource[0] = 0;
	m_pImage = NULL;
	m_dwWidth = 0;
	m_dwHeight = 0;
	m_bAllowResize = false;
}

CTexture2D::~CTexture2D()
{
	delete m_pImage;
}

HRESULT CTexture2D::Process( nvImage<rgba_t> &image, const CHAR *strFormat, bool bAllowResize, DWORD dwLevels )
{
	HRESULT hr;

	m_strSource[0] = 0;
	m_strAlphaSource[0] = 0;
	strcpy( m_strFormat, strFormat );
	m_dwLevels = dwLevels;
	m_bAllowResize = bAllowResize;

	hr = LoadTexture( image );
	if ( FAILED( hr ) )
		return hr;

	return SaveTexture();
}

HRESULT CTexture2D::SaveTexture()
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

HRESULT CTexture2D::LoadTexture( nvImage<rgba_t> &image )
{
	HRESULT hr;

	hr = LoadImage( image, &m_pImage );
	if ( FAILED( hr ) )
	{
		g_pBundler->ErrorMsg( "Couldn't create the internal image from the in memory RGBAImage." );
		return hr;
	}

	return SetupTexture();
}

HRESULT CTexture2D::SetupTexture()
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

	m_dwWidth = m_pImage->m_Width;
	m_dwHeight = m_pImage->m_Height;

	if ( m_bAllowResize )
	{
		while ( m_dwWidth > 256 || m_dwHeight > 256 )
		{
			m_dwWidth >>= 1;
			m_dwHeight >>= 1;
		}
	}

	DWORD dwXboxFormat = GetXboxFormat();
	if ( dwXboxFormat == D3DFMT_DXT4 && m_pImage->Unknown08 != 1 && m_pImage->Unknown08 != 6 )
	{
		// SDK bug: stores the HRESULT of the lookup, not the index it finds.
		m_dwFormatIndex = FormatFromXboxFormat( D3DFMT_DXT1 );
		lstrcpyA( m_strFormat, "D3DFMT_DXT1" );
	}

	DWORD dwLevels;
	{
		DWORD dwValue = max( m_dwWidth, m_dwHeight );
		dwLevels = 1UL + (DWORD)( logf( (FLOAT)dwValue ) / logf( 2.0f ) );

		if ( m_dwLevels < 1 || m_dwLevels > dwLevels )
			m_dwLevels = dwLevels;
	}

	return m_pImage->Resize( m_dwWidth, m_dwHeight, m_dwFilter, 0 );
}

HRESULT CTexture2D::GetTextureHeader( D3DBaseTexture *pTextureHeader, UINT *pdwBaseSize, UINT *pdwMipSize )
{
	DWORD Usage = 0;
	INT ExpBias = 0;
	UINT Pitch = 0;
	DWORD Flags = 0;
	if ( m_bNonPackedMipTail )
		Flags |= XGHEADEREX_NONPACKED;
	if ( m_bBorder )
		Flags |= XGHEADEREX_BORDER;

	XGSetTextureHeaderEx( m_dwWidth, m_dwHeight, m_dwLevels, Usage,
	                      (D3DFORMAT)GetXboxFormat(), ExpBias, Flags,
	                      m_dwBaseOffset, m_dwMipOffset, Pitch,
	                      (D3DTexture *)pTextureHeader, pdwBaseSize, pdwMipSize );
	return S_OK;
}

HRESULT CTexture2D::SaveHeaderInfo( DWORD *pdwHeaderSize )
{
	HRESULT hr;

	if ( FAILED( hr = g_pBundler->PadToAlignment( D3DTEXTURE_ALIGNMENT ) ) )
		return hr;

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
