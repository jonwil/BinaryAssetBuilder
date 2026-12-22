#pragma once

class CImage;

class CBaseTexture
{
protected:
	virtual HRESULT LoadImage( nvImage<rgba_t> &image, CImage **ppImage );
	virtual HRESULT SaveImage( DWORD *pdwDataSize, DWORD dwLevels, DWORD dwArraySize, CImage **pImages );

	virtual HRESULT GetTextureHeader( D3DBaseTexture *pTextureHeader, UINT *pdwBaseSize = NULL, UINT *pdwMipSize = NULL ) = 0;

public:
	CHAR m_strFormat[MAX_PATH];
	DWORD m_dwFormatIndex;
	BOOL m_bLinear;

	DWORD m_dwFilter;
	DWORD m_dwLevels;
	DWORD m_ColorKey;

	BOOL m_bNonPackedMipTail;
	BOOL m_bBorder;
	DWORD m_dwBaseOffset;
	DWORD m_dwMipOffset;

	static HRESULT FormatFromString( const CHAR *strFormat, DWORD *pdwIndex = NULL, BOOL *pbLinear = NULL );
	static HRESULT FormatFromXboxFormat( DWORD dwXboxFormat, DWORD *pdwIndex = NULL );
	DWORD GetXboxFormat();

	CBaseTexture();
	~CBaseTexture();
};

HRESULT ProcessDDSTexture( D3DTexture *pTexture );
HRESULT ProcessDDSCubeTexture( D3DCubeTexture *pTexture );
HRESULT ProcessDDSVolumeTexture( D3DVolumeTexture *pTexture );
