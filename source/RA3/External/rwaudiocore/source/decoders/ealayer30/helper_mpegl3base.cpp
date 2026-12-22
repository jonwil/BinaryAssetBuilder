#include "rw/audio/core/private/helper_mpegl3base.h"
#include "rw/audio/core/scalesamples.h"
#include "rw/audio/core/detectcpu.h"
#include "rw/audio/core/util.h"
#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

const char HELPER_CMpegLayer3Base::slen[2][16] =
{
	{ 0, 0, 0, 0, 3, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4 },
	{ 0, 1, 2, 3, 0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 2, 3 }
};

const unsigned char HELPER_CMpegBase::sNumSfbBlock[6][3][4] =
{
	{
		6, 5, 5, 5,
		9, 9, 9, 9,
		6, 9, 9, 9
	},
	{
		6, 5, 7, 3,
		9, 9, 12, 6,
		6, 9, 12, 6
	},
	{
		11, 10, 0, 0,
		18, 18, 0, 0,
		15, 18, 0, 0
	},
	{
		7, 7, 7, 0,
		12, 12, 12, 0,
		6, 15, 12, 0
	},
	{
		6, 6, 6, 3,
		12, 9, 9, 6,
		6, 12, 9, 6
	},
	{
		8, 8, 5, 0,
		15, 12, 9, 0,
		6, 18, 9, 0
	}
};

static const char HELPER_pretab[22] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 3, 2, 0 };

const float HELPER_CMpegLayer3Base::sTwoToNegativeQuarterPower[256] =
{
	2435.496f, 2048.0f, 1722.1559f, 1448.1547f, 1217.748f, 1024.0f, 861.07794f, 724.07733f,
	608.874f, 512.0f, 430.53897f, 362.03867f, 304.437f, 256.0f, 215.26949f, 181.01933f,
	152.2185f, 128.0f, 107.63474f, 90.50967f, 76.10925f, 64.0f, 53.81737f, 45.254833f,
	38.054626f, 32.0f, 26.908686f, 22.627417f, 19.027313f, 16.0f, 13.454343f, 11.313708f,
	9.513657f, 8.0f, 6.7271714f, 5.656854f, 4.7568283f, 4.0f, 3.3635857f, 2.828427f,
	2.3784142f, 2.0f, 1.6817929f, 1.4142135f, 1.1892071f, 1.0f, 0.8408964f, 0.70710677f,
	0.59460354f, 0.5f, 0.4204482f, 0.35355338f, 0.29730177f, 0.25f, 0.2102241f, 0.17677669f,
	0.14865088f, 0.125f, 0.10511205f, 0.088388346f, 0.07432544f, 0.0625f, 0.052556027f, 0.044194173f,
	0.03716272f, 0.03125f, 0.026278013f, 0.022097087f, 0.01858136f, 0.015625f, 0.013139007f, 0.011048543f,
	0.00929068f, 0.0078125f, 0.0065695033f, 0.0055242716f, 0.00464534f, 0.00390625f, 0.0032847517f, 0.0027621358f,
	0.00232267f, 0.001953125f, 0.0016423758f, 0.0013810679f, 0.001161335f, 0.0009765625f, 0.0008211879f, 0.00069053395f,
	0.0005806675f, 0.00048828125f, 0.00041059396f, 0.00034526698f, 0.00029033376f, 0.00024414062f, 0.00020529698f, 0.00017263349f,
	0.00014516688f, 0.00012207031f, 0.00010264849f, 8.6316744e-05f, 7.258344e-05f, 6.1035156e-05f, 5.1324245e-05f, 4.3158372e-05f,
	3.629172e-05f, 3.0517578e-05f, 2.5662122e-05f, 2.1579186e-05f, 1.814586e-05f, 1.5258789e-05f, 1.2831061e-05f, 1.0789593e-05f,
	9.07293e-06f, 7.6293945e-06f, 6.4155306e-06f, 5.3947965e-06f, 4.536465e-06f, 3.8146973e-06f, 3.2077653e-06f, 2.6973983e-06f,
	2.2682325e-06f, 1.9073486e-06f, 1.6038827e-06f, 1.3486991e-06f, 1.1341162e-06f, 9.536743e-07f, 8.019413e-07f, 6.7434956e-07f,
	5.670581e-07f, 4.7683716e-07f, 4.0097066e-07f, 3.3717478e-07f, 2.8352906e-07f, 2.3841858e-07f, 2.0048533e-07f, 1.6858739e-07f,
	1.4176453e-07f, 1.1920929e-07f, 1.00242666e-07f, 8.4293696e-08f, 7.0882265e-08f, 5.9604645e-08f, 5.0121333e-08f, 4.2146848e-08f,
	3.5441133e-08f, 2.9802322e-08f, 2.5060666e-08f, 2.1073424e-08f, 1.7720566e-08f, 1.4901161e-08f, 1.2530333e-08f, 1.0536712e-08f,
	8.860283e-09f, 7.450581e-09f, 6.2651666e-09f, 5.268356e-09f, 4.4301416e-09f, 3.7252903e-09f, 3.1325833e-09f, 2.634178e-09f,
	2.2150708e-09f, 1.8626451e-09f, 1.5662917e-09f, 1.317089e-09f, 1.1075354e-09f, 9.313226e-10f, 7.831458e-10f, 6.585445e-10f,
	5.537677e-10f, 4.656613e-10f, 3.915729e-10f, 3.2927225e-10f, 2.7688385e-10f, 2.3283064e-10f, 1.9578646e-10f, 1.6463612e-10f,
	1.3844192e-10f, 1.1641532e-10f, 9.789323e-11f, 8.231806e-11f, 6.922096e-11f, 5.820766e-11f, 4.8946614e-11f, 4.115903e-11f,
	3.461048e-11f, 2.910383e-11f, 2.4473307e-11f, 2.0579516e-11f, 1.730524e-11f, 1.4551915e-11f, 1.22366535e-11f, 1.0289758e-11f,
	8.65262e-12f, 7.275958e-12f, 6.1183268e-12f, 5.144879e-12f, 4.32631e-12f, 3.637979e-12f, 3.0591634e-12f, 2.5724394e-12f,
	2.163155e-12f, 1.8189894e-12f, 1.5295817e-12f, 1.2862197e-12f, 1.0815775e-12f, 9.094947e-13f, 7.6479085e-13f, 6.4310986e-13f,
	5.4078877e-13f, 4.5474735e-13f, 3.8239542e-13f, 3.2155493e-13f, 2.7039438e-13f, 2.2737368e-13f, 1.9119771e-13f, 1.6077747e-13f,
	1.3519719e-13f, 1.1368684e-13f, 9.5598856e-14f, 8.038873e-14f, 6.7598596e-14f, 5.684342e-14f, 4.7799428e-14f, 4.0194366e-14f,
	3.3799298e-14f, 2.842171e-14f, 2.3899714e-14f, 2.0097183e-14f, 1.6899649e-14f, 1.4210855e-14f, 1.1949857e-14f, 1.00485916e-14f,
	8.4498245e-15f, 7.1054274e-15f, 5.9749285e-15f, 5.0242958e-15f, 4.2249122e-15f, 3.5527137e-15f, 2.9874642e-15f, 2.5121479e-15f,
	2.1124561e-15f, 1.7763568e-15f, 1.4937321e-15f, 1.2560739e-15f, 1.0562281e-15f, 8.881784e-16f, 7.4686606e-16f, 6.2803697e-16f,
	5.2811403e-16f, 4.440892e-16f, 3.7343303e-16f, 3.1401849e-16f, 2.6405702e-16f, 2.220446e-16f, 1.8671652e-16f, 1.5700924e-16f
};

const float *HELPER_CMpegLayer3Base::spTwoToNegativeQuarterPower2 = sTwoToNegativeQuarterPower + 45;

__declspec( align( 16 ) ) static const float HELPER_sToPowerOf4over3CoefficientsTablePC[9][4] =
{
	-14914.716f, 16.463722f, 0.00074612594f, -8.8901135e-09f,
	-5918.9087f, 13.0672655f, 0.0011844011f, -2.822435e-08f,
	-2348.9207f, 10.371495f, 0.0018801194f, -8.960673e-08f,
	-932.16974f, 8.231861f, 0.0029845037f, -2.8448363e-07f,
	-369.9318f, 6.5336328f, 0.0047376044f, -9.031792e-07f,
	-146.80754f, 5.1857476f, 0.0075204778f, -2.8674153e-06f,
	-63.75303f, 4.215323f, 0.011353272f, -7.982622e-06f,
	-25.231173f, 3.3432617f, 0.018050043f, -2.5446145e-05f,
	-9.957941f, 2.649656f, 0.02874168f, -8.1446684e-05f
};

const float HELPER_CMpegLayer3Base::sToPowerOf4over3Coefficients0To31[32] =
{
	0.0f, 1.0f, 2.519842f, 4.326749f, 6.349604f, 8.54988f, 10.902724f, 13.390518f,
	16.0f, 18.720755f, 21.544348f, 24.463781f, 27.473143f, 30.56735f, 33.741993f, 36.99318f,
	40.317474f, 43.71179f, 47.173344f, 50.69963f, 54.288353f, 57.93741f, 61.644863f, 65.40894f,
	69.22798f, 73.10044f, 77.024895f, 81.0f, 85.02449f, 89.09719f, 93.21697f, 97.3828f
};

