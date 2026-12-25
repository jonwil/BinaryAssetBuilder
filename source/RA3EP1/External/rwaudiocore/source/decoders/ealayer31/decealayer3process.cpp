#include "ealayer32block.h"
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

void EaLayer3DecBase::Reset()
{
	mLatency = MPEG_AUDIO_LAYER_LATENCY[3];
	mSkipSamples = 0;
}

void EaLayer3DecBase::SkipBlocks()
{
	if ( mSkipSamples <= 0 )
	{
		return;
	}
	if ( mNewFeed && mSkipSamples < 2 * EALAYER3_BLOCKSAMPLES - MPEG_AUDIO_LAYER_LATENCY[3] && mVersion != USE_EALAYER32PCM )
	{
		mLatency -= EALAYER3_BLOCKSAMPLES;
	}
	else
	{
		mLatency = 0;
	}

	int samplesSkipped = 0;
	int blocksToSkip;
	if ( mNewFeed && mVersion != USE_EALAYER32PCM )
	{
		blocksToSkip = ( mSkipSamples + MPEG_AUDIO_LAYER_LATENCY[3] ) / EALAYER3_BLOCKSAMPLES;
		if ( blocksToSkip > 1 )
		{
			samplesSkipped = blocksToSkip * EALAYER3_BLOCKSAMPLES - MPEG_AUDIO_LAYER_LATENCY[3];
		}
	}
	else
	{
		blocksToSkip = mSkipSamples / EALAYER3_BLOCKSAMPLES;
		samplesSkipped = blocksToSkip * EALAYER3_BLOCKSAMPLES;
	}
	mSkipSamples -= samplesSkipped;

	const int BLOCKS_PER_GROUP = 10;
	int coarseBlocks = ( blocksToSkip - 1 ) / BLOCKS_PER_GROUP;
	if ( mVersion == USE_EALAYER31 )
	{
		coarseBlocks = blocksToSkip;
	}
	short *pBlockGroupLength = ( short * )GetDecodingRequestDesc()->pSeekData;
	int blockOffset = 0;
	for ( int i = 0; i < coarseBlocks; ++i )
	{
		short blockGroupLength = 0;
		ENDIAN::FromBig( blockGroupLength, *pBlockGroupLength );
		pBlockGroupLength++;
		blockOffset += blockGroupLength;
	}
	int fineBlocks = blocksToSkip - coarseBlocks * BLOCKS_PER_GROUP;
	if ( fineBlocks > 0 )
	{
		unsigned char *pCurrentBlock = mpEncodedSample + blockOffset;
		for ( int blockSet = fineBlocks; blockSet; --blockSet )
		{
			for ( int pairIndex = 0; pairIndex < mNumEaLayer3CoreInstances; ++pairIndex )
			{
				int blockSize = EaLayer32Block::ReadBlockSize( pCurrentBlock );
				pCurrentBlock += blockSize;
				blockOffset += blockSize;
			}
		}
	}
	mpEncodedSample += blockOffset;
}

void EaLayer3DecBase::DecodePcm( float **ppSamples, void *pData, unsigned int numChannels, unsigned int numSamples )
{
	if ( numChannels == 2 )
	{
		short *pSrc = ( short * )pData;
		float *pLeft = ppSamples[0];
		float *pRight = ppSamples[1];
		unsigned int alignedSamples = numSamples & ~3;
		for ( unsigned int groups = alignedSamples / 4; groups; --groups )
		{
			short left0;
			ENDIAN::FromBig( left0, pSrc );
			short left1;
			ENDIAN::FromBig( left1, pSrc + 2 );
			short left2;
			ENDIAN::FromBig( left2, pSrc + 4 );
			short left3;
			ENDIAN::FromBig( left3, pSrc + 6 );
			short right0;
			ENDIAN::FromBig( right0, pSrc + 1 );
			short right1;
			ENDIAN::FromBig( right1, pSrc + 3 );
			short right2;
			ENDIAN::FromBig( right2, pSrc + 5 );
			short right3;
			ENDIAN::FromBig( right3, pSrc + 7 );
			pLeft[0] = ( float )left0;
			pLeft[1] = ( float )left1;
			pLeft[2] = ( float )left2;
			pLeft[3] = ( float )left3;
			pRight[0] = ( float )right0;
			pRight[1] = ( float )right1;
			pRight[2] = ( float )right2;
			pRight[3] = ( float )right3;
			pLeft += 4;
			pRight += 4;
			pSrc += 8;
		}
		for ( unsigned int left = numSamples - alignedSamples; left; --left )
		{
			short left0;
			ENDIAN::FromBig( left0, pSrc );
			short right0;
			ENDIAN::FromBig( right0, pSrc + 1 );
			*pLeft++ = ( float )left0;
			*pRight++ = ( float )right0;
			pSrc += 2;
		}
	}
	else
	{
		short *pSrc = ( short * )pData;
		float *pMono = ppSamples[0];
		unsigned int alignedSamples = numSamples & ~3;
		for ( unsigned int groups = alignedSamples / 4; groups; --groups )
		{
			short mono0;
			ENDIAN::FromBig( mono0, pSrc );
			short mono1;
			ENDIAN::FromBig( mono1, pSrc + 1 );
			short mono2;
			ENDIAN::FromBig( mono2, pSrc + 2 );
			short mono3;
			ENDIAN::FromBig( mono3, pSrc + 3 );
			pMono[0] = ( float )mono0;
			pMono[1] = ( float )mono1;
			pMono[2] = ( float )mono2;
			pMono[3] = ( float )mono3;
			pMono += 4;
			pSrc += 4;
		}
		for ( unsigned int left = numSamples - alignedSamples; left; --left )
		{
			short mono0;
			ENDIAN::FromBig( mono0, pSrc );
			*pMono++ = ( float )mono0;
			pSrc += 1;
		}
	}
}


