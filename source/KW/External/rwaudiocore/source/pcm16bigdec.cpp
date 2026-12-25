#include <endian.h>

#include "rw/audio/core/pcm16bigdec.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Pcm16BigDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, 'P6B0', 0 };

DecoderDesc *Pcm16BigDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Pcm16BigDec::CreateInstanceEvent( Decoder *pDecoder )
{
	Pcm16BigDec *pThis = ( Pcm16BigDec * )pDecoder;
	pThis->Reset();
	return true;
}

void Pcm16BigDec::Reset()
{
	mpSrc = 0;
	mSamplesRemaining = 0;
}

int Pcm16BigDec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	Pcm16BigDec *pThis = ( Pcm16BigDec * )pDecoder;
	if ( pThis->mSamplesRemaining <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->Reset();
		}
		pThis->mpSrc = ( short * )pRequestDesc->pSrc;
		pThis->mSamplesRemaining = pRequestDesc->numSamples;
	}
	for ( unsigned int channel = 0; channel < pThis->GetChannels(); channel++ )
	{
		short *pSrc = pThis->mpSrc + channel;
		float *pDst = pSampleBuffer->LockChannel( channel );
		for ( int i = 0; i < numSamples; i++ )
		{
			short sample;
			ENDIAN::FromBig( sample, *pSrc );
			pDst[i] = sample * ( 1.0f / 32768.0f );
			pSrc += pThis->GetChannels();
		}
	}
	pThis->mpSrc += pThis->GetChannels() * numSamples;
	pThis->mSamplesRemaining -= numSamples;
	return numSamples;
}

}
}
}