const HELPER_SBI HELPER_CMpegLayer3Base::sfBandIndex[6] =
{
	{
		{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
		{ 0, 4, 8, 12, 18, 24, 32, 42, 56, 74, 100, 132, 174, 192 }
	},
	{
		{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 114, 136, 162, 194, 232, 278, 330, 394, 464, 540, 576 },
		{ 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 136, 180, 192 }
	},
	{
		{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
		{ 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 134, 174, 192 }
	},
	{
		{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 52, 62, 74, 90, 110, 134, 162, 196, 238, 288, 342, 418, 576 },
		{ 0, 4, 8, 12, 16, 22, 30, 40, 52, 66, 84, 106, 136, 192 }
	},
	{
		{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 42, 50, 60, 72, 88, 106, 128, 156, 190, 230, 276, 330, 384, 576 },
		{ 0, 4, 8, 12, 16, 22, 28, 38, 50, 64, 80, 100, 126, 192 }
	},
	{
		{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 54, 66, 82, 102, 126, 156, 194, 240, 296, 364, 448, 550, 576 },
		{ 0, 4, 8, 12, 16, 22, 30, 42, 58, 78, 104, 138, 180, 192 }
	}
};

static const float HELPER_TAN12[16] =
{
	0.0f, 0.2679492f, 0.57735026f, 1.0f, 1.7320508f, 3.732051f, 1e+11f, -3.732051f,
	-1.7320508f, -1.0f, -0.57735026f, -0.2679492f, 0.0f, 0.2679492f, 0.57735026f, 1.0f
};

static const float HELPER_io[2][32] =
{
	{
		1.0f, 0.8408964f, 0.70710677f, 0.59460354f, 0.5f, 0.4204482f, 0.35355338f, 0.29730177f,
		0.25f, 0.2102241f, 0.17677669f, 0.14865088f, 0.125f, 0.10511205f, 0.088388346f, 0.07432544f,
		0.0625f, 0.052556027f, 0.044194173f, 0.03716272f, 0.03125f, 0.026278013f, 0.022097087f, 0.01858136f,
		0.015625f, 0.013139007f, 0.011048543f, 0.00929068f, 0.0078125f, 0.0065695033f, 0.0055242716f, 0.00464534f
	},
	{
		1.0f, 0.70710677f, 0.5f, 0.35355338f, 0.25f, 0.17677669f, 0.125f, 0.088388346f,
		0.0625f, 0.044194173f, 0.03125f, 0.022097087f, 0.015625f, 0.011048543f, 0.0078125f, 0.0055242716f,
		0.00390625f, 0.0027621358f, 0.001953125f, 0.0013810679f, 0.0009765625f, 0.00069053395f, 0.00048828125f, 0.00034526698f,
		0.00024414062f, 0.00017263349f, 0.00012207031f, 8.6316744e-05f, 6.1035156e-05f, 4.3158372e-05f, 3.0517578e-05f, 2.1579186e-05f
	}
};

const HELPER_AntiAliasCoefficients HELPER_CMpegLayer3Base::sAntiAliasCoefficients =
{
	{
		0.8574929f, 0.881742f, 0.94962865f, 0.9833146f, 0.9955178f, 0.9991606f, 0.9998992f, 0.99999315f
	},
	{
		-0.51449573f, -0.47173196f, -0.31337744f, -0.1819132f, -0.09457419f, -0.040965583f, -0.014198569f, -0.0036999746f
	}
};

__declspec( align( 16 ) ) static const float HELPER_win[4][36] =
{
	{
		0.016141215f, 0.05360318f, 0.100707136f, 0.16280818f, 0.5f, 0.38388735f,
		0.6206114f, 1.1659756f, 3.8720753f, -4.225629f, -1.519529f, -0.97416484f,
		-0.73744076f, -1.2071068f, -0.5163616f, -0.45426053f, -0.40715656f, -0.3696946f,
		-0.3387627f, -0.31242222f, -0.28939587f, -0.26880082f, -0.5f, -0.23251417f,
		-0.21596715f, -0.20004979f, -0.18449493f, -0.16905846f, -0.15350361f, -0.13758625f,
		-0.12103922f, -0.20710678f, -0.084752575f, -0.06415752f, -0.041131172f, -0.014790705f,
	},
	{
		0.016141215f, 0.05360318f, 0.100707136f, 0.16280818f, 0.5f, 0.38388735f,
		0.6206114f, 1.1659756f, 3.8720753f, -4.225629f, -1.519529f, -0.97416484f,
		-0.73744076f, -1.2071068f, -0.5163616f, -0.45426053f, -0.40715656f, -0.3696946f,
		-0.33908543f, -0.3151181f, -0.29642227f, -0.28184548f, -0.5411961f, -0.2621323f,
		-0.25387916f, -0.2329629f, -0.19852729f, -0.15233535f, -0.0964964f, -0.03342383f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
	},
	{
		0.0483008f, 0.15715657f, 0.28325045f, 0.42953748f, 1.2071068f, 0.8242648f,
		1.1451749f, 1.769529f, 4.5470223f, -3.489053f, -0.7329629f, -0.15076515f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
	},
	{
		-0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f,
		0.15076514f, 0.7329629f, 3.489053f, -4.5470223f, -1.769529f, -1.1451749f,
		-0.8313774f, -1.306563f, -0.54142016f, -0.46528974f, -0.4106699f, -0.3700468f,
		-0.3387627f, -0.31242222f, -0.28939587f, -0.26880082f, -0.5f, -0.23251417f,
		-0.21596715f, -0.20004979f, -0.18449493f, -0.16905846f, -0.15350361f, -0.13758625f,
		-0.12103922f, -0.20710678f, -0.084752575f, -0.06415752f, -0.041131172f, -0.014790705f
	}
};

static int HELPER_LeadingZeroesCount( unsigned int value )
{
	int bit;
	__asm
	{
		mov		eax, value
		bsr		eax, eax
		mov		bit, eax
	}
	return 31 - bit;
}

void HELPER_CMpegLayer3Base::SToPowerOf4over3( int count, short *pIn, float *pOut )
{
	short *pSrc = pIn;
	float *pDst = pOut;
	int blockCount = count & ~3;
	count -= blockCount;
	for ( int i = 0; i < blockCount; i += 4 )
	{
		__declspec( align( 16 ) ) float x[4];
		__declspec( align( 16 ) ) float coefficients[4][4];
		for ( int j = 0; j < 4; j++ )
		{
			short sample = pSrc[j];
			int zeroes = HELPER_LeadingZeroesCount( sample );
			int index = zeroes - 18;
			if ( index > 8 )
			{
				index = 8;
			}
			coefficients[0][j] = sToPowerOf4over3Coefficients[index][0];
			coefficients[1][j] = sToPowerOf4over3Coefficients[index][1];
			coefficients[2][j] = sToPowerOf4over3Coefficients[index][2];
			coefficients[3][j] = sToPowerOf4over3Coefficients[index][3];
			x[j] = sample;
		}
		__asm
		{
			movaps	xmm1, x
			movaps	xmm2, xmm1
			movaps	xmm3, xmm1
			mulps	xmm2, xmm1
			mov		esi, pSrc
			mulps	xmm1, coefficients[16]
			add		esi, 8
			mulps	xmm3, xmm2
			mov		pSrc, esi
			mulps	xmm2, coefficients[32]
			mulps	xmm3, coefficients[48]
			addps	xmm1, coefficients[0]
			mov		edi, pDst
			addps	xmm3, xmm2
			addps	xmm1, xmm3
			movaps	[edi], xmm1
		}
		pDst += 4;
	}
	for ( int k = 0; k < count; k++ )
	{
		int zeroes = HELPER_LeadingZeroesCount( *pSrc );
		int index = zeroes - 18;
		if ( index > 8 )
		{
			index = 8;
		}
		__declspec( align( 16 ) ) float terms[4];
		terms[1] = *pSrc;
		terms[2] = terms[1] * terms[1];
		terms[3] = terms[2] * terms[1];
		terms[0] = sToPowerOf4over3Coefficients[index][0];
		terms[1] *= sToPowerOf4over3Coefficients[index][1];
		terms[2] *= sToPowerOf4over3Coefficients[index][2];
		terms[3] *= sToPowerOf4over3Coefficients[index][3];
		*pDst = terms[0] + terms[1] + terms[2] + terms[3];
		pSrc++;
		pDst++;
	}
}

HELPER_CMpegLayer3Base::HELPER_CMpegLayer3Base()
{
	mpPrevBlockX4 = 0;
	for ( int i = 0; i < 9; i++ )
	{
		sToPowerOf4over3Coefficients[i] = HELPER_sToPowerOf4over3CoefficientsTablePC[i];
	}
}

HELPER_CMpegLayer3Base::~HELPER_CMpegLayer3Base()
{
	if ( mpPrevBlockX4 )
	{
		System::GetInstance()->Free( mpPrevBlockX4 );
	}
}

void HELPER_CMpegLayer3Base::Dequantize( unsigned int ch, unsigned int gr, float xr[] )
{
	HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
	HELPER_Layer3ScaleFactors *pScaleFactors = &mScaleFactors[ch];
	const HELPER_SBI *pSbi = &sfBandIndex[sfreq];
	int sfb;
	int i;
	if ( gi->windowSwitchingFlag && gi->blockType == 2 )
	{
		if ( gi->mixedBlockFlag )
		{
			if ( sfreq >= 3 )
			{
				sfb = 8;
			}
			else
			{
				sfb = 6;
			}
		}
		else
		{
			sfb = 0;
		}
	}
	else
	{
		sfb = 22;
	}
	for ( i = 0; i < sfb; i++ )
	{
		int start = pSbi->l[i];
		int width = pSbi->l[i + 1] - start;
		int scaleFac = pScaleFactors->longBlock[i];
		if ( gi->preFlag )
		{
			scaleFac += HELPER_pretab[i];
		}
		scaleFac <<= gi->scaleFacScale;
		float scale = spTwoToNegativeQuarterPower2[scaleFac * 2];
		if ( scale != 1.0f )
		{
			ScaleSamples( &xr[start], scale, width );
		}
	}
	if ( sfb == 22 )
	{
		sfb = 13;
	}
	else if ( sfb )
	{
		sfb = 3;
	}
	for ( i = sfb; i < 13; i++ )
	{
		int start = pSbi->s[i] * 3;
		int width = pSbi->s[i + 1] - pSbi->s[i];
		int scaleFac = pScaleFactors->shortBlock[0][i] << gi->scaleFacScale;
		scaleFac += gi->subBlockGain[0] * 4;
		float scale = spTwoToNegativeQuarterPower2[scaleFac * 2];
		if ( scale != 1.0f )
		{
			ScaleSamples( &xr[start], scale, width );
		}
		start += width;
		scaleFac = pScaleFactors->shortBlock[1][i] << gi->scaleFacScale;
		scaleFac += gi->subBlockGain[1] * 4;
		scale = spTwoToNegativeQuarterPower2[scaleFac * 2];
		if ( scale != 1.0f )
		{
			ScaleSamples( &xr[start], scale, width );
		}
		start += width;
		scaleFac = pScaleFactors->shortBlock[2][i] << gi->scaleFacScale;
		scaleFac += gi->subBlockGain[2] * 4;
		scale = spTwoToNegativeQuarterPower2[scaleFac * 2];
		if ( scale != 1.0f )
		{
			ScaleSamples( &xr[start], scale, width );
		}
	}
}

void HELPER_CMpegLayer3Base::i_stereo_k_values( unsigned int is_pos, unsigned int io_type, unsigned int i, float k[][576] )
{
	if ( is_pos == 0 )
	{
		k[0][i] = 1.0f;
		k[1][i] = 1.0f;
	}
	else if ( is_pos & 1 )
	{
		k[0][i] = HELPER_io[io_type][( is_pos + 1 ) >> 1];
		k[1][i] = 1.0f;
	}
	else
	{
		k[0][i] = 1.0f;
		k[1][i] = HELPER_io[io_type][is_pos >> 1];
	}
}

static void HELPER_MidSideStereo( float *pSamples )
{
	int samplesAligned = 0;
	unsigned int samplesAddress = ( unsigned int )pSamples;
	if ( !( samplesAddress & 0xf ) )
	{
		samplesAligned = 1;
	}
	if ( staticDetectCPU.hasSSE && samplesAligned )
	{
		float *p = pSamples;
		float *pEnd = pSamples + 576;
		float scale = 0.70710678f;
		__asm
		{
			mov		esi, p
			mov		edx, pEnd
			movss	xmm7, scale
			movlhps	xmm7, xmm7
			shufps	xmm7, xmm7, 8
		midSideLoop:
			pshufd	xmm0, [esi], 0xe4
			pshufd	xmm3, [esi + 16], 0xe4
			movaps	xmm1, xmm0
			movaps	xmm4, xmm3
			pshufd	xmm2, [esi + 2304], 0xe4
			pshufd	xmm5, [esi + 2320], 0xe4
			addps	xmm0, xmm2
			subps	xmm1, xmm2
			addps	xmm3, xmm5
			subps	xmm4, xmm5
			mulps	xmm0, xmm7
			mulps	xmm1, xmm7
			movaps	[esi], xmm0
			movaps	[esi + 2304], xmm1
			mulps	xmm3, xmm7
			mulps	xmm4, xmm7
			movaps	[esi + 16], xmm3
			movaps	[esi + 2320], xmm4
			add		esi, 32
			cmp		esi, edx
			jne		midSideLoop
		}
	}
	else
	{
		float *p = pSamples;
		float *pEnd = pSamples + 576;
		float l0;
		float r0;
		float l1;
		float r1;
		float l2;
		float r2;
		while ( p != pEnd )
		{
			l0 = p[0] + p[576];
			r0 = p[0] - p[576];
			l1 = p[1] + p[577];
			r1 = p[1] - p[577];
			l2 = p[2] + p[578];
			r2 = p[2] - p[578];
			l0 *= 0.70710678f;
			r0 *= 0.70710678f;
			l1 *= 0.70710678f;
			r1 *= 0.70710678f;
			l2 *= 0.70710678f;
			r2 *= 0.70710678f;
			p[0] = l0;
			p[576] = r0;
			p[1] = l1;
			p[577] = r1;
			p[2] = l2;
			p[578] = r2;
			p += 3;
		}
	}
}

void HELPER_CMpegLayer3Base::Stereo( int gr, float xr[][32][18] )
{
	bool i_stereo = mMode == 1 && ( mModeExt & 1 );
	bool ms_stereo = mMode == 1 && ( mModeExt & 2 );
	int sb;
	int ss;
	float l;
	float r;
	if ( i_stereo )
	{
		unsigned int is_pos[576];
		float is_ratios[576];
		float k[2][576];
		int sfb;
		int i;
		int lines;
		int base;
		int next;
		unsigned int io_type;
		HELPER_GranuleInfo *gi;
		HELPER_Layer3ScaleFactors *scalefac;
		scalefac = &mScaleFactors[1];
		gi = &mGranuleInfo[0][gr];
		io_type = gi->scaleFacCompress & 1;
		for ( i = 0; i < 576; i++ )
		{
			is_pos[i] = 7;
		}
		if ( gi->windowSwitchingFlag && gi->blockType == 2 )
		{
			if ( gi->mixedBlockFlag )
			{
				int max_sfb = 0;
				for ( unsigned int j = 0; j < 3; j++ )
				{
					int sfbcnt = 2;
					for ( sfb = 12; sfb >= 3; sfb-- )
					{
						i = sfBandIndex[sfreq].s[sfb];
						lines = sfBandIndex[sfreq].s[sfb + 1] - i;
						i = ( i << 2 ) - i + ( j + 1 ) * lines - 1;
						while ( lines > 0 )
						{
							float *xr1 = xr[1][0];
							if ( xr1[i] != 0.0f )
							{
								sfbcnt = sfb;
								sfb = -10;
								lines = -10;
							}
							lines--;
							i--;
						}
					}
					sfb = sfbcnt + 1;
					if ( sfb > max_sfb )
					{
						max_sfb = sfb;
					}
					while ( sfb < 12 )
					{
						base = sfBandIndex[sfreq].s[sfb];
						sb = sfBandIndex[sfreq].s[sfb + 1] - base;
						i = ( base << 2 ) - base + j * sb;
						for ( ; sb > 0; sb-- )
						{
							is_pos[i] = scalefac->shortBlock[j][sfb];
							if ( is_pos[i] != 7 )
							{
								if ( mLSF )
								{
									i_stereo_k_values( is_pos[i], io_type, i, k );
								}
								else
								{
									is_ratios[i] = HELPER_TAN12[is_pos[i]];
								}
							}
							i++;
						}
						sfb++;
					}
					sfb = sfBandIndex[sfreq].s[10];
					sb = sfBandIndex[sfreq].s[11] - sfb;
					sfb = ( sfb << 2 ) - sfb + j * sb;
					base = sfBandIndex[sfreq].s[11];
					sb = sfBandIndex[sfreq].s[12] - base;
					i = ( base << 2 ) - base + j * sb;
					for ( ; sb > 0; sb-- )
					{
						is_pos[i] = is_pos[sfb];
						if ( mLSF )
						{
							k[0][i] = k[0][sfb];
							k[1][i] = k[1][sfb];
						}
						else
						{
							is_ratios[i] = is_ratios[sfb];
						}
						i++;
					}
				}
				if ( max_sfb <= 3 )
				{
					i = 2;
					ss = 17;
					sb = -1;
					while ( i >= 0 )
					{
						if ( xr[1][i][ss] != 0.0f )
						{
							sb = ( i << 4 ) + ss + ( i << 1 );
							i = -1;
						}
						else
						{
							if ( --ss < 0 )
							{
								i--;
								ss = 17;
							}
						}
					}
					i = 0;
					while ( sfBandIndex[sfreq].l[i] <= sb )
					{
						i++;
					}
					sfb = i;
					i = sfBandIndex[sfreq].l[i];
					for ( ; sfb < 8; sfb++ )
					{
						sb = sfBandIndex[sfreq].l[sfb + 1] - sfBandIndex[sfreq].l[sfb];
						for ( ; sb > 0; sb-- )
						{
							is_pos[i] = scalefac->longBlock[sfb];
							if ( is_pos[i] != 7 )
							{
								if ( mLSF )
								{
									i_stereo_k_values( is_pos[i], io_type, i, k );
								}
								else
								{
									is_ratios[i] = HELPER_TAN12[is_pos[i]];
								}
							}
							i++;
						}
					}
				}
			}
			else
			{
				for ( unsigned int j = 0; j < 3; j++ )
				{
					int sfbcnt = -1;
					for ( sfb = 12; sfb >= 0; sfb-- )
					{
						base = sfBandIndex[sfreq].s[sfb];
						lines = sfBandIndex[sfreq].s[sfb + 1] - base;
						i = ( base << 2 ) - base + ( j + 1 ) * lines - 1;
						while ( lines > 0 )
						{
							float *xr1 = xr[1][0];
							if ( xr1[i] != 0.0f )
							{
								sfbcnt = sfb;
								sfb = -10;
								lines = -10;
							}
							lines--;
							i--;
						}
					}
					sfb = sfbcnt + 1;
					while ( sfb < 12 )
					{
						base = sfBandIndex[sfreq].s[sfb];
						sb = sfBandIndex[sfreq].s[sfb + 1] - base;
						i = ( base << 2 ) - base + j * sb;
						for ( ; sb > 0; sb-- )
						{
							is_pos[i] = scalefac->shortBlock[j][sfb];
							if ( is_pos[i] != 7 )
							{
								if ( mLSF )
								{
									i_stereo_k_values( is_pos[i], io_type, i, k );
								}
								else
								{
									is_ratios[i] = HELPER_TAN12[is_pos[i]];
								}
							}
							i++;
						}
						sfb++;
					}
					base = sfBandIndex[sfreq].s[10];
					next = sfBandIndex[sfreq].s[11];
					sb = next - base;
					sfb = ( base << 2 ) - base + j * sb;
					sb = sfBandIndex[sfreq].s[12] - next;
					i = ( next << 2 ) - next + j * sb;
					for ( ; sb > 0; sb-- )
					{
						is_pos[i] = is_pos[sfb];
						if ( mLSF )
						{
							k[0][i] = k[0][sfb];
							k[1][i] = k[1][sfb];
						}
						else
						{
							is_ratios[i] = is_ratios[sfb];
						}
						i++;
					}
				}
			}
		}
		else
		{
			i = 31;
			ss = 17;
			sb = 0;
			while ( i >= 0 )
			{
				if ( xr[1][i][ss] != 0.0f )
				{
					sb = ( i << 4 ) + ss + ( i << 1 );
					i = -1;
				}
				else
				{
					if ( --ss < 0 )
					{
						i--;
						ss = 17;
					}
				}
			}
			i = 0;
			while ( sfBandIndex[sfreq].l[i] <= sb )
			{
				i++;
			}
			sfb = i;
			i = sfBandIndex[sfreq].l[i];
			for ( ; sfb < 21; sfb++ )
			{
				sb = sfBandIndex[sfreq].l[sfb + 1] - sfBandIndex[sfreq].l[sfb];
				for ( ; sb > 0; sb-- )
				{
					is_pos[i] = scalefac->longBlock[sfb];
					if ( is_pos[i] != 7 )
					{
						if ( mLSF )
						{
							i_stereo_k_values( is_pos[i], io_type, i, k );
						}
						else
						{
							is_ratios[i] = HELPER_TAN12[is_pos[i]];
						}
					}
					i++;
				}
			}
			sfb = sfBandIndex[sfreq].l[20];
			for ( sb = 576 - sfBandIndex[sfreq].l[21]; sb > 0 && i < 576; sb-- )
			{
				is_pos[i] = is_pos[sfb];
				if ( mLSF )
				{
					k[0][i] = k[0][sfb];
					k[1][i] = k[1][sfb];
				}
				else
				{
					is_ratios[i] = is_ratios[sfb];
				}
				i++;
			}
		}
		i = 0;
		for ( sb = 0; sb < 32; sb++ )
		{
			for ( ss = 0; ss < 18; ss++ )
			{
				if ( is_pos[i] == 7 )
				{
					if ( ms_stereo )
					{
						l = ( xr[0][sb][ss] + xr[1][sb][ss] ) * 0.70710678f;
						r = ( xr[0][sb][ss] - xr[1][sb][ss] ) * 0.70710678f;
						xr[0][sb][ss] = l;
						xr[1][sb][ss] = r;
					}
				}
				else if ( mLSF )
				{
					l = xr[0][sb][ss] * k[0][i];
					r = xr[0][sb][ss] * k[1][i];
					xr[0][sb][ss] = l;
					xr[1][sb][ss] = r;
				}
				else
				{
					xr[1][sb][ss] = xr[0][sb][ss] / ( 1.0f + is_ratios[i] );
					xr[0][sb][ss] = xr[1][sb][ss] * is_ratios[i];
				}
				i++;
			}
		}
	}
	else if ( ms_stereo )
	{
		HELPER_MidSideStereo( xr[0][0] );
	}
}

static const unsigned char HELPER_reorderMap[6][10] =
{
	{ 6, 6, 8, 10, 14, 18, 26, 32, 42, 18 },
	{ 6, 8, 10, 12, 14, 18, 24, 32, 44, 12 },
	{ 6, 8, 10, 12, 14, 18, 24, 30, 40, 18 },
	{ 4, 6, 8, 10, 12, 14, 18, 22, 30, 56 },
	{ 4, 6, 6, 10, 12, 14, 16, 20, 26, 66 },
	{ 4, 6, 8, 12, 16, 20, 26, 34, 42, 12 }
};

void HELPER_CMpegLayer3Base::Reorder( unsigned int ch, unsigned int gr, float xr[], float ro[] )
{
	HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
	int sfb;
	int sfb_start;
	int sfb_start3;
	unsigned int sfb_lines;
	int k;
	unsigned int freq;
	int freq3;
	int src_line;
	int des_line;
	if ( gi->windowSwitchingFlag && gi->blockType == 2 )
	{
		if ( gi->mixedBlockFlag )
		{
			// no reordering for the two lowest subbands
			for ( k = 0; k < 36; k++ )
			{
				ro[k] = xr[k];
			}

			// reordering for the rest, switched short
			for ( sfb = 3, sfb_start = sfBandIndex[sfreq].s[3], sfb_lines = sfBandIndex[sfreq].s[4] - sfb_start;
				sfb < 13;
				sfb++, sfb_start = sfBandIndex[sfreq].s[sfb], sfb_lines = sfBandIndex[sfreq].s[sfb + 1] - sfb_start )
			{
				sfb_start3 = ( sfb_start << 2 ) - sfb_start;
				for ( freq = 0, freq3 = 0; freq < sfb_lines; freq++, freq3 += 3 )
				{
					src_line = sfb_start3 + freq;
					des_line = sfb_start3 + freq3;
					ro[des_line] = xr[src_line];
					src_line += sfb_lines;
					des_line++;
					ro[des_line] = xr[src_line];
					src_line += sfb_lines;
					des_line++;
					ro[des_line] = xr[src_line];
				}
			}
		}
		else
		{
			int i;
			const unsigned char *pMap = HELPER_reorderMap[sfreq];
			int mapIndex = 0;
			int src = 0;
			int dst = 0;

			// the first three bands are four lines wide at every rate
			for ( i = 0; i < 3; i++ )
			{
				float *pInput = &xr[src];
				float *pOutput = &ro[dst];
				pOutput[0] = pInput[0];
				pOutput[1] = pInput[4];
				pOutput[2] = pInput[8];
				pOutput[3] = pInput[1];
				pOutput[4] = pInput[5];
				pOutput[5] = pInput[9];
				pOutput[6] = pInput[2];
				pOutput[7] = pInput[6];
				pOutput[8] = pInput[10];
				pOutput[9] = pInput[3];
				pOutput[10] = pInput[7];
				pOutput[11] = pInput[11];
				src += 12;
				dst += 12;
			}

			for ( i = 0; i < 10; i++ )
			{
				int width = pMap[mapIndex];
				int width2 = width * 2;
				for ( int j = 0; j < width; j += 2 )
				{
					float *pInput = &xr[src];
					float *pOutput = &ro[dst];
					pOutput[0] = pInput[0];
					pOutput[1] = pInput[width];
					pOutput[2] = pInput[width2];
					pOutput[3] = pInput[1];
					pOutput[4] = pInput[width + 1];
					pOutput[5] = pInput[width2 + 1];
					src += 2;
					dst += 6;
				}
				src += width2;
				mapIndex++;
			}
		}
	}
}

void HELPER_CMpegLayer3Base::AntiAlias( unsigned int ch, unsigned int gr, float xr[] )
{
	HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
	if ( gi->windowSwitchingFlag && gi->blockType == 2 && !gi->mixedBlockFlag )
	{
		return;
	}

	float *pEnd = xr;
	if ( gi->windowSwitchingFlag && gi->mixedBlockFlag && gi->blockType == 2 )
	{
		pEnd += 18;
	}
	else
	{
		pEnd += 558;
	}

	for ( float *p = xr; p < pEnd; p += 18 )
	{
		float bu;
		bu = p[17];
		p[17] = p[17] * sAntiAliasCoefficients.cs[0] - p[18] * sAntiAliasCoefficients.ca[0];
		p[18] = p[18] * sAntiAliasCoefficients.cs[0] + bu * sAntiAliasCoefficients.ca[0];
		bu = p[16];
		p[16] = p[16] * sAntiAliasCoefficients.cs[1] - p[19] * sAntiAliasCoefficients.ca[1];
		p[19] = p[19] * sAntiAliasCoefficients.cs[1] + bu * sAntiAliasCoefficients.ca[1];
		bu = p[15];
		p[15] = p[15] * sAntiAliasCoefficients.cs[2] - p[20] * sAntiAliasCoefficients.ca[2];
		p[20] = p[20] * sAntiAliasCoefficients.cs[2] + bu * sAntiAliasCoefficients.ca[2];
		bu = p[14];
		p[14] = p[14] * sAntiAliasCoefficients.cs[3] - p[21] * sAntiAliasCoefficients.ca[3];
		p[21] = p[21] * sAntiAliasCoefficients.cs[3] + bu * sAntiAliasCoefficients.ca[3];
		bu = p[13];
		p[13] = p[13] * sAntiAliasCoefficients.cs[4] - p[22] * sAntiAliasCoefficients.ca[4];
		p[22] = p[22] * sAntiAliasCoefficients.cs[4] + bu * sAntiAliasCoefficients.ca[4];
		bu = p[12];
		p[12] = p[12] * sAntiAliasCoefficients.cs[5] - p[23] * sAntiAliasCoefficients.ca[5];
		p[23] = p[23] * sAntiAliasCoefficients.cs[5] + bu * sAntiAliasCoefficients.ca[5];
		bu = p[11];
		p[11] = p[11] * sAntiAliasCoefficients.cs[6] - p[24] * sAntiAliasCoefficients.ca[6];
		p[24] = p[24] * sAntiAliasCoefficients.cs[6] + bu * sAntiAliasCoefficients.ca[6];
		bu = p[10];
		p[10] = p[10] * sAntiAliasCoefficients.cs[7] - p[25] * sAntiAliasCoefficients.ca[7];
		p[25] = p[25] * sAntiAliasCoefficients.cs[7] + bu * sAntiAliasCoefficients.ca[7];
	}
}

void HELPER_ReorderForVectoring( float xr[], float out[][18][4] )
{
	float *pDst = ( float * )out;
	float *pSrc = xr;
	float *pEnd = pSrc + 18;
	for ( ; pSrc < pEnd; pSrc++ )
	{
		float temp0, temp1, temp2, temp3;

		temp0 = pSrc[0];
		temp1 = pSrc[18];
		temp2 = pSrc[36];
		temp3 = pSrc[54];
		pDst[0] = temp0;
		pDst[1] = temp1;
		pDst[2] = temp2;
		pDst[3] = temp3;

		temp0 = pSrc[72];
		temp1 = pSrc[90];
		temp2 = pSrc[108];
		temp3 = pSrc[126];
		pDst[72] = temp0;
		pDst[73] = temp1;
		pDst[74] = temp2;
		pDst[75] = temp3;

		temp0 = pSrc[144];
		temp1 = pSrc[162];
		temp2 = pSrc[180];
		temp3 = pSrc[198];
		pDst[144] = temp0;
		pDst[145] = temp1;
		pDst[146] = temp2;
		pDst[147] = temp3;

		temp0 = pSrc[216];
		temp1 = pSrc[234];
		temp2 = pSrc[252];
		temp3 = pSrc[270];
		pDst[216] = temp0;
		pDst[217] = temp1;
		pDst[218] = temp2;
		pDst[219] = temp3;

		temp0 = pSrc[288];
		temp1 = pSrc[306];
		temp2 = pSrc[324];
		temp3 = pSrc[342];
		pDst[288] = temp0;
		pDst[289] = temp1;
		pDst[290] = temp2;
		pDst[291] = temp3;

		temp0 = pSrc[360];
		temp1 = pSrc[378];
		temp2 = pSrc[396];
		temp3 = pSrc[414];
		pDst[360] = temp0;
		pDst[361] = temp1;
		pDst[362] = temp2;
		pDst[363] = temp3;

		temp0 = pSrc[432];
		temp1 = pSrc[450];
		temp2 = pSrc[468];
		temp3 = pSrc[486];
		pDst[432] = temp0;
		pDst[433] = temp1;
		pDst[434] = temp2;
		pDst[435] = temp3;

		temp0 = pSrc[504];
		temp1 = pSrc[522];
		temp2 = pSrc[540];
		temp3 = pSrc[558];
		pDst[504] = temp0;
		pDst[505] = temp1;
		pDst[506] = temp2;
		pDst[507] = temp3;

		pDst += 4;
	}
}

static void HELPER_Imdct12X1( float pInput[][4], float pOutput[][4] );
static void HELPER_Imdct12X4( float pInput[][4], float pOutput[][4] );
static void HELPER_Imdct36X1( float pInput[][4], float pOutput[][4], const float window[] );
static void HELPER_Imdct36X4( float pInput[][4], float pOutput[][4], const float window[] );
static void HELPER_OverlapAddX4( float xr[][4], float rawout[][4], float prev[][4] );

void HELPER_CMpegLayer3Base::Hybrid( int ch, int gr, float xr[][18][4] )
{
	if ( !mpPrevBlockX4 )
	{
		mpPrevBlockX4 = ( PrevBlockX4 * )System::GetInstance()->Alloc( mChannels * sizeof( PrevBlockX4 ), "MP3HybridHistory", 16 );
		if ( !mpPrevBlockX4 )
		{
			// SDK bug: sizeof( xr ) is the size of a pointer.
			MemSet( xr, 0, sizeof( xr ) );
			return;
		}
		else
		{
			MemSet( mpPrevBlockX4, 0, mChannels * sizeof( PrevBlockX4 ) );
		}
	}

	HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
	float ( *prev )[18][4] = mpPrevBlockX4[ch];
	__declspec( align( 16 ) ) float rawout[36][4];
	int start;
	int i;

	if ( gi->windowSwitchingFlag && gi->mixedBlockFlag )
	{
		HELPER_Imdct36X1( xr[0], rawout, HELPER_win[0] );
		HELPER_Imdct36X1( ( float ( * )[4] )&xr[0][0][1], ( float ( * )[4] )&rawout[0][1], HELPER_win[0] );
		HELPER_Imdct12X1( ( float ( * )[4] )&xr[0][0][2], ( float ( * )[4] )&rawout[0][2] );
		HELPER_Imdct12X1( ( float ( * )[4] )&xr[0][0][3], ( float ( * )[4] )&rawout[0][3] );
		HELPER_OverlapAddX4( xr[0], rawout, prev[0] );
		start = 1;
	}
	else
	{
		start = 0;
	}

	if ( gi->blockType == 2 )
	{
		for ( i = start; i < 8; ++i )
		{
			HELPER_Imdct12X4( xr[i], rawout );
			HELPER_OverlapAddX4( xr[i], rawout, prev[i] );
		}
	}
	else
	{
		for ( i = start; i < 8; ++i )
		{
			HELPER_Imdct36X4( xr[i], rawout, HELPER_win[gi->blockType] );
			HELPER_OverlapAddX4( xr[i], rawout, prev[i] );
		}
	}
}

static void HELPER_Imdct12X1( float pInput[][4], float pOutput[][4] )
{
	int windowOffset;
	int i;
	float tmp[18];
	float halfInput, sum, weighted, swap;

	for ( i = 0; i < 36; i += 4 )
	{
		pOutput[i + 3][0] = 0.0f;
		pOutput[i + 2][0] = 0.0f;
		pOutput[i + 1][0] = 0.0f;
		pOutput[i][0] = 0.0f;
	}

	windowOffset = 0;
	for ( i = 0; i < 3; ++i )
	{
		pInput[i + 15][0] += pInput[i + 12][0];
		pInput[i + 12][0] += pInput[i + 9][0];
		pInput[i + 9][0] += pInput[i + 6][0];
		pInput[i + 6][0] += pInput[i + 3][0];
		pInput[i + 3][0] += pInput[i][0];
		pInput[i + 15][0] += pInput[i + 9][0];
		pInput[i + 9][0] += pInput[i + 3][0];

		halfInput = pInput[i + 12][0] * 0.5f;
		weighted = pInput[i + 6][0] * 0.866025388f;
		sum = pInput[i][0] + halfInput;
		tmp[1] = pInput[i][0] - pInput[i + 12][0];
		tmp[0] = sum + weighted;
		tmp[2] = sum - weighted;

		halfInput = pInput[i + 15][0] * 0.5f;
		weighted = pInput[i + 9][0] * 0.866025388f;
		sum = pInput[i + 3][0] + halfInput;
		tmp[4] = pInput[i + 3][0] - pInput[i + 15][0];
		tmp[5] = sum + weighted;
		tmp[3] = sum - weighted;
		tmp[3] *= 1.93185163f;
		tmp[4] *= 0.707106769f;
		tmp[5] *= 0.517638087f;

		swap = tmp[0];
		tmp[0] += tmp[5];
		tmp[5] = swap - tmp[5];

		swap = tmp[1];
		tmp[1] += tmp[4];
		tmp[4] = swap - tmp[4];

		swap = tmp[2];
		tmp[2] += tmp[3];
		tmp[3] = swap - tmp[3];

		tmp[0] *= 0.504314482f;
		tmp[1] *= 0.541196108f;
		tmp[2] *= 0.630236208f;
		tmp[3] *= 0.821339786f;
		tmp[4] *= 1.30656302f;
		tmp[5] *= 3.8306489f;

		tmp[8] = tmp[0] * -0.793353319f;
		tmp[9] = tmp[0] * -0.60876143f;
		tmp[7] = tmp[1] * -0.923879504f;
		tmp[10] = tmp[1] * -0.382683426f;
		tmp[6] = tmp[2] * -0.991444886f;
		tmp[11] = tmp[2] * -0.130526185f;
		tmp[0] = tmp[3];
		tmp[1] = tmp[4] * 0.382683426f;
		tmp[2] = tmp[5] * 0.60876143f;
		tmp[3] = tmp[5] * -0.793353319f;
		tmp[4] = tmp[4] * -0.923879504f;
		tmp[5] = tmp[0] * -0.991444886f;
		tmp[0] = tmp[0] * 0.130526185f;

		if ( windowOffset == 0 )
		{
			pOutput[6][0] += tmp[0];
			pOutput[7][0] += tmp[1];
			pOutput[8][0] += tmp[2];
			pOutput[9][0] += tmp[3];
			pOutput[10][0] += tmp[4];
			pOutput[11][0] += tmp[5];
			pOutput[12][0] += tmp[6];
			pOutput[13][0] += tmp[7];
			pOutput[14][0] += tmp[8];
			pOutput[15][0] += tmp[9];
			pOutput[16][0] += tmp[10];
			pOutput[17][0] += tmp[11];
		}
		else if ( windowOffset == 6 )
		{
			pOutput[12][0] += tmp[0];
			pOutput[13][0] += tmp[1];
			pOutput[14][0] += tmp[2];
			pOutput[15][0] += tmp[3];
			pOutput[16][0] += tmp[4];
			pOutput[17][0] += tmp[5];
			pOutput[18][0] += tmp[6];
			pOutput[19][0] += tmp[7];
			pOutput[20][0] += tmp[8];
			pOutput[21][0] += tmp[9];
			pOutput[22][0] += tmp[10];
			pOutput[23][0] += tmp[11];
		}
		else
		{
			pOutput[18][0] += tmp[0];
			pOutput[19][0] += tmp[1];
			pOutput[20][0] += tmp[2];
			pOutput[21][0] += tmp[3];
			pOutput[22][0] += tmp[4];
			pOutput[23][0] += tmp[5];
			pOutput[24][0] += tmp[6];
			pOutput[25][0] += tmp[7];
			pOutput[26][0] += tmp[8];
			pOutput[27][0] += tmp[9];
			pOutput[28][0] += tmp[10];
			pOutput[29][0] += tmp[11];
		}
		windowOffset += 6;
	}
}

static __forceinline void HELPER_Imdct12X4SseImplementation( float pInput[][4], float pOutput[][4] )
{
	__declspec( align( 16 ) ) static const float imdct12X1Coefficients[80] =
	{
		0.5f, 0.5f, 0.5f, 0.5f,
		0.866025388f, 0.866025388f, 0.866025388f, 0.866025388f,
		1.93185163f, 1.93185163f, 1.93185163f, 1.93185163f,
		0.707106769f, 0.707106769f, 0.707106769f, 0.707106769f,
		0.517638087f, 0.517638087f, 0.517638087f, 0.517638087f,
		0.504314482f, 0.504314482f, 0.504314482f, 0.504314482f,
		0.541196108f, 0.541196108f, 0.541196108f, 0.541196108f,
		0.630236208f, 0.630236208f, 0.630236208f, 0.630236208f,
		0.821339786f, 0.821339786f, 0.821339786f, 0.821339786f,
		1.30656302f, 1.30656302f, 1.30656302f, 1.30656302f,
		3.8306489f, 3.8306489f, 3.8306489f, 3.8306489f,
		-0.793353319f, -0.793353319f, -0.793353319f, -0.793353319f,
		-0.60876143f, -0.60876143f, -0.60876143f, -0.60876143f,
		-0.923879504f, -0.923879504f, -0.923879504f, -0.923879504f,
		-0.382683426f, -0.382683426f, -0.382683426f, -0.382683426f,
		-0.991444886f, -0.991444886f, -0.991444886f, -0.991444886f,
		-0.130526185f, -0.130526185f, -0.130526185f, -0.130526185f,
		0.382683426f, 0.382683426f, 0.382683426f, 0.382683426f,
		0.60876143f, 0.60876143f, 0.60876143f, 0.60876143f,
		0.130526185f, 0.130526185f, 0.130526185f, 0.130526185f
	};

	int stride = 6 * 4 * sizeof( float );
	__declspec( align( 16 ) ) float tmp[12][4];
	MemSet( pOutput, 0, 36 * 4 * sizeof( float ) );

	__asm
	{
		mov		esi, pInput
		mov		edi, offset imdct12X1Coefficients
		mov		edx, pOutput
		mov		eax, esi
		add		eax, 48
		xor		ecx, ecx

	shortWindow:
		movaps	xmm0, [esi + 240]
		movaps	xmm1, [esi + 192]
		movaps	xmm2, [esi + 144]
		addps	xmm0, xmm1
		movaps	xmm3, [esi + 96]
		addps	xmm1, xmm2
		movaps	xmm4, [esi + 48]
		addps	xmm2, xmm3
		movaps	xmm5, [esi]
		addps	xmm3, xmm4
		movaps	[esi + 192], xmm1
		addps	xmm4, xmm5
		movaps	[esi + 96], xmm3
		addps	xmm0, xmm2
		movaps	[esi + 48], xmm4
		addps	xmm2, xmm4
		movaps	[esi + 240], xmm0
		movaps	[esi + 144], xmm2
		mulps	xmm1, [edi]
		mulps	xmm3, [edi + 16]
		addps	xmm5, xmm1
		movaps	xmm1, xmm5
		subps	xmm5, xmm3
		addps	xmm1, xmm3
		mulps	xmm0, [edi]
		movaps	tmp[32], xmm5
		movaps	tmp[0], xmm1
		movaps	xmm5, [esi]
		addps	xmm4, xmm0
		subps	xmm5, [esi + 192]
		mulps	xmm2, [edi + 16]
		movaps	tmp[16], xmm5
		movaps	xmm0, xmm4
		subps	xmm4, xmm2
		addps	xmm0, xmm2
		movaps	xmm5, [esi + 48]
		mulps	xmm4, [edi + 32]
		subps	xmm5, [esi + 240]
		mulps	xmm0, [edi + 64]
		movaps	tmp[48], xmm4
		mulps	xmm5, [edi + 48]
		movaps	tmp[80], xmm0
		movaps	tmp[64], xmm5

		movaps	xmm0, tmp[0]
		movaps	xmm5, tmp[80]
		movaps	xmm6, xmm0
		addps	xmm0, xmm5
		subps	xmm6, xmm5
		movaps	xmm1, tmp[16]
		movaps	xmm4, tmp[64]
		movaps	xmm7, xmm1
		addps	xmm1, xmm4
		movaps	xmm5, xmm6
		subps	xmm7, xmm4
		movaps	xmm2, tmp[32]
		movaps	xmm3, tmp[48]
		movaps	xmm6, xmm2
		addps	xmm2, xmm3
		movaps	xmm4, xmm7
		subps	xmm6, xmm3
		mulps	xmm0, [edi + 80]
		mulps	xmm1, [edi + 96]
		mulps	xmm2, [edi + 112]
		mulps	xmm6, [edi + 128]
		mulps	xmm4, [edi + 144]
		mulps	xmm5, [edi + 160]
		movaps	xmm3, xmm6
		movaps	xmm6, xmm0
		mulps	xmm0, [edi + 176]
		mulps	xmm6, [edi + 192]
		movaps	tmp[128], xmm0
		movaps	tmp[144], xmm6
		movaps	xmm7, xmm1
		mulps	xmm1, [edi + 208]
		mulps	xmm7, [edi + 224]
		movaps	tmp[112], xmm1
		movaps	tmp[160], xmm7
		movaps	xmm6, xmm2
		mulps	xmm2, [edi + 240]
		mulps	xmm6, [edi + 256]
		movaps	tmp[96], xmm2
		movaps	tmp[176], xmm6
		movaps	xmm0, xmm3
		movaps	xmm7, xmm4
		mulps	xmm4, [edi + 272]
		mulps	xmm7, [edi + 208]
		movaps	tmp[16], xmm4
		movaps	tmp[64], xmm7
		movaps	xmm6, xmm5
		mulps	xmm5, [edi + 288]
		mulps	xmm6, [edi + 176]
		movaps	tmp[32], xmm5
		movaps	tmp[48], xmm6
		movaps	xmm7, xmm0
		mulps	xmm0, [edi + 304]
		mulps	xmm7, [edi + 240]
		movaps	tmp[0], xmm0
		movaps	tmp[80], xmm7
		movaps	xmm0, [edx + 96]
		movaps	xmm1, [edx + 112]
		addps	xmm0, tmp[0]
		movaps	xmm2, [edx + 128]
		addps	xmm1, tmp[16]
		movaps	xmm3, [edx + 144]
		addps	xmm2, tmp[32]
		movaps	xmm4, [edx + 160]
		addps	xmm3, tmp[48]
		movaps	xmm5, [edx + 176]
		addps	xmm4, tmp[64]
		movaps	xmm6, [edx + 192]
		addps	xmm5, tmp[80]
		movaps	xmm7, [edx + 208]
		addps	xmm6, tmp[96]
		movaps	[edx + 96], xmm0
		addps	xmm7, tmp[112]
		movaps	[edx + 112], xmm1
		movaps	xmm0, [edx + 224]
		movaps	[edx + 128], xmm2
		movaps	xmm1, [edx + 240]
		movaps	[edx + 144], xmm3
		movaps	xmm2, [edx + 256]
		movaps	[edx + 160], xmm4
		movaps	xmm3, [edx + 272]
		movaps	[edx + 176], xmm5
		addps	xmm0, tmp[128]
		movaps	[edx + 192], xmm6
		addps	xmm1, tmp[144]
		movaps	[edx + 208], xmm7
		addps	xmm2, tmp[160]
		movaps	[edx + 224], xmm0
		addps	xmm3, tmp[176]
		movaps	[edx + 240], xmm1
		add		ecx, stride
		movaps	[edx + 256], xmm2
		add		esi, 16
		movaps	[edx + 272], xmm3
		add		edx, stride
		cmp		eax, esi
		jne		shortWindow
	}
}

static __forceinline void HELPER_Imdct12X4Implementation( float pInput[][4], float pOutput[][4] )
{
	for ( int i = 0; i < 4; ++i )
	{
		HELPER_Imdct12X1( ( float ( * )[4] )&pInput[0][i], ( float ( * )[4] )&pOutput[0][i] );
	}
}

static void HELPER_Imdct12X4( float pInput[][4], float pOutput[][4] )
{
	int samplesAligned = 0;
	if ( !( ( ( unsigned int )pInput | ( unsigned int )pOutput ) & 0xf ) )
	{
		samplesAligned = 1;
	}

	if ( staticDetectCPU.hasSSE && samplesAligned )
	{
		HELPER_Imdct12X4SseImplementation( pInput, pOutput );
	}
	else
	{
		HELPER_Imdct12X4Implementation( pInput, pOutput );
	}
}

static void HELPER_Imdct36X1( float pInput[][4], float pOutput[][4], const float window[] )
{
	float oddCommon, oddTwice, oddSqrt3, evenBase;
	float evenTwice, evenTimesRoot3, even0, evenCoeff4;
	float evenPart5, oddResult, odd6, outputEven;
	float evenTerm6, tempOdd1, dctOdd3, even1;
	float oddPart0, oddPart4, oddTemp7, oddTerm2;
	float evenTerm7, evenDct2, evenCoeff8, oddPart5;
	float oddTemp8, even3;
	float dctOut[18];

	pInput[17][0] += pInput[16][0];
	pInput[16][0] += pInput[15][0];
	pInput[15][0] += pInput[14][0];
	pInput[14][0] += pInput[13][0];
	pInput[13][0] += pInput[12][0];
	pInput[12][0] += pInput[11][0];
	pInput[11][0] += pInput[10][0];
	pInput[10][0] += pInput[9][0];
	pInput[9][0] += pInput[8][0];
	pInput[8][0] += pInput[7][0];
	pInput[7][0] += pInput[6][0];
	pInput[6][0] += pInput[5][0];
	pInput[5][0] += pInput[4][0];
	pInput[4][0] += pInput[3][0];
	pInput[3][0] += pInput[2][0];
	pInput[2][0] += pInput[1][0];
	pInput[1][0] += pInput[0][0];

	pInput[17][0] += pInput[15][0];
	pInput[15][0] += pInput[13][0];
	pInput[13][0] += pInput[11][0];
	pInput[11][0] += pInput[9][0];
	pInput[9][0] += pInput[7][0];
	pInput[7][0] += pInput[5][0];
	pInput[5][0] += pInput[3][0];
	pInput[3][0] += pInput[1][0];

	evenTwice = pInput[0][0] + pInput[0][0];
	evenBase = evenTwice + pInput[12][0];
	even0 = pInput[4][0] * 1.87938523f;
	even0 = pInput[8][0] * 1.53208888f + even0;
	even0 = pInput[16][0] * 0.347296357f + even0;
	even0 += evenBase;
	even1 = evenTwice + pInput[4][0];
	even1 -= pInput[8][0];
	even1 -= pInput[12][0];
	even1 -= pInput[12][0];
	even1 -= pInput[16][0];
	evenDct2 = evenBase;
	evenDct2 -= pInput[4][0] * 0.347296357f;
	evenDct2 -= pInput[8][0] * 1.87938523f;
	evenDct2 = pInput[16][0] * 1.53208888f + evenDct2;
	even3 = evenBase;
	even3 -= pInput[4][0] * 1.53208888f;
	even3 = pInput[8][0] * 0.347296357f + even3;
	even3 -= pInput[16][0] * 1.87938523f;

	evenCoeff4 = pInput[0][0] - pInput[4][0];
	evenCoeff4 += pInput[8][0];
	evenCoeff4 -= pInput[12][0];
	evenCoeff4 += pInput[16][0];
	evenTimesRoot3 = pInput[6][0] * 1.73205078f;
	evenPart5 = pInput[2][0] * 1.96961546f;
	evenPart5 += evenTimesRoot3;
	evenPart5 = pInput[10][0] * 1.28557527f + evenPart5;
	evenPart5 = pInput[14][0] * 0.684040308f + evenPart5;
	evenTerm6 = pInput[2][0] - pInput[10][0];
	evenTerm6 -= pInput[14][0];
	evenTerm6 *= 1.73205078f;
	evenTerm7 = pInput[2][0] * 1.28557527f;
	evenTerm7 -= evenTimesRoot3;
	evenTerm7 -= pInput[10][0] * 0.684040308f;
	evenTerm7 = pInput[14][0] * 1.96961546f + evenTerm7;
	evenCoeff8 = pInput[2][0] * 0.684040308f;
	evenCoeff8 -= evenTimesRoot3;
	evenCoeff8 = pInput[10][0] * 1.96961546f + evenCoeff8;
	evenCoeff8 -= pInput[14][0] * 1.28557527f;

	oddTwice = pInput[1][0] + pInput[1][0];
	oddCommon = oddTwice + pInput[13][0];
	oddPart0 = pInput[5][0] * 1.87938523f;
	oddPart0 = pInput[9][0] * 1.53208888f + oddPart0;
	oddPart0 = pInput[17][0] * 0.347296357f + oddPart0;
	oddPart0 += oddCommon;
	tempOdd1 = oddTwice + pInput[5][0];
	tempOdd1 -= pInput[9][0];
	tempOdd1 -= pInput[13][0];
	tempOdd1 -= pInput[13][0];
	tempOdd1 -= pInput[17][0];
	oddTerm2 = oddCommon;
	oddTerm2 -= pInput[5][0] * 0.347296357f;
	oddTerm2 -= pInput[9][0] * 1.87938523f;
	oddTerm2 = pInput[17][0] * 1.53208888f + oddTerm2;
	dctOdd3 = oddCommon;
	dctOdd3 -= pInput[5][0] * 1.53208888f;
	dctOdd3 = pInput[9][0] * 0.347296357f + dctOdd3;
	dctOdd3 -= pInput[17][0] * 1.87938523f;
	oddPart4 = pInput[1][0] - pInput[5][0];

	oddPart4 += pInput[9][0];
	oddPart4 -= pInput[13][0];
	oddPart4 += pInput[17][0];
	oddPart4 *= 0.707106769f;
	oddSqrt3 = pInput[7][0] * 1.73205078f;
	oddPart5 = pInput[3][0] * 1.96961546f;
	oddPart5 += oddSqrt3;
	oddPart5 = pInput[11][0] * 1.28557527f + oddPart5;
	oddPart5 = pInput[15][0] * 0.684040308f + oddPart5;
	odd6 = pInput[3][0] - pInput[11][0];
	odd6 -= pInput[15][0];
	odd6 *= 1.73205078f;
	oddTemp7 = pInput[3][0] * 1.28557527f;
	oddTemp7 -= oddSqrt3;
	oddTemp7 -= pInput[11][0] * 0.684040308f;
	oddTemp7 = pInput[15][0] * 1.96961546f + oddTemp7;
	oddTemp8 = pInput[3][0] * 0.684040308f;
	oddTemp8 -= oddSqrt3;
	oddTemp8 = pInput[11][0] * 1.96961546f + oddTemp8;
	oddTemp8 -= pInput[15][0] * 1.28557527f;

	outputEven = even0 + evenPart5;
	oddResult = oddPart0 + oddPart5;
	oddResult *= 0.501909912f;
	dctOut[0] = outputEven + oddResult;
	dctOut[17] = outputEven - oddResult;

	outputEven = even1 + evenTerm6;
	oddResult = tempOdd1 + odd6;
	oddResult *= 0.517638087f;
	dctOut[1] = outputEven + oddResult;
	dctOut[16] = outputEven - oddResult;

	outputEven = evenDct2 + evenTerm7;
	oddResult = oddTerm2 + oddTemp7;
	oddResult *= 0.551688969f;
	dctOut[2] = outputEven + oddResult;
	dctOut[15] = outputEven - oddResult;

	outputEven = even3 + evenCoeff8;
	oddResult = dctOdd3 + oddTemp8;
	oddResult *= 0.610387266f;
	dctOut[3] = outputEven + oddResult;
	dctOut[14] = outputEven - oddResult;

	dctOut[4] = evenCoeff4 + oddPart4;
	dctOut[13] = evenCoeff4 - oddPart4;

	outputEven = even3 - evenCoeff8;
	oddResult = dctOdd3 - oddTemp8;
	oddResult *= 0.871723413f;
	dctOut[5] = outputEven + oddResult;
	dctOut[12] = outputEven - oddResult;

	outputEven = evenDct2 - evenTerm7;
	oddResult = oddTerm2 - oddTemp7;
	oddResult *= 1.18310082f;
	dctOut[6] = outputEven + oddResult;
	dctOut[11] = outputEven - oddResult;

	outputEven = even1 - evenTerm6;
	oddResult = tempOdd1 - odd6;
	oddResult *= 1.93185163f;
	dctOut[7] = outputEven + oddResult;
	dctOut[10] = outputEven - oddResult;

	outputEven = even0 - evenPart5;
	oddResult = oddPart0 - oddPart5;
	oddResult *= 5.73685646f;
	dctOut[8] = outputEven + oddResult;
	dctOut[9] = outputEven - oddResult;

	pOutput[0][0] = dctOut[9] * window[0];
	pOutput[1][0] = dctOut[10] * window[1];
	pOutput[2][0] = dctOut[11] * window[2];
	pOutput[3][0] = dctOut[12] * window[3];
	pOutput[4][0] = dctOut[13] * window[4];
	pOutput[5][0] = dctOut[14] * window[5];
	pOutput[6][0] = dctOut[15] * window[6];
	pOutput[7][0] = dctOut[16] * window[7];
	pOutput[8][0] = dctOut[17] * window[8];
	pOutput[9][0] = dctOut[17] * window[9];
	pOutput[10][0] = dctOut[16] * window[10];
	pOutput[11][0] = dctOut[15] * window[11];
	pOutput[12][0] = dctOut[14] * window[12];
	pOutput[13][0] = dctOut[13] * window[13];
	pOutput[14][0] = dctOut[12] * window[14];
	pOutput[15][0] = dctOut[11] * window[15];
	pOutput[16][0] = dctOut[10] * window[16];
	pOutput[17][0] = dctOut[9] * window[17];

	pOutput[18][0] = dctOut[8] * window[18];
	pOutput[19][0] = dctOut[7] * window[19];
	pOutput[20][0] = dctOut[6] * window[20];
	pOutput[21][0] = dctOut[5] * window[21];
	pOutput[22][0] = dctOut[4] * window[22];
	pOutput[23][0] = dctOut[3] * window[23];
	pOutput[24][0] = dctOut[2] * window[24];
	pOutput[25][0] = dctOut[1] * window[25];
	pOutput[26][0] = dctOut[0] * window[26];
	pOutput[27][0] = dctOut[0] * window[27];
	pOutput[28][0] = dctOut[1] * window[28];
	pOutput[29][0] = dctOut[2] * window[29];
	pOutput[30][0] = dctOut[3] * window[30];
	pOutput[31][0] = dctOut[4] * window[31];
	pOutput[32][0] = dctOut[5] * window[32];
	pOutput[33][0] = dctOut[6] * window[33];
	pOutput[34][0] = dctOut[7] * window[34];
	pOutput[35][0] = dctOut[8] * window[35];
}

static __forceinline void HELPER_Imdct36X4SseImplementation( float pInput[][4], float pOutput[][4], const float window[] )
{
	__declspec( align( 16 ) ) static const float imdct36Coefficients[16] =
	{
		0.347296357f, 1.53208888f, 1.87938523f, 0.707106769f,
		1.73205078f, 0.684040308f, 1.28557527f, 1.96961546f,
		0.501909912f, 0.517638087f, 0.551688969f, 0.610387266f,
		0.871723413f, 1.18310082f, 1.93185163f, 5.73685646f
	};

	int stride = 4 * sizeof( float );
	__declspec( align( 16 ) ) float part0[2][4];
	__declspec( align( 16 ) ) float part1[2][4];
	__declspec( align( 16 ) ) float part2[2][4];
	__declspec( align( 16 ) ) float part3[2][4];
	__declspec( align( 16 ) ) float part4[2][4];
	__declspec( align( 16 ) ) float part5[2][4];
	__declspec( align( 16 ) ) float part6[2][4];
	__declspec( align( 16 ) ) float part7[2][4];
	__declspec( align( 16 ) ) float part8[2][4];
	__declspec( align( 16 ) ) float tmp[18][4];

	__asm
	{
		mov		esi, pInput
		movaps	xmm0, [esi + 272]
		movaps	xmm1, [esi + 256]
		movaps	xmm2, [esi + 240]
		movaps	xmm3, [esi + 224]
		movaps	xmm4, [esi + 208]
		movaps	xmm5, [esi + 192]
		movaps	xmm6, [esi + 176]
		movaps	xmm7, [esi + 160]
		addps	xmm0, xmm1
		addps	xmm1, xmm2
		addps	xmm2, xmm3
		addps	xmm3, xmm4
		addps	xmm4, xmm5
		addps	xmm5, xmm6
		addps	xmm6, xmm7
		addps	xmm7, [esi + 144]
		addps	xmm0, xmm2
		addps	xmm2, xmm4
		addps	xmm4, xmm6
		movaps	[esi + 272], xmm0
		movaps	[esi + 256], xmm1
		movaps	[esi + 240], xmm2
		movaps	[esi + 224], xmm3
		movaps	[esi + 208], xmm4
		movaps	[esi + 192], xmm5
		movaps	xmm0, [esi + 144]
		movaps	xmm1, [esi + 128]
		movaps	xmm2, [esi + 112]
		movaps	xmm3, [esi + 96]
		movaps	xmm4, [esi + 80]
		movaps	xmm5, [esi + 64]
		addps	xmm0, xmm1
		addps	xmm1, xmm2
		addps	xmm2, xmm3
		addps	xmm3, xmm4
		addps	xmm4, xmm5
		addps	xmm6, xmm0
		addps	xmm0, xmm2
		addps	xmm2, xmm4
		movaps	[esi + 176], xmm6
		movaps	[esi + 160], xmm7
		movaps	[esi + 144], xmm0
		movaps	[esi + 128], xmm1
		movaps	[esi + 112], xmm2
		movaps	[esi + 96], xmm3
		movaps	xmm6, [esi + 48]
		movaps	xmm7, [esi + 32]
		movaps	xmm0, [esi + 16]
		addps	xmm5, xmm6
		addps	xmm6, xmm7
		addps	xmm7, xmm0
		addps	xmm0, [esi]
		addps	xmm4, xmm6
		addps	xmm6, xmm0
		movaps	[esi + 80], xmm4
		movaps	[esi + 64], xmm5
		movaps	[esi + 48], xmm6
		movaps	[esi + 32], xmm7
		movaps	[esi + 16], xmm0

		mov		edi, offset imdct36Coefficients
		xor		ecx, ecx
		xor		edx, edx

	transform:
		mov		eax, ecx
		mul		stride
		add		esi, eax
		movss	xmm5, [edi]
		movss	xmm6, [edi + 4]
		movlhps	xmm5, xmm5
		movlhps	xmm6, xmm6
		shufps	xmm5, xmm5, 8
		shufps	xmm6, xmm6, 8
		movss	xmm7, [edi + 8]
		movlhps	xmm7, xmm7
		shufps	xmm7, xmm7, 8
		movaps	xmm3, [esi]
		movaps	xmm4, [esi + 192]
		addps	xmm3, xmm3
		addps	xmm4, xmm3
		movaps	xmm0, [esi + 64]
		movaps	xmm1, [esi + 128]
		mulps	xmm0, xmm7
		movaps	xmm2, [esi + 256]
		mulps	xmm1, xmm6
		addps	xmm0, xmm4
		mulps	xmm2, xmm5
		addps	xmm0, xmm1
		addps	xmm0, xmm2
		movaps	part3[eax + 0], xmm0
		movaps	xmm1, [esi + 64]
		movaps	xmm2, [esi + 192]
		addps	xmm1, xmm3
		addps	xmm2, xmm2
		subps	xmm1, [esi + 128]
		subps	xmm1, xmm2
		subps	xmm1, [esi + 256]
		movaps	part8[eax + 0], xmm1
		movaps	xmm0, [esi + 256]
		movaps	xmm1, [esi + 64]
		mulps	xmm0, xmm6
		movaps	xmm2, [esi + 128]
		addps	xmm0, xmm4
		mulps	xmm1, xmm5
		mulps	xmm2, xmm7
		subps	xmm0, xmm1
		subps	xmm0, xmm2
		movaps	part4[eax + 0], xmm0
		movaps	xmm1, [esi + 128]
		movaps	xmm2, [esi + 64]
		mulps	xmm1, xmm5
		movaps	xmm0, [esi + 256]
		addps	xmm1, xmm4
		mulps	xmm2, xmm6
		mulps	xmm0, xmm7
		subps	xmm1, xmm2
		subps	xmm1, xmm0
		movaps	part1[eax + 0], xmm1
		movaps	xmm0, [esi]
		movaps	xmm1, [esi + 128]
		subps	xmm0, [esi + 64]
		addps	xmm1, [esi + 256]
		subps	xmm0, [esi + 192]
		addps	xmm0, xmm1
		jcxz	storeMiddle
		movss	xmm2, [edi + 12]
		movlhps	xmm2, xmm2
		shufps	xmm2, xmm2, 8
		mulps	xmm0, xmm2

	storeMiddle:
		movaps	part0[eax + 0], xmm0
		movss	xmm4, [edi + 16]
		movss	xmm5, [edi + 20]
		movlhps	xmm4, xmm4
		movlhps	xmm5, xmm5
		shufps	xmm4, xmm4, 8
		shufps	xmm5, xmm5, 8
		movss	xmm6, [edi + 24]
		movss	xmm7, [edi + 28]
		movaps	xmm3, [esi + 96]
		movlhps	xmm6, xmm6
		movlhps	xmm7, xmm7
		shufps	xmm6, xmm6, 8
		shufps	xmm7, xmm7, 8
		mulps	xmm3, xmm4
		movaps	xmm0, [esi + 32]
		movaps	xmm1, [esi + 160]
		movaps	xmm2, [esi + 224]
		mulps	xmm0, xmm7
		mulps	xmm1, xmm6
		mulps	xmm2, xmm5
		addps	xmm0, xmm3
		addps	xmm1, xmm2
		addps	xmm0, xmm1
		movaps	part7[eax + 0], xmm0
		movaps	xmm1, [esi + 32]
		subps	xmm1, [esi + 160]
		subps	xmm1, [esi + 224]
		mulps	xmm1, xmm4
		movaps	part2[eax + 0], xmm1
		movaps	xmm0, [esi + 32]
		movaps	xmm1, [esi + 160]
		movaps	xmm2, [esi + 224]
		mulps	xmm0, xmm6
		mulps	xmm1, xmm5
		mulps	xmm2, xmm7
		addps	xmm1, xmm3
		addps	xmm0, xmm2
		subps	xmm0, xmm1
		movaps	part5[eax + 0], xmm0
		movaps	xmm2, [esi + 224]
		movaps	xmm0, [esi + 32]
		movaps	xmm1, [esi + 160]
		mulps	xmm2, xmm6
		mulps	xmm0, xmm5
		mulps	xmm1, xmm7
		addps	xmm2, xmm3
		addps	xmm0, xmm1
		subps	xmm0, xmm2
		movaps	part6[eax + 0], xmm0
		add		ecx, 1
		cmp		ecx, 2
		jne		transform

		movss	xmm4, [edi + 32]
		movss	xmm5, [edi + 36]
		movlhps	xmm4, xmm4
		movlhps	xmm5, xmm5
		shufps	xmm4, xmm4, 8
		shufps	xmm5, xmm5, 8
		movss	xmm6, [edi + 40]
		movss	xmm7, [edi + 44]
		movlhps	xmm6, xmm6
		movlhps	xmm7, xmm7
		shufps	xmm6, xmm6, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm1, part3[16]
		movaps	xmm0, part3[0]
		addps	xmm1, part7[16]
		addps	xmm0, part7[0]
		mulps	xmm1, xmm4
		movaps	xmm2, xmm0
		addps	xmm0, xmm1
		subps	xmm2, xmm1
		movaps	tmp[0], xmm0
		movaps	tmp[272], xmm2
		movaps	xmm1, part8[16]
		movaps	xmm0, part8[0]
		addps	xmm1, part2[16]
		addps	xmm0, part2[0]
		mulps	xmm1, xmm5
		movaps	xmm2, xmm0
		addps	xmm0, xmm1
		subps	xmm2, xmm1
		movaps	tmp[16], xmm0
		movaps	tmp[256], xmm2
		movaps	xmm1, part4[16]
		movaps	xmm0, part4[0]
		addps	xmm1, part5[16]
		addps	xmm0, part5[0]
		mulps	xmm1, xmm6
		movaps	xmm2, xmm0
		addps	xmm0, xmm1
		subps	xmm2, xmm1
		movaps	tmp[32], xmm0
		movaps	tmp[240], xmm2
		movaps	xmm1, part1[16]
		movaps	xmm0, part1[0]
		addps	xmm1, part6[16]
		addps	xmm0, part6[0]
		mulps	xmm1, xmm7
		movaps	xmm2, xmm0
		addps	xmm0, xmm1
		subps	xmm2, xmm1
		movaps	tmp[48], xmm0
		movaps	tmp[224], xmm2
		movaps	xmm1, part0[0]
		movaps	xmm0, xmm1
		addps	xmm1, part0[16]
		subps	xmm0, part0[16]
		movaps	tmp[64], xmm1
		movaps	tmp[208], xmm0
		movss	xmm4, [edi + 48]
		movss	xmm5, [edi + 52]
		movlhps	xmm4, xmm4
		movlhps	xmm5, xmm5
		shufps	xmm4, xmm4, 8
		shufps	xmm5, xmm5, 8
		movss	xmm6, [edi + 56]
		movss	xmm7, [edi + 60]
		movlhps	xmm6, xmm6
		movlhps	xmm7, xmm7
		shufps	xmm6, xmm6, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm1, part1[16]
		movaps	xmm0, part1[0]
		subps	xmm1, part6[16]
		subps	xmm0, part6[0]
		mulps	xmm1, xmm4
		movaps	xmm2, xmm0
		addps	xmm0, xmm1
		subps	xmm2, xmm1
		movaps	tmp[80], xmm0
		movaps	tmp[192], xmm2
		movaps	xmm1, part4[16]
		movaps	xmm0, part4[0]
		subps	xmm1, part5[16]
		subps	xmm0, part5[0]
		mulps	xmm1, xmm5
		movaps	xmm2, xmm0
		addps	xmm0, xmm1
		subps	xmm2, xmm1
		movaps	tmp[96], xmm0
		movaps	tmp[176], xmm2
		movaps	xmm1, part8[16]
		movaps	xmm0, part8[0]
		subps	xmm1, part2[16]
		subps	xmm0, part2[0]
		mulps	xmm1, xmm6
		movaps	xmm2, xmm0
		addps	xmm0, xmm1
		subps	xmm2, xmm1
		movaps	tmp[112], xmm0
		movaps	tmp[160], xmm2
		movaps	xmm1, part3[16]
		movaps	xmm0, part3[0]
		subps	xmm1, part7[16]
		subps	xmm0, part7[0]
		mulps	xmm1, xmm7
		movaps	xmm2, xmm0
		addps	xmm0, xmm1
		subps	xmm2, xmm1
		movaps	tmp[128], xmm0
		movaps	tmp[144], xmm2

		mov		esi, window
		mov		edi, pOutput
		movss	xmm1, [esi]
		movss	xmm3, [esi + 4]
		movss	xmm5, [esi + 8]
		movss	xmm7, [esi + 12]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[144]
		movaps	xmm2, tmp[160]
		movaps	xmm4, tmp[176]
		movaps	xmm6, tmp[192]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi], xmm0
		movaps	[edi + 16], xmm2
		movaps	[edi + 32], xmm4
		movaps	[edi + 48], xmm6
		movss	xmm1, [esi + 16]
		movss	xmm3, [esi + 20]
		movss	xmm5, [esi + 24]
		movss	xmm7, [esi + 28]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[208]
		movaps	xmm2, tmp[224]
		movaps	xmm4, tmp[240]
		movaps	xmm6, tmp[256]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi + 64], xmm0
		movaps	[edi + 80], xmm2
		movaps	[edi + 96], xmm4
		movaps	[edi + 112], xmm6
		movss	xmm1, [esi + 32]
		movss	xmm3, [esi + 36]
		movss	xmm5, [esi + 40]
		movss	xmm7, [esi + 44]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[272]
		movaps	xmm2, tmp[272]
		movaps	xmm4, tmp[256]
		movaps	xmm6, tmp[240]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi + 128], xmm0
		movaps	[edi + 144], xmm2
		movaps	[edi + 160], xmm4
		movaps	[edi + 176], xmm6
		movss	xmm1, [esi + 48]
		movss	xmm3, [esi + 52]
		movss	xmm5, [esi + 56]
		movss	xmm7, [esi + 60]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[224]
		movaps	xmm2, tmp[208]
		movaps	xmm4, tmp[192]
		movaps	xmm6, tmp[176]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi + 192], xmm0
		movaps	[edi + 208], xmm2
		movaps	[edi + 224], xmm4
		movaps	[edi + 240], xmm6
		movss	xmm1, [esi + 64]
		movss	xmm3, [esi + 68]
		movss	xmm5, [esi + 72]
		movss	xmm7, [esi + 76]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[160]
		movaps	xmm2, tmp[144]
		movaps	xmm4, tmp[128]
		movaps	xmm6, tmp[112]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi + 256], xmm0
		movaps	[edi + 272], xmm2
		movaps	[edi + 288], xmm4
		movaps	[edi + 304], xmm6
		movss	xmm1, [esi + 80]
		movss	xmm3, [esi + 84]
		movss	xmm5, [esi + 88]
		movss	xmm7, [esi + 92]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[96]
		movaps	xmm2, tmp[80]
		movaps	xmm4, tmp[64]
		movaps	xmm6, tmp[48]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi + 320], xmm0
		movaps	[edi + 336], xmm2
		movaps	[edi + 352], xmm4
		movaps	[edi + 368], xmm6
		movss	xmm1, [esi + 96]
		movss	xmm3, [esi + 100]
		movss	xmm5, [esi + 104]
		movss	xmm7, [esi + 108]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[32]
		movaps	xmm2, tmp[16]
		movaps	xmm4, tmp[0]
		movaps	xmm6, tmp[0]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi + 384], xmm0
		movaps	[edi + 400], xmm2
		movaps	[edi + 416], xmm4
		movaps	[edi + 432], xmm6
		movss	xmm1, [esi + 112]
		movss	xmm3, [esi + 116]
		movss	xmm5, [esi + 120]
		movss	xmm7, [esi + 124]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[16]
		movaps	xmm2, tmp[32]
		movaps	xmm4, tmp[48]
		movaps	xmm6, tmp[64]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi + 448], xmm0
		movaps	[edi + 464], xmm2
		movaps	[edi + 480], xmm4
		movaps	[edi + 496], xmm6
		movss	xmm1, [esi + 128]
		movss	xmm3, [esi + 132]
		movss	xmm5, [esi + 136]
		movss	xmm7, [esi + 140]
		movlhps	xmm1, xmm1
		movlhps	xmm3, xmm3
		movlhps	xmm5, xmm5
		movlhps	xmm7, xmm7
		shufps	xmm1, xmm1, 8
		shufps	xmm3, xmm3, 8
		shufps	xmm5, xmm5, 8
		shufps	xmm7, xmm7, 8
		movaps	xmm0, tmp[80]
		movaps	xmm2, tmp[96]
		movaps	xmm4, tmp[112]
		movaps	xmm6, tmp[128]
		mulps	xmm0, xmm1
		mulps	xmm2, xmm3
		mulps	xmm4, xmm5
		mulps	xmm6, xmm7
		movaps	[edi + 512], xmm0
		movaps	[edi + 528], xmm2
		movaps	[edi + 544], xmm4
		movaps	[edi + 560], xmm6
	}
}

