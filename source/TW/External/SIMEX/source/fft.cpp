#include <math.h>

#include <rw/audio/core/system.h>

#include "fft.h"

namespace SIMEX
{

using rw::audio::core::System;

#define SQRT_HALF 0.70710678f

struct FFT
{
	int order;
	float *pCosTable;
	float *pSinTable;
	int *pBitRevTable;
};

int FFT_InitComplex( void **fft, int order )
{
	int i, j, tableSize;
	*fft = System::GetInstance()->Alloc( sizeof( FFT ), "FFT Instance", 16 );
	if ( !*fft )
		return -1;

	FFT *pFFT = (FFT *)*fft;
	pFFT->order = order;
	int nPoints = 1 << order;
	int bits;
	tableSize = nPoints / 2 + 1;
	pFFT->pCosTable = (float *)System::GetInstance()->Alloc( tableSize * sizeof( float ), "FFT pCosTable", 16 );
	if ( !pFFT->pCosTable )
	{
		System::GetInstance()->Free( *fft );
		*fft = NULL;
		return -1;
	}
	for ( i = 0; i < tableSize; ++i )
	{
		float cosine = cos( i * 3.1415927f / nPoints );
		pFFT->pCosTable[i] = cosine;
	}

	pFFT->pSinTable = (float *)System::GetInstance()->Alloc( tableSize * sizeof( float ), "FFT pSinTable", 16 );
	if ( !pFFT->pSinTable )
	{
		System::GetInstance()->Free( pFFT->pCosTable );
		System::GetInstance()->Free( *fft );
		*fft = NULL;
		return -1;
	}
	for ( i = 0; i < tableSize; ++i )
	{
		float sine = sin( i * 3.1415927f / nPoints );
		pFFT->pSinTable[i] = sine;
	}

	pFFT->pBitRevTable = (int *)System::GetInstance()->Alloc( ( nPoints + 2 ) * sizeof( int ), "FFT pBitRevTable", 16 );
	if ( !pFFT->pBitRevTable )
	{
		System::GetInstance()->Free( pFFT->pCosTable );
		System::GetInstance()->Free( pFFT->pSinTable );
		System::GetInstance()->Free( *fft );
		*fft = NULL;
		return -1;
	}
	for ( i = 0; i < nPoints; ++i )
	{
		bits = i;
		pFFT->pBitRevTable[i] = 0;
		for ( j = 0; j < order; ++j )
		{
			pFFT->pBitRevTable[i] <<= 1;
			pFFT->pBitRevTable[i] |= bits & 1;
			bits >>= 1;
		}
	}
	pFFT->pBitRevTable[nPoints] = nPoints;
	pFFT->pBitRevTable[nPoints + 1] = nPoints + 1;
	return 0;
}

int FFT_InitReal( void **fft, int order )
{
	return FFT_InitComplex( fft, order - 1 );
}

int FFT_Free( void **fft )
{
	if ( !*fft )
		return -1;
	FFT *pFFT = (FFT *)*fft;
	System *pSystem = System::GetInstance();
	pSystem->Free( pFFT->pCosTable );
	pSystem->Free( pFFT->pSinTable );
	pSystem->Free( pFFT->pBitRevTable );
	pSystem->Free( *fft );
	*fft = 0;
	return 0;
}

void FFT_ForwardComplex( void *fft, float *buffer )
{
	float *pCos;
	int *pBitRev;
	float fSin;
	int first, rightStart;
	float vImag, br;
	int stride;
	FFT *pFFT = (FFT *)fft;
	int step;
	float cosValue, vReal;
	float *pSin;
	int nFFTSize, span, l;
	float xr, bi;
	int tableindex;
	float xi;
	int j, m;

	pCos = pFFT->pCosTable;
	pSin = pFFT->pSinTable;
	pBitRev = pFFT->pBitRevTable;
	nFFTSize = 1 << pFFT->order;

	// Put the complex pairs in bit-reversed order.
	for ( step = 0, j = 0; step < nFFTSize; ++step, j += 2 )
	{
		if ( step < pBitRev[step] )
		{
			xr = buffer[j];
			xi = buffer[j + 1];
			l = pBitRev[step] << 1;
			buffer[j] = buffer[l];
			buffer[j + 1] = buffer[l + 1];
			buffer[l] = xr;
			buffer[l + 1] = xi;
		}
	}

	for ( j = 0; j < 2 * nFFTSize; j += 4 )
	{
		xr = buffer[j];
		xi = buffer[j + 1];
		br = buffer[j + 2];
		bi = buffer[j + 3];
		buffer[j] = xr + br;
		buffer[j + 1] = xi + bi;
		buffer[j + 2] = xr - br;
		buffer[j + 3] = xi - bi;
	}

	for ( j = 0; j < 2 * nFFTSize; j += 8 )
	{
		xr = buffer[j];
		xi = buffer[j + 1];
		br = buffer[j + 4];
		bi = buffer[j + 5];
		buffer[j] = xr + br;
		buffer[j + 1] = xi + bi;
		buffer[j + 4] = xr - br;
		buffer[j + 5] = xi - bi;

		xr = buffer[j + 2];
		xi = buffer[j + 3];
		br = buffer[j + 6];
		bi = buffer[j + 7];
		buffer[j + 2] = xr + bi;
		buffer[j + 3] = xi - br;
		buffer[j + 6] = xr - bi;
		buffer[j + 7] = xi + br;
	}

	for ( j = 0; j < 2 * nFFTSize; j += 16 )
	{
		xr = buffer[j];
		xi = buffer[j + 1];
		br = buffer[j + 8];
		bi = buffer[j + 9];
		buffer[j] = xr + br;
		buffer[j + 1] = xi + bi;
		buffer[j + 8] = xr - br;
		buffer[j + 9] = xi - bi;

		xr = buffer[j + 4];
		xi = buffer[j + 5];
		br = buffer[j + 12];
		bi = buffer[j + 13];
		buffer[j + 4] = xr + bi;
		buffer[j + 5] = xi - br;
		buffer[j + 12] = xr - bi;
		buffer[j + 13] = xi + br;

		xr = buffer[j + 2];
		xi = buffer[j + 3];
		vReal = SQRT_HALF * buffer[j + 10];
		vImag = SQRT_HALF * buffer[j + 11];
		br = vReal + vImag;
		bi = vReal - vImag;
		buffer[j + 2] = xr + br;
		buffer[j + 3] = xi - bi;
		buffer[j + 10] = xr - br;
		buffer[j + 11] = xi + bi;

		xr = buffer[j + 6];
		xi = buffer[j + 7];
		vReal = SQRT_HALF * buffer[j + 14];
		vImag = SQRT_HALF * buffer[j + 15];
		br = vReal - vImag;
		bi = vReal + vImag;
		buffer[j + 6] = xr - br;
		buffer[j + 7] = xi - bi;
		buffer[j + 14] = xr + br;
		buffer[j + 15] = xi + bi;
	}

	// The remaining stages use one table lookup for four butterflies.
	stride = nFFTSize >> 4;
	span = 16;
	for ( step = 0; step < pFFT->order - 3; ++step )
	{
		first = 0;
		for ( j = 0; j < stride; ++j )
		{
			rightStart = first + span;
			xr = buffer[first];
			xi = buffer[first + 1];
			br = buffer[rightStart];
			bi = buffer[rightStart + 1];
			buffer[first] = xr + br;
			buffer[first + 1] = xi + bi;
			buffer[rightStart] = xr - br;
			buffer[rightStart + 1] = xi - bi;

			m = span >> 1;
			xr = buffer[first + m];
			xi = buffer[first + m + 1];
			br = buffer[rightStart + m];
			bi = buffer[rightStart + m + 1];
			buffer[first + m] = xr + bi;
			buffer[first + m + 1] = xi - br;
			buffer[rightStart + m] = xr - bi;
			buffer[rightStart + m + 1] = xi + br;

			m = span >> 2;
			xr = buffer[first + m];
			xi = buffer[first + m + 1];
			vReal = SQRT_HALF * buffer[rightStart + m];
			vImag = SQRT_HALF * buffer[rightStart + m + 1];
			br = vReal + vImag;
			bi = vReal - vImag;
			buffer[first + m] = xr + br;
			buffer[first + m + 1] = xi - bi;
			buffer[rightStart + m] = xr - br;
			buffer[rightStart + m + 1] = xi + bi;

			m = ( span >> 1 ) + ( span >> 2 );
			xr = buffer[first + m];
			xi = buffer[first + m + 1];
			vReal = SQRT_HALF * buffer[rightStart + m];
			vImag = SQRT_HALF * buffer[rightStart + m + 1];
			br = vReal - vImag;
			bi = vReal + vImag;
			buffer[first + m] = xr - br;
			buffer[first + m + 1] = xi - bi;
			buffer[rightStart + m] = xr + br;
			buffer[rightStart + m + 1] = xi + bi;

			for ( l = 2; l < ( span >> 2 ); l += 2 )
			{
				tableindex = l * stride;
				cosValue = pCos[tableindex];
				fSin = pSin[tableindex];
				xr = buffer[first + l];
				xi = buffer[first + l + 1];
				br = cosValue * buffer[rightStart + l] + fSin * buffer[rightStart + l + 1];
				bi = cosValue * buffer[rightStart + l + 1] - fSin * buffer[rightStart + l];
				buffer[first + l] = xr + br;
				buffer[first + l + 1] = xi + bi;
				buffer[rightStart + l] = xr - br;
				buffer[rightStart + l + 1] = xi - bi;

				m = span - l;
				xr = buffer[first + m];
				xi = buffer[first + m + 1];
				br = -cosValue * buffer[rightStart + m] + fSin * buffer[rightStart + m + 1];
				bi = -cosValue * buffer[rightStart + m + 1] - fSin * buffer[rightStart + m];
				buffer[first + m] = xr + br;
				buffer[first + m + 1] = xi + bi;
				buffer[rightStart + m] = xr - br;
				buffer[rightStart + m + 1] = xi - bi;

				m = ( span >> 1 ) - l;
				xr = buffer[first + m];
				xi = buffer[first + m + 1];
				br = fSin * buffer[rightStart + m] + cosValue * buffer[rightStart + m + 1];
				bi = fSin * buffer[rightStart + m + 1] - cosValue * buffer[rightStart + m];
				buffer[first + m] = xr + br;
				buffer[first + m + 1] = xi + bi;
				buffer[rightStart + m] = xr - br;
				buffer[rightStart + m + 1] = xi - bi;

				m = ( span >> 1 ) + l;
				xr = buffer[first + m];
				xi = buffer[first + m + 1];
				br = -fSin * buffer[rightStart + m] + cosValue * buffer[rightStart + m + 1];
				bi = -fSin * buffer[rightStart + m + 1] - cosValue * buffer[rightStart + m];
				buffer[first + m] = xr + br;
				buffer[first + m + 1] = xi + bi;
				buffer[rightStart + m] = xr - br;
				buffer[rightStart + m + 1] = xi - bi;
			}
			first += span * 2;
		}
		stride >>= 1;
		span <<= 1;
	}
}

void FFT_ForwardReal( void *fft, float *buffer )
{
	int i, j;
	float cosR;
	float *pCos;
	float fSin;
	float sinRealDiff, realMinus;
	float fCos;
	float cosPlusImag;
	float *sines;
	int N;
	float sinIm, realPlus;
	FFT *pFFT = (FFT *)fft;
	float imagDiff, plusImag;

	FFT_ForwardComplex( fft, buffer );
	pCos = pFFT->pCosTable;
	sines = pFFT->pSinTable;
	N = 1 << ( pFFT->order + 1 );
	buffer[N] = buffer[0];
	buffer[N + 1] = buffer[1];

	for ( i = 0, j = 0; i <= ( N >> 1 ); i += 2, ++j )
	{
		realPlus = buffer[i] + buffer[N - i];
		realMinus = buffer[i] - buffer[N - i];
		plusImag = buffer[i + 1] + buffer[N - i + 1];
		imagDiff = buffer[i + 1] - buffer[N - i + 1];
		fCos = pCos[j];
		fSin = sines[j];
		sinRealDiff = fSin * realMinus;
		cosR = fCos * realMinus;
		sinIm = fSin * plusImag;
		cosPlusImag = fCos * plusImag;
		buffer[i] = ( realPlus - sinRealDiff + cosPlusImag ) / 2.0f;
		buffer[i + 1] = ( imagDiff - cosR - sinIm ) / 2.0f;
		buffer[N - i] = ( realPlus + sinRealDiff - cosPlusImag ) / 2.0f;
		buffer[N - i + 1] = ( -imagDiff - cosR - sinIm ) / 2.0f;
	}
}

void FFT_InverseComplex( void *fft, float *buffer )
{
	float *pCos;
	int *pBitRev;
	float fSin;
	int first, rightStart;
	float vImag, br;
	int stride;
	FFT *pFFT = (FFT *)fft;
	int step;
	float cosValue, vReal;
	float *pSin;
	int nFFTSize, span, l;
	float invSize;
	float xr, bi;
	int tableindex;
	float xi;
	int j, m;

	pCos = pFFT->pCosTable;
	pSin = pFFT->pSinTable;
	pBitRev = pFFT->pBitRevTable;
	nFFTSize = 1 << pFFT->order;
	invSize = 1.0f / nFFTSize;

	// Put the complex pairs in bit-reversed order.
	for ( step = 0, j = 0; step < nFFTSize; ++step, j += 2 )
	{
		if ( step < pBitRev[step] )
		{
			xr = buffer[j];
			xi = buffer[j + 1];
			l = pBitRev[step] << 1;
			buffer[j] = buffer[l];
			buffer[j + 1] = buffer[l + 1];
			buffer[l] = xr;
			buffer[l + 1] = xi;
		}
	}

	for ( j = 0; j < 2 * nFFTSize; j += 4 )
	{
		xr = buffer[j];
		xi = buffer[j + 1];
		br = buffer[j + 2];
		bi = buffer[j + 3];
		buffer[j] = ( xr + br ) * invSize;
		buffer[j + 1] = ( xi + bi ) * invSize;
		buffer[j + 2] = ( xr - br ) * invSize;
		buffer[j + 3] = ( xi - bi ) * invSize;
	}

	for ( j = 0; j < 2 * nFFTSize; j += 8 )
	{
		xr = buffer[j];
		xi = buffer[j + 1];
		br = buffer[j + 4];
		bi = buffer[j + 5];
		buffer[j] = xr + br;
		buffer[j + 1] = xi + bi;
		buffer[j + 4] = xr - br;
		buffer[j + 5] = xi - bi;

		xr = buffer[j + 2];
		xi = buffer[j + 3];
		br = buffer[j + 6];
		bi = buffer[j + 7];
		buffer[j + 2] = xr - bi;
		buffer[j + 3] = xi + br;
		buffer[j + 6] = xr + bi;
		buffer[j + 7] = xi - br;
	}

	for ( j = 0; j < 2 * nFFTSize; j += 16 )
	{
		xr = buffer[j];
		xi = buffer[j + 1];
		br = buffer[j + 8];
		bi = buffer[j + 9];
		buffer[j] = xr + br;
		buffer[j + 1] = xi + bi;
		buffer[j + 8] = xr - br;
		buffer[j + 9] = xi - bi;

		xr = buffer[j + 4];
		xi = buffer[j + 5];
		br = buffer[j + 12];
		bi = buffer[j + 13];
		buffer[j + 4] = xr - bi;
		buffer[j + 5] = xi + br;
		buffer[j + 12] = xr + bi;
		buffer[j + 13] = xi - br;

		xr = buffer[j + 2];
		xi = buffer[j + 3];
		vReal = SQRT_HALF * buffer[j + 10];
		vImag = SQRT_HALF * buffer[j + 11];
		br = vReal - vImag;
		bi = vReal + vImag;
		buffer[j + 2] = xr + br;
		buffer[j + 3] = xi + bi;
		buffer[j + 10] = xr - br;
		buffer[j + 11] = xi - bi;

		xr = buffer[j + 6];
		xi = buffer[j + 7];
		vReal = SQRT_HALF * buffer[j + 14];
		vImag = SQRT_HALF * buffer[j + 15];
		br = vReal + vImag;
		bi = vReal - vImag;
		buffer[j + 6] = xr - br;
		buffer[j + 7] = xi + bi;
		buffer[j + 14] = xr + br;
		buffer[j + 15] = xi - bi;
	}

	// The remaining stages use one table lookup for four butterflies.
	stride = nFFTSize >> 4;
	span = 16;
	for ( step = 0; step < pFFT->order - 3; ++step )
	{
		first = 0;
		for ( j = 0; j < stride; ++j )
		{
			rightStart = first + span;
			xr = buffer[first];
			xi = buffer[first + 1];
			br = buffer[rightStart];
			bi = buffer[rightStart + 1];
			buffer[first] = xr + br;
			buffer[first + 1] = xi + bi;
			buffer[rightStart] = xr - br;
			buffer[rightStart + 1] = xi - bi;

			m = span >> 1;
			xr = buffer[first + m];
			xi = buffer[first + m + 1];
			br = buffer[rightStart + m];
			bi = buffer[rightStart + m + 1];
			buffer[first + m] = xr - bi;
			buffer[first + m + 1] = xi + br;
			buffer[rightStart + m] = xr + bi;
			buffer[rightStart + m + 1] = xi - br;

			m = span >> 2;
			xr = buffer[first + m];
			xi = buffer[first + m + 1];
			vReal = SQRT_HALF * buffer[rightStart + m];
			vImag = SQRT_HALF * buffer[rightStart + m + 1];
			br = vReal - vImag;
			bi = vReal + vImag;
			buffer[first + m] = xr + br;
			buffer[first + m + 1] = xi + bi;
			buffer[rightStart + m] = xr - br;
			buffer[rightStart + m + 1] = xi - bi;

			m = ( span >> 1 ) + ( span >> 2 );
			xr = buffer[first + m];
			xi = buffer[first + m + 1];
			vReal = SQRT_HALF * buffer[rightStart + m];
			vImag = SQRT_HALF * buffer[rightStart + m + 1];
			br = vReal + vImag;
			bi = vReal - vImag;
			buffer[first + m] = xr - br;
			buffer[first + m + 1] = xi + bi;
			buffer[rightStart + m] = xr + br;
			buffer[rightStart + m + 1] = xi - bi;

			for ( l = 2; l < ( span >> 2 ); l += 2 )
			{
				tableindex = l * stride;
				cosValue = pCos[tableindex];
				fSin = pSin[tableindex];
				xr = buffer[first + l];
				xi = buffer[first + l + 1];
				br = cosValue * buffer[rightStart + l] - fSin * buffer[rightStart + l + 1];
				bi = cosValue * buffer[rightStart + l + 1] + fSin * buffer[rightStart + l];
				buffer[first + l] = xr + br;
				buffer[first + l + 1] = xi + bi;
				buffer[rightStart + l] = xr - br;
				buffer[rightStart + l + 1] = xi - bi;

				m = span - l;
				xr = buffer[first + m];
				xi = buffer[first + m + 1];
				br = -cosValue * buffer[rightStart + m] - fSin * buffer[rightStart + m + 1];
				bi = -cosValue * buffer[rightStart + m + 1] + fSin * buffer[rightStart + m];
				buffer[first + m] = xr + br;
				buffer[first + m + 1] = xi + bi;
				buffer[rightStart + m] = xr - br;
				buffer[rightStart + m + 1] = xi - bi;

				m = ( span >> 1 ) - l;
				xr = buffer[first + m];
				xi = buffer[first + m + 1];
				br = fSin * buffer[rightStart + m] - cosValue * buffer[rightStart + m + 1];
				bi = fSin * buffer[rightStart + m + 1] + cosValue * buffer[rightStart + m];
				buffer[first + m] = xr + br;
				buffer[first + m + 1] = xi + bi;
				buffer[rightStart + m] = xr - br;
				buffer[rightStart + m + 1] = xi - bi;

				m = ( span >> 1 ) + l;
				xr = buffer[first + m];
				xi = buffer[first + m + 1];
				br = -fSin * buffer[rightStart + m] - cosValue * buffer[rightStart + m + 1];
				bi = -fSin * buffer[rightStart + m + 1] + cosValue * buffer[rightStart + m];
				buffer[first + m] = xr + br;
				buffer[first + m + 1] = xi + bi;
				buffer[rightStart + m] = xr - br;
				buffer[rightStart + m + 1] = xi - bi;
			}
			first += span * 2;
		}
		stride >>= 1;
		span <<= 1;
	}
}

void FFT_InverseReal( void *fft, float *buffer )
{
	int i;
	float cosR;
	float *pCos;
	float fSin;
	float sinRealDiff, realMinus;
	float fCos;
	float cosPlusImag;
	float *sines;
	int N;
	float sinIm, realPlus;
	FFT *pFFT = (FFT *)fft;
	float imagDiff, plusImag;

	pCos = pFFT->pCosTable;
	sines = pFFT->pSinTable;
	N = 1 << ( pFFT->order + 1 );

	for ( i = 0; i <= ( N >> 1 ); i += 2 )
	{
		realPlus = buffer[i] + buffer[N - i];
		realMinus = buffer[i] - buffer[N - i];
		plusImag = buffer[i + 1] + buffer[N - i + 1];
		imagDiff = buffer[i + 1] - buffer[N - i + 1];
		fCos = pCos[i >> 1];
		fSin = sines[i >> 1];
		sinRealDiff = fSin * realMinus;
		cosR = fCos * realMinus;
		sinIm = fSin * plusImag;
		cosPlusImag = fCos * plusImag;
		buffer[i] = realPlus - sinRealDiff - cosPlusImag;
		buffer[i + 1] = imagDiff + cosR - sinIm;
		buffer[N - i] = realPlus + sinRealDiff + cosPlusImag;
		buffer[N - i + 1] = -imagDiff + cosR - sinIm;
	}
	FFT_InverseComplex( fft, buffer );
}

}