int EaLayer3DecBase::DecodeSpecialBlock( unsigned char *pData, float **ppSamples, EALayer3Core *pCore )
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

int EaLayer3DecBase::DecodeGranule( unsigned char *pData, float **ppSamples, EALayer3Core *pCore,
	int *pSamplesDecoded, int *pSamplesSkipped, int *pSeekSamples, int numChannels )
{
	EaLayer32Block block;
	int bytesConsumed;
	int specialBlock = 0;
	unsigned char *pGranule;
	if ( mVersion == USE_EALAYER31 )
	{
		if ( *pData == 0xee )
		{
			specialBlock = 1;
		}
		bytesConsumed = 1;
		pGranule = pData + 1;
	}
	else
	{
		bytesConsumed = block.Read( pData );
		pGranule = block.GetGranuleOffset() ? pData + block.GetGranuleOffset() : 0;
	}
	if ( pGranule )
	{
		if ( mNewFeed )
		{
			pCore->Open( pGranule, 0 );
		}
		else
		{
			pCore->Seek( pGranule );
		}
		if ( pCore->Decode( ppSamples ) < 0 )
		{
			for ( int channel = 0; channel < numChannels; ++channel )
			{
				MemSet( ppSamples[channel], 0, pCore->mFrameSamples * sizeof( float ) );
			}
		}
	}

	int skipSamples = 0;
	int muteSamples = 0;
	if ( mVersion == USE_EALAYER31 )
	{
		*pSamplesDecoded = EALAYER3_BLOCKSAMPLES;
		*pSamplesSkipped = 0;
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
	}
	else
	{
		*pSamplesDecoded = block.GetUsableSamples();
		switch ( block.GetBlockOffsetMode() )
		{
		case BLOCKOFFSETMODE_IGNORE:
			skipSamples = block.GetOffsetSamples();
			break;
		case BLOCKOFFSETMODE_MUTE:
			muteSamples = block.GetOffsetSamples();
			break;
		}
	}
	if ( mSkipSamples > 0 )
	{
		if ( mSkipSamples < *pSamplesDecoded )
		{
			*pSeekSamples = mSkipSamples;
			*pSamplesDecoded -= mSkipSamples;
			skipSamples += mSkipSamples;
		}
		else
		{
			*pSeekSamples = *pSamplesDecoded;
			*pSamplesDecoded = 0;
		}
	}

	float *pcm[2];
	if ( mVersion == USE_EALAYER31 )
	{
		bytesConsumed += pCore->cFrameSize;
		if ( specialBlock )
		{
			for ( int channel = 0; channel < numChannels; ++channel )
			{
				pcm[channel] = ppSamples[channel] + *pSamplesSkipped;
			}
			bytesConsumed += DecodeSpecialBlock( pData + bytesConsumed, pcm, pCore );
		}
	}
	else if ( block.GetPcmSamples() > 0 )
	{
		unsigned char *pPcm = pData + block.GetPcmDataOffset();
		for ( int channel = 0; channel < numChannels; ++channel )
		{
			pcm[channel] = ppSamples[channel] + block.GetOffsetSamples();
		}
		DecodePcm( pcm, pPcm, numChannels, block.GetPcmSamples() );
	}
	if ( *pSamplesDecoded > 0 && skipSamples > 0 )
	{
		for ( int channel = 0; channel < numChannels; ++channel )
		{
			memmove( ppSamples[channel], ppSamples[channel] + skipSamples, *pSamplesDecoded * sizeof( float ) );
		}
	}
	int samplesToMute = muteSamples - skipSamples;
	if ( samplesToMute > 0 )
	{
		for ( int channel = 0; channel < numChannels; ++channel )
		{
			memset( ppSamples[channel], 0, samplesToMute * sizeof( float ) );
		}
	}
	return bytesConsumed;
}

int EaLayer3DecBase::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	EaLayer3DecBase *pThis = ( EaLayer3DecBase * )pDecoder;
	if ( pThis->mRemainingSamples <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->mNewFeed = true;
			pThis->Reset();
		}
		pThis->mpEncodedSample = ( unsigned char * )pRequestDesc->pSrc;
		pThis->mSkipSamples = pRequestDesc->decoderSkip;
		pThis->mRemainingSamples = pRequestDesc->numSamples - pThis->mSkipSamples;
		if ( pThis->mSkipSamples > 0 )
		{
			pThis->SkipBlocks();
		}
	}
	int skippedSamples = 0;
	int seekSamples = 0;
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
			int readSize = pThis->DecodeGranule( pData, samples, pThis->mpLoadedEALayer3Core, &samplesDecoded, &skippedSamples, &seekSamples, numChannels );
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
		if ( pThis->mSkipSamples > 0 )
		{
			pThis->mSkipSamples -= seekSamples;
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