static __forceinline void HELPER_Imdct36X4Implementation( float pInput[][4], float pOutput[][4], const float window[] )
{
	for ( int i = 0; i < 4; ++i )
	{
		HELPER_Imdct36X1( ( float ( * )[4] )&pInput[0][i], ( float ( * )[4] )&pOutput[0][i], window );
	}
}

static void HELPER_Imdct36X4( float pInput[][4], float pOutput[][4], const float window[] )
{
	int samplesAligned = 0;
	if ( !( ( ( unsigned int )pInput | ( unsigned int )pOutput | ( unsigned int )window ) & 0xf ) )
	{
		samplesAligned = 1;
	}

	if ( staticDetectCPU.hasSSE && samplesAligned )
	{
		HELPER_Imdct36X4SseImplementation( pInput, pOutput, window );
	}
	else
	{
		HELPER_Imdct36X4Implementation( pInput, pOutput, window );
	}
}

static void HELPER_OverlapAddX4( float xr[][4], float rawout[][4], float prev[][4] )
{
	int samplesAligned = 0;
	if ( !( ( ( unsigned int )xr | ( unsigned int )rawout | ( unsigned int )prev ) & 0xf ) )
	{
		samplesAligned = 1;
	}

	if ( staticDetectCPU.hasSSE && samplesAligned )
	{
		__asm
		{
			mov		edi, rawout
			mov		edx, xr
			mov		esi, prev
			mov		ecx, 9

		addSamples:
			movaps	xmm0, [esi]
			movaps	xmm2, [esi + 16]
			movaps	xmm1, [edi]
			movaps	xmm3, [edi + 16]
			addps	xmm0, xmm1
			addps	xmm2, xmm3
			movaps	[edx], xmm0
			movaps	[edx + 16], xmm2
			add		esi, 32
			add		edi, 32
			add		edx, 32
			sub		ecx, 1
			jne		addSamples

			mov		esi, prev
			mov		ecx, 9

		saveSamples:
			movaps	xmm0, [edi]
			movaps	xmm1, [edi + 16]
			movaps	[esi], xmm0
			movaps	[esi + 16], xmm1
			add		esi, 32
			add		edi, 32
			sub		ecx, 1
			jne		saveSamples
		}
	}
	else
	{
		for ( int i = 0; i < 4; ++i )
		{
			xr[0][i] = rawout[0][i] + prev[0][i];
			xr[1][i] = rawout[1][i] + prev[1][i];
			xr[2][i] = rawout[2][i] + prev[2][i];
			xr[3][i] = rawout[3][i] + prev[3][i];
			xr[4][i] = rawout[4][i] + prev[4][i];
			xr[5][i] = rawout[5][i] + prev[5][i];
			xr[6][i] = rawout[6][i] + prev[6][i];
			xr[7][i] = rawout[7][i] + prev[7][i];
			xr[8][i] = rawout[8][i] + prev[8][i];
			xr[9][i] = rawout[9][i] + prev[9][i];
			xr[10][i] = rawout[10][i] + prev[10][i];
			xr[11][i] = rawout[11][i] + prev[11][i];
			xr[12][i] = rawout[12][i] + prev[12][i];
			xr[13][i] = rawout[13][i] + prev[13][i];
			xr[14][i] = rawout[14][i] + prev[14][i];
			xr[15][i] = rawout[15][i] + prev[15][i];
			xr[16][i] = rawout[16][i] + prev[16][i];
			xr[17][i] = rawout[17][i] + prev[17][i];

			prev[0][i] = rawout[18][i];
			prev[1][i] = rawout[19][i];
			prev[2][i] = rawout[20][i];
			prev[3][i] = rawout[21][i];
			prev[4][i] = rawout[22][i];
			prev[5][i] = rawout[23][i];
			prev[6][i] = rawout[24][i];
			prev[7][i] = rawout[25][i];
			prev[8][i] = rawout[26][i];
			prev[9][i] = rawout[27][i];
			prev[10][i] = rawout[28][i];
			prev[11][i] = rawout[29][i];
			prev[12][i] = rawout[30][i];
			prev[13][i] = rawout[31][i];
			prev[14][i] = rawout[32][i];
			prev[15][i] = rawout[33][i];
			prev[16][i] = rawout[34][i];
			prev[17][i] = rawout[35][i];
		}
	}
}

