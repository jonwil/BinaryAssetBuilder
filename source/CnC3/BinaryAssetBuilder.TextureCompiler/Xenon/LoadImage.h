#pragma once

#define IMG_FILTER_DEFAULT         ((UINT) -1)
#define IMG_FILTER_NONE            (1 << 0)
#define IMG_FILTER_POINT           (2 << 0)
#define IMG_FILTER_LINEAR          (3 << 0)
#define IMG_FILTER_TRIANGLE        (4 << 0)
#define IMG_FILTER_BOX             (5 << 0)

#define IMG_FILTER_MIRROR_U        (1 << 16)
#define IMG_FILTER_MIRROR_V        (2 << 16)
#define IMG_FILTER_MIRROR_W        (4 << 16)
#define IMG_FILTER_MIRROR          (7 << 16)
#define IMG_FILTER_DITHER          (8 << 16)

enum IMGFORMAT
{
	IMGFMT_UNKNOWN,

	// Load formats
	IMGFMT_A8R8G8B8,
	IMGFMT_X8R8G8B8,
	IMGFMT_R5G6B5,
	IMGFMT_X1R5G5B5,
	IMGFMT_A1R5G5B5,
	IMGFMT_A4R4G4B4,
	IMGFMT_P8,
	IMGFMT_L8,
	IMGFMT_A8L8,

	// HDR format
	IMGFMT_R32G32B32A32F,

	// Additional conversion formats
	IMGFMT_X4R4G4B4,
	IMGFMT_A8,
	IMGFMT_V8U8,
	IMGFMT_L6V5U5,
	IMGFMT_Q8W8V8U8,
	IMGFMT_X8L8V8U8,
	IMGFMT_V16U16,
	IMGFMT_UYVY,
};

class CImage
{
public:
	VOID *m_pData;
	DWORD m_nFormat;
	DWORD Unknown08;
	DWORD m_Width;
	DWORD m_Height;
	DWORD m_Pitch;
	PALETTEENTRY *m_pPalette;

	HRESULT Load( nvImage<rgba_t> &image )
	{
		Unknown08 = 1;
		m_nFormat = IMGFMT_R32G32B32A32F;
		m_Pitch = image.width() * sizeof( D3DXCOLOR );
		m_Width = image.width();
		m_Height = image.height();
		m_pData = new D3DXCOLOR[ m_Width * m_Height ];

		for ( DWORD i = 0; i < m_Width * m_Height; i++ )
		{
			D3DXCOLOR *pDst = (D3DXCOLOR *)m_pData + i;
			rgba_t *pSrc = &image[ i ];

			pDst->r = pSrc->r / 255.0;
			pDst->g = pSrc->g / 255.0;
			pDst->b = pSrc->b / 255.0;
			pDst->a = pSrc->a / 255.0;
		}

		return S_OK;
	}

	HRESULT LoadRAD( const VOID *pvData, DWORD cbData );
	HRESULT ConvertToFloat();
	HRESULT Resize( DWORD dwWidth, DWORD dwHeight, DWORD dwFilter, DWORD dwColorKey );
	HRESULT Clone( CImage **ppClonedImage );

	CImage();
	~CImage();
};
