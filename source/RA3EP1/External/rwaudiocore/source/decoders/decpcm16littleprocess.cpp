#include "rw/audio/core/decoders/decpcm16little.h"

namespace rw
{
namespace audio
{
namespace core
{

int Pcm16LittleDec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	Pcm16LittleDec *pThis = ( Pcm16LittleDec * )pDecoder;
	if ( pThis->mRemainingSamples <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->Reset();
		}
		pThis->mpSrc = ( unsigned int )pRequestDesc->pSrc;
		pThis->mRemainingSamples = pRequestDesc->numSamples;
	}
	unsigned int numChannels = pThis->GetChannels();
	short *pChannel = ( short * )pThis->mpSrc;
	for ( unsigned int channel = 0; channel < numChannels; channel++ )
	{
		short *pSrc = pChannel + channel;
		float *pDst = pSampleBuffer->LockChannel( channel );
		for ( int i = 0; i < numSamples; i++ )
		{
			pDst[i] = *pSrc * ( 1.0f / 32767.0f );
			pSrc += numChannels;
		}
	}
	pThis->mpSrc += numChannels * numSamples * sizeof( short );
	pThis->mRemainingSamples -= numSamples;
	return numSamples;
}

}
}
}