void HELPER_FrequencyInversionX4( float xr[][18][4] )
{
	float *p = ( float * )xr;
	float *pEnd = p + 576;
	for ( ; p < pEnd; p += 72 )
	{
		float temp0, temp1, temp2, temp3, temp4, temp5;

		temp0 = p[5];
		temp1 = p[7];
		temp2 = p[13];
		temp3 = p[15];
		temp4 = p[21];
		temp5 = p[23];

		temp0 *= -1.0f;
		temp1 *= -1.0f;
		temp2 *= -1.0f;
		temp3 *= -1.0f;
		temp4 *= -1.0f;
		temp5 *= -1.0f;

		p[5] = temp0;
		p[7] = temp1;
		p[13] = temp2;
		p[15] = temp3;
		p[21] = temp4;
		p[23] = temp5;

		temp0 = p[29];
		temp1 = p[31];
		temp2 = p[37];
		temp3 = p[39];
		temp4 = p[45];
		temp5 = p[47];

		temp0 *= -1.0f;
		temp1 *= -1.0f;
		temp2 *= -1.0f;
		temp3 *= -1.0f;
		temp4 *= -1.0f;
		temp5 *= -1.0f;

		p[29] = temp0;
		p[31] = temp1;
		p[37] = temp2;
		p[39] = temp3;
		p[45] = temp4;
		p[47] = temp5;

		temp0 = p[53];
		temp1 = p[55];
		temp2 = p[61];
		temp3 = p[63];
		temp4 = p[69];
		temp5 = p[71];

		temp0 *= -1.0f;
		temp1 *= -1.0f;
		temp2 *= -1.0f;
		temp3 *= -1.0f;
		temp4 *= -1.0f;
		temp5 *= -1.0f;

		p[53] = temp0;
		p[55] = temp1;
		p[61] = temp2;
		p[63] = temp3;
		p[69] = temp4;
		p[71] = temp5;
	}
}

