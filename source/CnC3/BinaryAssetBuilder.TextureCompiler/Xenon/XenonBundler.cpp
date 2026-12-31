#pragma unmanaged

#include <windows.h>
#include <string>
#include <d3d9.h>
#include <d3dx9.h>
#include <xgraphics.h>
#include "d3dx9math.h"
#include <dxtlib/dxtlib.h>
#include "XenonBundler.h"
#include "LoadImage.h"
#include "BaseTexture.h"
#include "Texture.h"
#include "VolumeTexture.h"

XenonBundler *g_pBundler;

XenonBundler::XenonBundler( DWORD dwHeaderReserveSize, DWORD dwDataReserveSize )
{
	m_pHeaderData = (BYTE *)malloc( dwHeaderReserveSize );
	m_dwHeaderSize = 0;
	m_dwHeaderReserveSize = dwHeaderReserveSize;
	m_pData = (BYTE *)malloc( dwDataReserveSize );
	m_dwDataSize = 0;
	m_dwDataReserveSize = dwDataReserveSize;
	g_pBundler = this;
}

XenonBundler::~XenonBundler()
{
	if ( m_pData )
		free( m_pData );
	if ( m_pHeaderData )
		free( m_pHeaderData );
	m_pData = NULL;
	m_pHeaderData = NULL;
	g_pBundler = NULL;
}

HRESULT XenonBundler::PadToAlignment( DWORD dwAlign )
{
	HRESULT hr = S_OK;

	if ( m_dwDataSize % dwAlign )
	{
		DWORD dwPadding;
		if ( dwPadding = dwAlign - m_dwDataSize % dwAlign )
		{
			BYTE *pPadding = (BYTE *)malloc( dwPadding );
			memset( pPadding, 0, dwPadding );
			hr = WriteData( pPadding, dwPadding );
			free( pPadding );
		}
	}

	return hr;
}

HRESULT XenonBundler::WriteHeader( const VOID *pData, DWORD dwNumBytes )
{
	if ( m_dwHeaderSize + dwNumBytes > m_dwHeaderReserveSize )
	{
		DWORD dwReserveSize = m_dwHeaderReserveSize;
		while ( m_dwHeaderSize + dwNumBytes > dwReserveSize )
			dwReserveSize *= 2;

		BYTE *pHeaderData = (BYTE *)realloc( m_pHeaderData, dwReserveSize );
		if ( !pHeaderData )
			return E_OUTOFMEMORY;
		m_pHeaderData = pHeaderData;
		m_dwHeaderReserveSize = dwReserveSize;
	}

	memcpy( m_pHeaderData + m_dwHeaderSize, pData, dwNumBytes );
	m_dwHeaderSize += dwNumBytes;

	return S_OK;
}

HRESULT XenonBundler::WriteData( const VOID *pData, DWORD dwNumBytes )
{
	if ( m_dwDataSize + dwNumBytes > m_dwDataReserveSize )
	{
		DWORD dwReserveSize = m_dwDataReserveSize;
		while ( m_dwDataSize + dwNumBytes > dwReserveSize )
			dwReserveSize *= 2;

		BYTE *pData = (BYTE *)realloc( m_pData, dwReserveSize );
		if ( !pData )
			return E_OUTOFMEMORY;
		m_pData = pData;
		m_dwDataReserveSize = dwReserveSize;
	}

	memcpy( m_pData + m_dwDataSize, pData, dwNumBytes );
	m_dwDataSize += dwNumBytes;

	return S_OK;
}

HRESULT XenonBundler::Process2DTexture( nvImage<rgba_t> &image, const CHAR *strFormat, bool bAllowResize, DWORD dwLevels )
{
	m_dwHeaderSize = 0;
	m_dwDataSize = 0;

	CTexture2D texture;
	return texture.Process( image, strFormat, bAllowResize, dwLevels );
}

HRESULT XenonBundler::Process3DTexture( nvImage<rgba_t> &image, const CHAR *strFormat, DWORD dwLevels )
{
	m_dwHeaderSize = 0;
	m_dwDataSize = 0;

	CVolumeTexture texture;
	return texture.Process( image, strFormat, dwLevels );
}

HRESULT XenonBundler::ProcessDDS( const WCHAR *strFilename, D3DDevice *pDevice )
{
	m_dwHeaderSize = 0;
	m_dwDataSize = 0;

	D3DXIMAGE_INFO ImageInfo;
	HRESULT hr = D3DXGetImageInfoFromFileW( strFilename, &ImageInfo );
	if ( FAILED( hr ) )
		return hr;

	switch ( ImageInfo.ResourceType )
	{
	case D3DRTYPE_TEXTURE:
		{
			D3DTexture *pTexture = NULL;
			hr = D3DXCreateTextureFromFileW( pDevice, strFilename, &pTexture );
			if ( SUCCEEDED( hr ) && pTexture )
				hr = ProcessDDSTexture( pTexture );
			if ( pTexture )
				pTexture->Release();
			break;
		}
	case D3DRTYPE_CUBETEXTURE:
		{
			D3DCubeTexture *pCubeTexture = NULL;
			hr = D3DXCreateCubeTextureFromFileW( pDevice, strFilename, &pCubeTexture );
			if ( SUCCEEDED( hr ) && pCubeTexture )
				hr = ProcessDDSCubeTexture( pCubeTexture );
			if ( pCubeTexture )
				pCubeTexture->Release();
			break;
		}
	case D3DRTYPE_VOLUMETEXTURE:
		{
			D3DVolumeTexture *pVolumeTexture = NULL;
			hr = D3DXCreateVolumeTextureFromFileW( pDevice, strFilename, &pVolumeTexture );
			if ( SUCCEEDED( hr ) && pVolumeTexture )
				hr = ProcessDDSVolumeTexture( pVolumeTexture );
			if ( pVolumeTexture )
				pVolumeTexture->Release();
			break;
		}
	default:
		hr = E_FAIL;
	}

	return hr;
}
