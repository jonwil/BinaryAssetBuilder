#include "rw/audio/core/decoders/decpcm24little.h"

namespace rw
{
namespace audio
{
namespace core
{

int Pcm24LittleDec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	Pcm24LittleDec *pThis = ( Pcm24LittleDec * )pDecoder;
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
		unsigned char *pSrc = pChannel + channel * 3;
		float *pDst = pSampleBuffer->LockChannel( channel );
		// SDK bug: the input advances by one sample even for interleaved channels.
		for ( unsigned int i = 0; i < numSamples; i++ )
		{
			pDst[i] = ( ( ( ( pSrc[2] << 8 ) | pSrc[1] ) << 8 | pSrc[0] ) << 8 ) * ( 1.0f / 2147483648.0f );
			pSrc += 3;
		}
	}
	pThis->mpSrc += numChannels * numSamples * 3;
	pThis->mRemainingSamples -= numSamples;
	return numSamples;
}

}
}
}