class HELPER_FToI
{
public:
	static int Fast( float value );
};

void HELPER_ReorderForS16PolySynth( float xr[][18][4], short out[][32] )
{
	short *pDst = ( short * )out;
	float *pSrc = ( float * )xr;
	short *pEnd = pDst + 576;
	for ( ; pDst < pEnd; pDst += 32 )
	{
		if ( staticDetectCPU.hasSSE )
		{
			float scale = 16384.0f;
			__asm
			{
				mov		esi, pSrc
				mov		edi, pDst
				movss	xmm7, scale
				movlhps	xmm7, xmm7
				shufps	xmm7, xmm7, 8

				movlps	xmm0, [esi]
				movlps	xmm1, [esi + 8]
				mulps	xmm0, xmm7
				movlps	xmm2, [esi + 288]
				mulps	xmm1, xmm7
				movlps	xmm3, [esi + 296]
				cvtps2pi	mm0, xmm0
				mulps	xmm2, xmm7
				cvtps2pi	mm1, xmm1
				mulps	xmm3, xmm7
				packssdw	mm0, mm1
				cvtps2pi	mm2, xmm2
				movntq	[edi], mm0
				cvtps2pi	mm3, xmm3
				packssdw	mm2, mm3
				movntq	[edi + 8], mm2

				movlps	xmm0, [esi + 576]
				movlps	xmm1, [esi + 584]
				mulps	xmm0, xmm7
				movlps	xmm2, [esi + 864]
				mulps	xmm1, xmm7
				movlps	xmm3, [esi + 872]
				cvtps2pi	mm0, xmm0
				mulps	xmm2, xmm7
				cvtps2pi	mm1, xmm1
				mulps	xmm3, xmm7
				packssdw	mm0, mm1
				cvtps2pi	mm2, xmm2
				movntq	[edi + 16], mm0
				cvtps2pi	mm3, xmm3
				packssdw	mm2, mm3
				movntq	[edi + 24], mm2

				movlps	xmm0, [esi + 1152]
				movlps	xmm1, [esi + 1160]
				mulps	xmm0, xmm7
				movlps	xmm2, [esi + 1440]
				mulps	xmm1, xmm7
				movlps	xmm3, [esi + 1448]
				cvtps2pi	mm0, xmm0
				mulps	xmm2, xmm7
				cvtps2pi	mm1, xmm1
				mulps	xmm3, xmm7
				packssdw	mm0, mm1
				cvtps2pi	mm2, xmm2
				movntq	[edi + 32], mm0
				cvtps2pi	mm3, xmm3
				packssdw	mm2, mm3
				movntq	[edi + 40], mm2

				movlps	xmm0, [esi + 1728]
				movlps	xmm1, [esi + 1736]
				mulps	xmm0, xmm7
				movlps	xmm2, [esi + 2016]
				mulps	xmm1, xmm7
				movlps	xmm3, [esi + 2024]
				cvtps2pi	mm0, xmm0
				mulps	xmm2, xmm7
				cvtps2pi	mm1, xmm1
				mulps	xmm3, xmm7
				packssdw	mm0, mm1
				cvtps2pi	mm2, xmm2
				movntq	[edi + 48], mm0
				cvtps2pi	mm3, xmm3
				packssdw	mm2, mm3
				movntq	[edi + 56], mm2

				add		esi, 288
				add		edi, 8
				emms
			}
		}
		else
		{
			float temp0, temp1, temp2, temp3;

			temp0 = pSrc[0];
			temp1 = pSrc[1];
			temp2 = pSrc[2];
			temp3 = pSrc[3];
			temp0 *= 16384.0f;
			temp1 *= 16384.0f;
			temp2 *= 16384.0f;
			temp3 *= 16384.0f;
			pDst[0] = ( short )HELPER_FToI::Fast( temp0 );
			pDst[1] = ( short )HELPER_FToI::Fast( temp1 );
			pDst[2] = ( short )HELPER_FToI::Fast( temp2 );
			pDst[3] = ( short )HELPER_FToI::Fast( temp3 );

			temp0 = pSrc[72];
			temp1 = pSrc[73];
			temp2 = pSrc[74];
			temp3 = pSrc[75];
			temp0 *= 16384.0f;
			temp1 *= 16384.0f;
			temp2 *= 16384.0f;
			temp3 *= 16384.0f;
			pDst[4] = ( short )HELPER_FToI::Fast( temp0 );
			pDst[5] = ( short )HELPER_FToI::Fast( temp1 );
			pDst[6] = ( short )HELPER_FToI::Fast( temp2 );
			pDst[7] = ( short )HELPER_FToI::Fast( temp3 );

			temp0 = pSrc[144];
			temp1 = pSrc[145];
			temp2 = pSrc[146];
			temp3 = pSrc[147];
			temp0 *= 16384.0f;
			temp1 *= 16384.0f;
			temp2 *= 16384.0f;
			temp3 *= 16384.0f;
			pDst[8] = ( short )HELPER_FToI::Fast( temp0 );
			pDst[9] = ( short )HELPER_FToI::Fast( temp1 );
			pDst[10] = ( short )HELPER_FToI::Fast( temp2 );
			pDst[11] = ( short )HELPER_FToI::Fast( temp3 );

			temp0 = pSrc[216];
			temp1 = pSrc[217];
			temp2 = pSrc[218];
			temp3 = pSrc[219];
			temp0 *= 16384.0f;
			temp1 *= 16384.0f;
			temp2 *= 16384.0f;
			temp3 *= 16384.0f;
			pDst[12] = ( short )HELPER_FToI::Fast( temp0 );
			pDst[13] = ( short )HELPER_FToI::Fast( temp1 );
			pDst[14] = ( short )HELPER_FToI::Fast( temp2 );
			pDst[15] = ( short )HELPER_FToI::Fast( temp3 );

			temp0 = pSrc[288];
			temp1 = pSrc[289];
			temp2 = pSrc[290];
			temp3 = pSrc[291];
			temp0 *= 16384.0f;
			temp1 *= 16384.0f;
			temp2 *= 16384.0f;
			temp3 *= 16384.0f;
			pDst[16] = ( short )HELPER_FToI::Fast( temp0 );
			pDst[17] = ( short )HELPER_FToI::Fast( temp1 );
			pDst[18] = ( short )HELPER_FToI::Fast( temp2 );
			pDst[19] = ( short )HELPER_FToI::Fast( temp3 );

			temp0 = pSrc[360];
			temp1 = pSrc[361];
			temp2 = pSrc[362];
			temp3 = pSrc[363];
			temp0 *= 16384.0f;
			temp1 *= 16384.0f;
			temp2 *= 16384.0f;
			temp3 *= 16384.0f;
			pDst[20] = ( short )HELPER_FToI::Fast( temp0 );
			pDst[21] = ( short )HELPER_FToI::Fast( temp1 );
			pDst[22] = ( short )HELPER_FToI::Fast( temp2 );
			pDst[23] = ( short )HELPER_FToI::Fast( temp3 );

			temp0 = pSrc[432];
			temp1 = pSrc[433];
			temp2 = pSrc[434];
			temp3 = pSrc[435];
			temp0 *= 16384.0f;
			temp1 *= 16384.0f;
			temp2 *= 16384.0f;
			temp3 *= 16384.0f;
			pDst[24] = ( short )HELPER_FToI::Fast( temp0 );
			pDst[25] = ( short )HELPER_FToI::Fast( temp1 );
			pDst[26] = ( short )HELPER_FToI::Fast( temp2 );
			pDst[27] = ( short )HELPER_FToI::Fast( temp3 );

			temp0 = pSrc[504];
			temp1 = pSrc[505];
			temp2 = pSrc[506];
			temp3 = pSrc[507];
			temp0 *= 16384.0f;
			temp1 *= 16384.0f;
			temp2 *= 16384.0f;
			temp3 *= 16384.0f;
			pDst[28] = ( short )HELPER_FToI::Fast( temp0 );
			pDst[29] = ( short )HELPER_FToI::Fast( temp1 );
			pDst[30] = ( short )HELPER_FToI::Fast( temp2 );
			pDst[31] = ( short )HELPER_FToI::Fast( temp3 );
		}
		pSrc += 4;
	}
}

