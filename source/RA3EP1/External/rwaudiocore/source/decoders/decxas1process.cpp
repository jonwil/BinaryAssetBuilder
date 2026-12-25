#include <string.h>
#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/detectcpu.h"

namespace rw
{
namespace audio
{
namespace core
{

const float Xas1Dec::sShiftMulLut[] =
{
	4.6566128730773926e-010f,
	2.3283064365386963e-010f,
	1.1641532182693481e-010f,
	5.8207660913467407e-011f,
	2.9103830456733704e-011f,
	1.4551915228366852e-011f,
	7.2759576141834259e-012f,
	3.637978807091713e-012f,
	1.8189894035458565e-012f,
	9.0949470177292824e-013f,
	4.5474735088646412e-013f,
	2.2737367544323206e-013f,
	1.1368683772161603e-013f
};

const float Xas1Dec::sFilterPairs[][2] =
{
	{ 0.0f, 0.0f },
	{ 0.9375f, 0.0f },
	{ 1.796875f, -0.8125f },
	{ 1.53125f, -0.859375f }
};

void Xas1Dec::DecodeChannel( unsigned char *pSrc, float *pDst )
{
	__declspec( align( 16 ) ) float history[8];
	float *pHistory = history;
	__declspec( align( 16 ) ) float k0[4];
	__declspec( align( 16 ) ) float k1[4];
	__declspec( align( 16 ) ) float shiftMul[4];

	for ( int i = 0; i < BLOCKS_PER_GROUP; i++ )
	{
		int filterIndex = pSrc[0] & 0x0f;
		k0[i] = sFilterPairs[filterIndex][0];
		k1[i] = sFilterPairs[filterIndex][1];
		int firstValue = ( pSrc[0] & 0xf0 ) + ( ( signed char )pSrc[1] << 8 );
		float firstSample = ( float )firstValue * ( 1.0f / 32768.0f );
		pHistory[i] = firstSample;
		pDst[i * SAMPLES_PER_BLOCK] = pHistory[i];

		int shift = pSrc[2] & 0x0f;
		shiftMul[i] = sShiftMulLut[shift];
		int next = i + 4;
		int nextValue = ( pSrc[2] & 0xf0 ) + ( ( signed char )pSrc[3] << 8 );
		float nextSample = ( float )nextValue * ( 1.0f / 32768.0f );
		pHistory[next] = nextSample;
		pDst[i * SAMPLES_PER_BLOCK + 1] = pHistory[next];
		pSrc += 4;
	}
	pDst += 2;

	if ( staticDetectCPU.hasSSE )
	{
		__declspec( align( 16 ) ) unsigned int mask[2] = { 0xf0000000, 0xf0000000 };
		__asm
		{
			push	edx
			push	esi
			push	edi
			mov		esi, pSrc
			mov		edi, pHistory
			mov		edx, esi
			movaps	xmm7, [edi]
			movaps	xmm6, [edi + 16]
			add		edx, 60
			mov		edi, pDst
		decodeLoop:
			pxor	mm0, mm0
			punpcklbw	mm0, [esi]
			pxor	mm1, mm1
			movq	mm3, mm0
			pxor	mm2, mm2
			punpcklwd	mm1, mm0
			punpckhwd	mm2, mm3
			movq	mm3, mm1
			movq	mm0, mm2
			pslld	mm0, 4
			pslld	mm1, 4
			pand	mm2, mask
			pand	mm3, mask
			cvtpi2ps	xmm0, mm2
			cvtpi2ps	xmm1, mm0
			movlhps	xmm0, xmm0
			movlhps	xmm1, xmm1
			cvtpi2ps	xmm0, mm3
			cvtpi2ps	xmm1, mm1
			movaps	xmm5, xmm6
			mulps	xmm0, shiftMul
			mulps	xmm5, k0
			mulps	xmm7, k1
			addps	xmm0, xmm5
			mulps	xmm1, shiftMul
			addps	xmm7, xmm0
			mulps	xmm6, k1
			movaps	xmm5, xmm7
			mulps	xmm5, k0
			addps	xmm1, xmm5
			addps	xmm6, xmm1
			movaps	xmm5, xmm7
			movaps	xmm4, xmm6
			movaps	xmm3, xmm7
			unpckhps	xmm5, xmm6
			unpcklps	xmm3, xmm4
			movlps	[edi + 256], xmm5
			movhps	[edi + 384], xmm5
			movlps	[edi], xmm3
			movhps	[edi + 128], xmm3
			add		edi, 8
			add		esi, 4
			cmp		esi, edx
			jne		decodeLoop
			emms
			pop		edi
			pop		esi
			pop		edx
		}
	}
	else
	{
		float *pOut = pDst;
		unsigned char *pIn = pSrc;
		for ( int j = 0; j < 15; j++ )
		{
			for ( int k = 0; k < 4; k++ )
			{
				int hiNibble = pIn[k] >> 4;
				int loNibble = pIn[k] << 28;
				hiNibble <<= 28;
				float sample0 = hiNibble * shiftMul[k];
				float sample1 = loNibble * shiftMul[k];
				float *p = pOut + k * SAMPLES_PER_BLOCK;
				p[0] = sample0 + k1[k] * p[-2] + k0[k] * p[-1];
				p[1] = sample1 + ( k1[k] * p[-1] + k0[k] * p[0] );
			}
			pOut += 2;
			pIn += 4;
		}
	}
}

int Xas1Dec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	Xas1Dec *pThis = ( Xas1Dec * )pDecoder;
	int skip = 0;
	if ( pThis->mRemainingSamples <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->Reset();
		}
		pThis->mpEncodedSample = ( unsigned char * )pRequestDesc->pSrc;
		int groups = pRequestDesc->decoderSkip / SAMPLES_PER_GROUP;
		pThis->mpEncodedSample += groups * pThis->GetChannels() * BYTES_PER_GROUP;
		skip = pRequestDesc->decoderSkip - groups * SAMPLES_PER_GROUP;
		pThis->mRemainingSamples = pRequestDesc->numSamples - pRequestDesc->decoderSkip;
	}
	unsigned int numChannels = pThis->GetChannels();
	for ( unsigned int channel = 0; channel < numChannels; channel++ )
	{
		float *pDst = pSampleBuffer->LockChannel( channel );
		pThis->DecodeChannel( pThis->mpEncodedSample, pDst );
		pThis->mpEncodedSample += BYTES_PER_GROUP;
		if ( skip > 0 )
		{
			memmove( pDst, pDst + skip, ( SAMPLES_PER_GROUP - skip ) * sizeof( float ) );
		}
	}
	int decoded = SAMPLES_PER_GROUP;
	if ( skip > 0 )
	{
		decoded -= skip;
	}
	pThis->mRemainingSamples -= decoded;
	return decoded;
}

}
}
}
