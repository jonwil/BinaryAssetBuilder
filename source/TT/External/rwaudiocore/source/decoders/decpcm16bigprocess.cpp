#include <endian.h>
#include "rw/audio/core/detectcpu.h"
#include "rw/audio/core/decoders/decpcm16big.h"

namespace rw
{
namespace audio
{
namespace core
{

void DecodePCM( int startSample, int numSamples, short *pSrc, float *pDst, int numChannels )
{
	for ( int i = startSample; i < numSamples; i++ )
	{
		short sample;
		ENDIAN::FromBig( sample, *pSrc );
		pDst[i] = sample * ( 1.0f / 32768.0f );
		pSrc += numChannels;
	}
}

void DecodePCMSSE( int numSamples, short *pSrc, float *pDst, int numChannels )
{
	__declspec( align( 16 ) ) static const float scale[4] =
	{
		1.0f / 32768.0f, 1.0f / 32768.0f, 1.0f / 32768.0f, 1.0f / 32768.0f
	};
	__declspec( align( 16 ) ) int samples[4];
	int remaining = numSamples;
	int stride = numChannels * sizeof( short );
	__asm
	{
		mov esi, remaining
		mov edi, pDst
		lea ecx, samples
		mov edx, pSrc
		cmp esi, 7
		jle Done
		movaps xmm7, scale
	DecodeBlock:
		mov esi, stride
		mov ax, [edx]
		add edx, esi
		bswap eax
		mov [ecx], eax
		mov ax, [edx]
		add edx, esi
		bswap eax
		mov [ecx + 4], eax
		movq mm0, [ecx]
		mov ax, [edx]
		add edx, esi
		bswap eax
		mov [ecx], eax
		psrad mm0, 16
		mov ax, [edx]
		add edx, esi
		bswap eax
		mov [ecx + 4], eax
		cvtpi2ps xmm0, mm0
		movq mm1, [ecx]
		mov ax, [edx]
		add edx, esi
		bswap eax
		mov [ecx], eax
		psrad mm1, 16
		mov ax, [edx]
		add edx, esi
		bswap eax
		mov [ecx + 4], eax
		cvtpi2ps xmm1, mm1
		movq mm2, [ecx]
		mov ax, [edx]
		bswap eax
		add edx, esi
		mov [ecx], eax
		psrad mm2, 16
		mov ax, [edx]
		add edx, esi
		bswap eax
		mov [ecx + 4], eax
		mov esi, remaining
		cvtpi2ps xmm2, mm2
		movq mm3, [ecx]
		psrad mm3, 16
		sub esi, 8
		shufps xmm0, xmm1, 44h
		cvtpi2ps xmm3, mm3
		mulps xmm0, xmm7
		shufps xmm2, xmm3, 44h
		movaps [edi], xmm0
		mulps xmm2, xmm7
		mov remaining, esi
		movaps [edi + 16], xmm2
		add edi, 32
		cmp esi, 8
		jge DecodeBlock
	Done:
		emms
	}
	int startSample = numSamples - remaining;
	pSrc += startSample * numChannels;
	DecodePCM( startSample, numSamples, pSrc, pDst, numChannels );
}

int Pcm16BigDec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	Pcm16BigDec *pThis = ( Pcm16BigDec * )pDecoder;
	unsigned int numChannels = pThis->GetChannels();
	if ( pThis->mRemainingSamples <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->Reset();
		}
		pThis->mpSrc = ( unsigned int )pRequestDesc->pSrc;
		pThis->mRemainingSamples = pRequestDesc->numSamples;
		if ( pRequestDesc->decoderSkip )
		{
			pThis->mRemainingSamples -= pRequestDesc->decoderSkip;
			pThis->mpSrc += pRequestDesc->decoderSkip * numChannels * sizeof( short );
		}
	}
	short *pChannel = ( short * )pThis->mpSrc;
	for ( unsigned int channel = 0; channel < numChannels; channel++ )
	{
		short *pSrc = pChannel + channel;
		float *pDst = pSampleBuffer->LockChannel( channel );
		if ( staticDetectCPU.hasSSE )
		{
			DecodePCMSSE( numSamples, pSrc, pDst, pThis->GetChannels() );
		}
		else
		{
			DecodePCM( 0, numSamples, pSrc, pDst, pThis->GetChannels() );
		}
	}
	pThis->mRemainingSamples -= numSamples;
	pThis->mpSrc += numChannels * numSamples * sizeof( short );
	return numSamples;
}

}
}
}