int HELPER_FToI::Fast( float value )
{
	int rounded;
	__asm
	{
		fld		value
		fistp	rounded
	}
	int result = rounded;
	return result;
}

void HELPER_ReorderForFPolySynth( float xr[][18][4], float out[][32] )
{
	float *pDst = ( float * )out;
	float *pSrc = ( float * )xr;
	float *pEnd = pDst + 576;
	for ( ; pDst < pEnd; pDst += 32 )
	{
		float temp0, temp1, temp2, temp3;

		temp0 = pSrc[0];
		temp1 = pSrc[1];
		temp2 = pSrc[2];
		temp3 = pSrc[3];
		pDst[0] = temp0;
		pDst[1] = temp1;
		pDst[2] = temp2;
		pDst[3] = temp3;

		temp0 = pSrc[72];
		temp1 = pSrc[73];
		temp2 = pSrc[74];
		temp3 = pSrc[75];
		pDst[4] = temp0;
		pDst[5] = temp1;
		pDst[6] = temp2;
		pDst[7] = temp3;

		temp0 = pSrc[144];
		temp1 = pSrc[145];
		temp2 = pSrc[146];
		temp3 = pSrc[147];
		pDst[8] = temp0;
		pDst[9] = temp1;
		pDst[10] = temp2;
		pDst[11] = temp3;

		temp0 = pSrc[216];
		temp1 = pSrc[217];
		temp2 = pSrc[218];
		temp3 = pSrc[219];
		pDst[12] = temp0;
		pDst[13] = temp1;
		pDst[14] = temp2;
		pDst[15] = temp3;

		temp0 = pSrc[288];
		temp1 = pSrc[289];
		temp2 = pSrc[290];
		temp3 = pSrc[291];
		pDst[16] = temp0;
		pDst[17] = temp1;
		pDst[18] = temp2;
		pDst[19] = temp3;

		temp0 = pSrc[360];
		temp1 = pSrc[361];
		temp2 = pSrc[362];
		temp3 = pSrc[363];
		pDst[20] = temp0;
		pDst[21] = temp1;
		pDst[22] = temp2;
		pDst[23] = temp3;

		temp0 = pSrc[432];
		temp1 = pSrc[433];
		temp2 = pSrc[434];
		temp3 = pSrc[435];
		pDst[24] = temp0;
		pDst[25] = temp1;
		pDst[26] = temp2;
		pDst[27] = temp3;

		temp0 = pSrc[504];
		temp1 = pSrc[505];
		temp2 = pSrc[506];
		temp3 = pSrc[507];
		pDst[28] = temp0;
		pDst[29] = temp1;
		pDst[30] = temp2;
		pDst[31] = temp3;

		pSrc += 4;
	}
}

}
}
}
