#pragma once

class CXD3DXBlt
{

	HRESULT BltPoint();
	HRESULT BltBox();
	HRESULT BltLinear();
	HRESULT BltTriangle();

	DWORD m_dwFilter;

	D3DXCOLOR* m_pbSrcData;
	UINT       m_uSrcWidth;
	UINT       m_uSrcHeight;
	UINT       m_uSrcPitch;
	D3DXCOLOR  m_ColorKey;

	D3DXCOLOR* m_pbDstData;
	UINT       m_uDstWidth;
	UINT       m_uDstHeight;
	UINT       m_uDstPitch;

	void Decode( UINT uRow, D3DXCOLOR* pColors );
	void Encode( UINT uRow, D3DXCOLOR* pColors );

public:
	HRESULT Blt( VOID* pDstData, DWORD dwDstWidth, DWORD dwDstHeight,
				 VOID* pSrcData, DWORD dwSrcWidth, DWORD dwSrcHeight,
				 DWORD dwColorKey, DWORD dwFilter );
};
