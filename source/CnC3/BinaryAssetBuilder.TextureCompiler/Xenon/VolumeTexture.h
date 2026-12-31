#pragma once

#include "LoadImage.h"
#include "BaseTexture.h"

class CVolumeTexture : public CBaseTexture
{
	CImage *m_pImage;
	DWORD m_dwWidth;
	DWORD m_dwHeight;
	DWORD m_dwDepth;

	virtual HRESULT GetTextureHeader( D3DBaseTexture *pTextureHeader, UINT *pdwBaseSize = NULL, UINT *pdwMipSize = NULL );
	virtual HRESULT SaveImage( DWORD *pdwDataSize, DWORD dwLevels, DWORD dwArraySize, CImage **pImages );

	HRESULT SaveTexture();
	HRESULT LoadTexture( nvImage<rgba_t> &image, const CHAR *strFormat );
	HRESULT SetupTexture();
	HRESULT SaveHeaderInfo( DWORD *pdwHeaderSize );

public:
	HRESULT Process( nvImage<rgba_t> &image, const CHAR *strFormat, DWORD dwLevels );

	CVolumeTexture();
	~CVolumeTexture();
};
