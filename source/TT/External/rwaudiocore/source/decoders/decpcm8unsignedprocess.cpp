#include "rw/audio/core/decoders/decpcm8unsigned.h"

namespace rw
{
namespace audio
{
namespace core
{

int Pcm8UnsignedDec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	Pcm8UnsignedDec *pThis = ( Pcm8UnsignedDec * )pDecoder;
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
	unsigned char *pChannel = ( unsigned char * )pThis->mpSrc;
	for ( unsigned int channel = 0; channel < numChannels; channel++ )
	{
		unsigned char *pSrc = pChannel + channel;
		float *pDst = pSampleBuffer->LockChannel( channel );
		// SDK bug: the input advances by one sample even for interleaved channels.
		for ( unsigned int i = 0; i < numSamples; i++ )
		{
			pDst[i] = ( *pSrc - 128 ) * ( 1.0f / 128.0f );
			pSrc += 1;
		}
	}
	pThis->mpSrc += numChannels * numSamples;
	pThis->mRemainingSamples -= numSamples;
	return numSamples;
}

}
}
}
