#include "rw/audio/core/private/decpcmfloatnative.h"

namespace rw
{
namespace audio
{
namespace core
{

int PcmFloatNativeDec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	PcmFloatNativeDec *pThis = ( PcmFloatNativeDec * )pDecoder;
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
	float *pChannel = ( float * )pThis->mpSrc;
	for ( unsigned int channel = 0; channel < numChannels; channel++ )
	{
		float *pSrc = pChannel + channel;
		float *pDst = pSampleBuffer->LockChannel( channel );
		for ( int i = 0; i < numSamples; i++ )
		{
			pDst[i] = *pSrc;
			pSrc += numChannels;
		}
	}
	pThis->mpSrc += numChannels * numSamples * sizeof( float );
	pThis->mRemainingSamples -= numSamples;
	return numSamples;
}

}
}
}
