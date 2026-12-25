#include "rw/audio/core/decoder.h"

namespace rw
{
namespace audio
{
namespace core
{

Decoder::RequestHandle Decoder::Feed( void *pSrc, int numSamples, FeedType feedType, int decoderSkip, void *pSeekData, int seekDataVersion )
{
	RequestDesc *pRequestDesc = GetRequestDesc( mFeedSlot );
	if ( pRequestDesc->numSamples )
	{
		return 0;
	}
	RequestHandle requestHandle = mFeedSlot;
	pRequestDesc->pSrc = pSrc;
	pRequestDesc->pSeekData = pSeekData;
	pRequestDesc->decoderSkip = decoderSkip;
	pRequestDesc->numSamples = numSamples;
	pRequestDesc->seekDataVersion = ( unsigned char )seekDataVersion;
	pRequestDesc->feedType = ( unsigned char )feedType;
	FeedEvent( requestHandle );
	if ( mFeedSlot == mDecodeSlot )
	{
		mDecodeSlotSamplesDecoded = pRequestDesc->decoderSkip;
	}
	AdvanceSlot( &mFeedSlot );
	return requestHandle;
}

void Decoder::AdvanceDecodeState( int numSamples )
{
	RequestDesc *pRequestDesc = GetRequestDesc( mDecodeSlot );
	mDecodeSlotSamplesDecoded += numSamples;
	if ( mDecodeSlotSamplesDecoded == pRequestDesc->numSamples )
	{
		pRequestDesc->numSamples = 0;
		mDecodeSlotSamplesDecoded = AdvanceSlot( &mDecodeSlot )->decoderSkip;
	}
}

int Decoder::Decode( SampleBuffer *pSampleBuffer, int numSamples )
{
	int numSamplesDecoded = 0;
	if ( mIsBlockBased )
	{
		SampleBuffer *pBlockBuffer = GetSampleBuffer();
		if ( mDecodedSamplesAvailable > 0 )
		{
			int samplesToCopy = mDecodedSamplesAvailable < numSamples - numSamplesDecoded ? mDecodedSamplesAvailable : numSamples - numSamplesDecoded;
			for ( unsigned int i = 0; i < mNumChannels; i++ )
			{
				float *pSrcChannel = pBlockBuffer->LockChannel( i );
				float *pDstChannel = pSampleBuffer->LockChannel( i );
				MemCpy( pDstChannel + numSamplesDecoded, pSrcChannel + ( pBlockBuffer->mNumSamples - mDecodedSamplesAvailable ), samplesToCopy * sizeof( float ) );
			}
			mDecodedSamplesAvailable -= samplesToCopy;
			numSamplesDecoded += samplesToCopy;
			AdvanceDecodeState( samplesToCopy );
		}
		while ( numSamplesDecoded < numSamples )
		{
			RequestDesc *pRequestDesc = GetRequestDesc( mDecodeSlot );
			if ( !pRequestDesc->numSamples )
			{
				goto Done;
			}
			int numSamplesReturned = mpDecodeEvent( this, pBlockBuffer, numSamples - numSamplesDecoded );
			int numSamplesLeft = pRequestDesc->numSamples - mDecodeSlotSamplesDecoded;
			mDecodedSamplesAvailable = ( unsigned short )( numSamplesReturned < numSamplesLeft ? numSamplesReturned : numSamplesLeft );
			pBlockBuffer->SetNumSamples( mDecodedSamplesAvailable );
			int samplesToCopy = mDecodedSamplesAvailable < numSamples - numSamplesDecoded ? mDecodedSamplesAvailable : numSamples - numSamplesDecoded;
			for ( unsigned int i = 0; i < mNumChannels; i++ )
			{
				float *pSrcChannel = pBlockBuffer->LockChannel( i );
				float *pDstChannel = pSampleBuffer->LockChannel( i );
				MemCpy( pDstChannel + numSamplesDecoded, pSrcChannel, samplesToCopy * sizeof( float ) );
			}
			mDecodedSamplesAvailable -= samplesToCopy;
			numSamplesDecoded += samplesToCopy;
			AdvanceDecodeState( samplesToCopy );
		}
	}
	else
	{
		while ( numSamplesDecoded < numSamples )
		{
			RequestDesc *pRequestDesc = GetRequestDesc( mDecodeSlot );
			if ( !pRequestDesc->numSamples )
			{
				goto Done;
			}
			int numSamplesToDecode = numSamples - numSamplesDecoded < pRequestDesc->numSamples - mDecodeSlotSamplesDecoded ? numSamples - numSamplesDecoded : pRequestDesc->numSamples - mDecodeSlotSamplesDecoded;
			mpDecodeEvent( this, pSampleBuffer, numSamplesToDecode );
			numSamplesDecoded += numSamplesToDecode;
			AdvanceDecodeState( numSamplesToDecode );
		}
	}

Done:
	return numSamplesDecoded;
}

}
}
}
