#pragma once

struct D3DDevice;

class XenonBundler
{
public:
	BYTE *m_pHeaderData;
	DWORD m_dwHeaderSize;
	DWORD m_dwHeaderReserveSize;

	BYTE *m_pData;
	DWORD m_dwDataSize;
	DWORD m_dwDataReserveSize;

public:
	HRESULT PadToAlignment( DWORD dwAlign );
	HRESULT WriteHeader( const VOID *pData, DWORD dwNumBytes );
	HRESULT WriteData( const VOID *pData, DWORD dwNumBytes );

	DWORD GetDataOffset()
	{
		return m_dwDataSize;
	}

	void ErrorMsg( const CHAR *strFormat, ... )
	{
	}

	HRESULT Process2DTexture( nvImage<rgba_t> &image, const CHAR *strFormat, bool bAllowResize, DWORD dwLevels );
	HRESULT Process3DTexture( nvImage<rgba_t> &image, const CHAR *strFormat, DWORD dwLevels );
	HRESULT ProcessDDS( const WCHAR *strFilename, D3DDevice *pDevice );

	XenonBundler( DWORD dwHeaderReserveSize, DWORD dwDataReserveSize );
	~XenonBundler();
};

extern XenonBundler *g_pBundler;

inline DWORD ReverseEndianness( DWORD in )
{
	DWORD out;
	( (BYTE *)&out )[0] = ( (BYTE *)&in )[3];
	( (BYTE *)&out )[1] = ( (BYTE *)&in )[2];
	( (BYTE *)&out )[2] = ( (BYTE *)&in )[1];
	( (BYTE *)&out )[3] = ( (BYTE *)&in )[0];
	return out;
}
