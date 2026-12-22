#include "rw/audio/core/scalesamples.h"
#include "rw/audio/core/detectcpu.h"

namespace rw
{
namespace audio
{
namespace core
{

void ScaleSamples( float *pSamples, float scale, int numSamples )
{
	if ( numSamples > 0 )
	{
		if ( !( ( unsigned int )pSamples & 0xf ) && !( numSamples & 0xf ) )
		{
			if ( staticDetectCPU.hasSSE )
			{
				float *pEnd = pSamples + numSamples;
				__asm
				{
					mov		esi, pSamples
					mov		edx, pEnd
					movss	xmm7, scale
					movlhps	xmm7, xmm7
					shufps	xmm7, xmm7, 8
				scaleLoop:
					movaps	xmm0, [esi]
					movaps	xmm1, [esi + 16]
					mulps	xmm0, xmm7
					mulps	xmm1, xmm7
					movaps	[esi], xmm0
					movaps	[esi + 16], xmm1
					movaps	xmm2, [esi + 32]
					movaps	xmm3, [esi + 48]
					mulps	xmm2, xmm7
					mulps	xmm3, xmm7
					movaps	[esi + 32], xmm2
					movaps	[esi + 48], xmm3
					add		esi, 64
					cmp		esi, edx
					jne		scaleLoop
				}
			}
			else
			{
				float *pCur = pSamples;
				float *pEnd = pCur + numSamples;
				while ( pCur < pEnd )
				{
					pCur[0] *= scale;
					pCur[1] *= scale;
					pCur[2] *= scale;
					pCur[3] *= scale;
					pCur += 4;
				}
			}
		}
		else
		{
			float *pCur = pSamples;
			float *pEnd = pCur + numSamples;
			while ( pCur < pEnd )
			{
				*pCur *= scale;
				pCur++;
			}
		}
	}
}

}
}
}
