#include <endian.h>
#include <string.h>

#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/private/ealayer3core.h"
#include "rw/audio/core/scalesamples.h"

namespace rw
{
namespace audio
{
namespace core
{

void EaLayer31Dec::Reset()
{
	mLatency = MPEG_AUDIO_LAYER_LATENCY[3];
}

int EaLayer31Dec::DecodeSpecialBlock( unsigned char *pData, float **ppSamples, EALayer3Core *pCore )
{
	unsigned int *header = ( unsigned int * )pData;
	unsigned int pcmOffset, sampleCount;
	ENDIAN::FromBig( sampleCount, header );
	++header;
	ENDIAN::FromBig( pcmOffset, header );
	++header;
	short *pPcm = ( short * )header;
	short sampleData;
	for ( int channel = 0; channel < pCore->mChannels; ++channel )
	{
		for ( int i = 0; i < ( int )sampleCount; ++i )
		{
			ENDIAN::FromBig( sampleData, pPcm );
			++pPcm;
			ppSamples[channel][i + pcmOffset] = ( float )sampleData;
		}
	}
	int bytesConsumed = 8 + pCore->mChannels * sampleCount * sizeof( short );
	return bytesConsumed;
}

int EaLayer31Dec::DecodeGranule( unsigned char *pData, float **ppSamples, EALayer3Core *pCore,
	int *pSamplesDecoded, int *pSamplesSkipped )
{
	int bytesConsumed = 0;
	int specialBlock;
	if ( *pData++ == 0 )
	{
		specialBlock = 0;
	}
	else
	{
		specialBlock = 1;
	}
	++bytesConsumed;
	if ( mNewFeed )
	{
		pCore->Open( pData, 0 );
	}
	else
	{
		pCore->Seek( pData );
	}
	int decodeStatus = pCore->Decode( ppSamples );
	if ( decodeStatus < 0 )
	{
		for ( int channel = 0; channel < pCore->mChannels; ++channel )
		{
			MemSet( ppSamples[channel], 0, pCore->mFrameSamples * sizeof( float ) );
		}
	}
	bytesConsumed += pCore->cFrameSize;
	pData += pCore->cFrameSize;

	*pSamplesDecoded = EALAYER3_BLOCKSAMPLES;
	*pSamplesSkipped = 0;
	int skipSamples = 0;
	if ( mLatency > 0 )
	{
		if ( mLatency < *pSamplesDecoded )
		{
			*pSamplesSkipped = mLatency;
			*pSamplesDecoded -= mLatency;
			skipSamples += mLatency;
		}
		else
		{
			*pSamplesSkipped = *pSamplesDecoded;
			*pSamplesDecoded = 0;
		}
	}
	if ( *pSamplesDecoded > 0 )
	{
		int samplesToMove;
		if ( *pSamplesDecoded > EALAYER3_BLOCKSAMPLES )
		{
			samplesToMove = EALAYER3_BLOCKSAMPLES;
		}
		else
		{
			samplesToMove = *pSamplesDecoded;
		}
		if ( skipSamples > 0 )
		{
			for ( int channel = 0; channel < pCore->mChannels; ++channel )
			{
				memmove( ppSamples[channel], ppSamples[channel] + skipSamples, samplesToMove * sizeof( float ) );
			}
		}
		if ( specialBlock )
		{
			int blockSize = DecodeSpecialBlock( pData, ppSamples, pCore );
			bytesConsumed += blockSize;
		}
	}
	return bytesConsumed;
}

int EaLayer31Dec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	EaLayer31Dec *pThis = ( EaLayer31Dec * )pDecoder;
	if ( pThis->mRemainingSamples <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->mNewFeed = true;
			pThis->Reset();
		}
		pThis->mpEncodedSample = ( unsigned char * )pRequestDesc->pSrc;
		pThis->mRemainingSamples = pRequestDesc->numSamples;
	}
	int skippedSamples = 0;
	int samplesDecoded = 0;
	while ( samplesDecoded <= 0 )
	{
		unsigned char *pStart = pThis->mpEncodedSample;
		for ( int i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i )
		{
			pThis->mpLoadedEALayer3Core = pThis->mppEaLayer3Core[i];
			unsigned char *pData = pThis->mpEncodedSample;
			int numChannels;
			if ( i == pThis->mTotalChannels / 2 )
			{
				numChannels = 1;
			}
			else
			{
				numChannels = 2;
			}
			float *samples[2];
			for ( int channel = 2 * i; channel < 2 * i + numChannels; ++channel )
			{
				samples[channel - 2 * i] = pSampleBuffer->LockChannel( channel );
			}
			int readSize = pThis->DecodeGranule( pData, samples, pThis->mpLoadedEALayer3Core, &samplesDecoded, &skippedSamples );
			for ( int channel = 2 * i; channel < 2 * i + numChannels; ++channel )
			{
			}
			if ( readSize < 0 )
			{
				for ( unsigned int channel = 0; channel < pThis->GetChannels(); ++channel )
				{
					float *pSamples = pSampleBuffer->LockChannel( channel );
					MemSet( pSamples, 0, EALAYER3_BLOCKSAMPLES * sizeof( float ) );
				}
				pThis->mpEncodedSample = pStart;
				return -1;
			}
			else
			{
				pThis->mpEncodedSample += readSize;
			}
		}
		if ( pThis->mNewFeed )
		{
			pThis->mNewFeed = false;
		}
		if ( pThis->mLatency > 0 )
		{
			pThis->mLatency -= skippedSamples;
		}
		for ( unsigned int channel = 0; channel < pThis->GetChannels(); ++channel )
		{
			float *pSamples = pSampleBuffer->LockChannel( channel );
			ScaleSamples( pSamples, 1.0f / 32768.0f, samplesDecoded );
		}
	}
	if ( pThis->mRemainingSamples < samplesDecoded )
	{
		samplesDecoded = pThis->mRemainingSamples;
	}
	if ( pThis->mRemainingSamples >= 0 )
	{
		pThis->mRemainingSamples -= samplesDecoded;
	}
	return samplesDecoded;
}

}
}
}
