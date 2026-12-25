#pragma once

#include "LoadImage.h"
#include "BaseTexture.h"

class CTexture2D : public CBaseTexture
{
	CHAR m_strSource[MAX_PATH];
	CHAR m_strAlphaSource[MAX_PATH];
	DWORD m_dwWidth;
	DWORD m_dwHeight;
	bool m_bAllowResize;

	CImage *m_pImage;

	virtual HRESULT GetTextureHeader( D3DBaseTexture *pTextureHeader, UINT *pdwBaseSize = NULL, UINT *pdwMipSize = NULL );

	HRESULT SaveTexture();
	HRESULT LoadTexture( nvImage<rgba_t> &image );
	HRESULT SetupTexture();
	HRESULT SaveHeaderInfo( DWORD *pdwHeaderSize );

public:
	HRESULT Process( nvImage<rgba_t> &image, const CHAR *strFormat, bool bAllowResize, DWORD dwLevels );

	CTexture2D();
	~CTexture2D();
};
