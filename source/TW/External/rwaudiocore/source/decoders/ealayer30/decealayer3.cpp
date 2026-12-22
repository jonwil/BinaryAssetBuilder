#include "rw/audio/core/decoders/decealayer3.h"
#include "rw/audio/core/private/coda_ealayer30.h"
#include "rw/audio/core/scalesamples.h"
#include "rw/audio/core/private/pbase.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc EaLayer3Dec::sDecoderDesc = { GetSize, CreateInstanceEvent, ReleaseEvent, DecodeEvent, 0, 'EL30', EALAYER3_BLOCKSAMPLES };

DecoderDesc *EaLayer3Dec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

unsigned int EaLayer3Dec::GetSize( unsigned int numChannels, unsigned int *pAlignment )
{
	unsigned int size = sizeof( EaLayer3Dec );
	LinearAllocAddSize( &size, sizeof( HELPER_CEALayer3DecF ), 8 );
	*pAlignment = 16;
	return size;
}

bool EaLayer3Dec::CreateInstanceEvent( Decoder *pDecoder )
{
	EaLayer3Dec *pThis = ( EaLayer3Dec * )pDecoder;
	pThis->mRemainingSamples = 0;
	pThis->mpEncodedSample = 0;
	void *pMemory = pThis + 1;
	LinearAlloc( &pThis->mpHelperDecoder, &pMemory, sizeof( HELPER_CEALayer3DecF ), 8 );
	pThis->mpHelperDecoder = new ( pThis->mpHelperDecoder ) HELPER_CEALayer3DecF;
	return true;
}

void EaLayer3Dec::ReleaseEvent( Decoder *pDecoder )
{
	EaLayer3Dec *pThis = ( EaLayer3Dec * )pDecoder;
	HELPER_CEALayer3DecF *pHelperDecoder = ( HELPER_CEALayer3DecF * )pThis->mpHelperDecoder;
	pHelperDecoder->~HELPER_CEALayer3DecF();
}

void EaLayer3Dec::Reset()
{
	mRemainingSamples = 0;
	mpEncodedSample = 0;
	HELPER_CEALayer3DecF *pHelperDecoder = ( HELPER_CEALayer3DecF * )mpHelperDecoder;
	pHelperDecoder->Reset();
}

int EaLayer3Dec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	EaLayer3Dec *pThis = ( EaLayer3Dec * )pDecoder;
	if ( pThis->mRemainingSamples <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->Reset();
		}
		pThis->mpEncodedSample = ( unsigned char * )pRequestDesc->pSrc;
		pThis->mRemainingSamples = pRequestDesc->numSamples;
		HELPER_CEALayer3DecF *pHelperDecoder = ( HELPER_CEALayer3DecF * )pThis->mpHelperDecoder;
		pHelperDecoder->Feed( pThis->mpEncodedSample, pThis->mRemainingSamples, pThis->GetChannels() );
	}

	HELPER_CEALayer3DecF *pHelperDecoder = ( HELPER_CEALayer3DecF * )pThis->mpHelperDecoder;
	int samplesDecoded = 0;
	while ( samplesDecoded <= 0 )
	{
		int bytesRead = pHelperDecoder->Decode( pSampleBuffer, &samplesDecoded );
		for ( unsigned int channel = 0; channel < pThis->GetChannels(); channel++ )
		{
			float *pSamples = pSampleBuffer->LockChannel( channel );
			ScaleSamples( pSamples, 1.0f / 32768.0f, samplesDecoded );
		}
		pThis->mpEncodedSample += bytesRead;
	}
	pThis->mRemainingSamples -= samplesDecoded;
	return samplesDecoded;
}

}
}
}
