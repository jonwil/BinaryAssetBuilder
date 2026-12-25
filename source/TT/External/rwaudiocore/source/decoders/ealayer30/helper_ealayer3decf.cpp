#include "rw/audio/core/private/coda_ealayer30.h"
#include "rw/audio/core/private/helper_lbmpeg_ealayer3.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/util.h"
#include "endian.h"

namespace rw
{
namespace audio
{
namespace core
{

static const int HELPER_MPEG_AUDIO_LAYER_LATENCY[] = { 0, 481, 481, 1105 };

class EaLayer3DecoderInstance
{
public:
	HELPER_CEALayer3 mDecoder;
	int mDecodedCount;
	int mDecodedStart;
	int mLatency;
	bool mReset;
	float *mpRawIntData;
	int mRawSamples;
	int mRawOffset;
	int mRawSamplesConsumed;
};

HELPER_CEALayer3DecF::HELPER_CEALayer3DecF()
{
	MemSet( this, 0, sizeof( *this ) );
	Reset();
	mppResidueArrays = 0;
}

HELPER_CEALayer3DecF::~HELPER_CEALayer3DecF()
{
	if ( mppResidueArrays )
	{
		for ( int i = 0; i < decoderInstanceCount; ++i )
		{
			pDecoderInstanceArray[i].~EaLayer3DecoderInstance();
		}
		if ( mppResidueArrays )
		{
			System::GetInstance()->Free( mppResidueArrays );
		}
	}
}

int HELPER_CEALayer3DecF::Feed( void *pData, int maxSamples, int numChannels )
{
	if ( mMaxSamples >= 0 && mMaxSamples > 0 )
	{
		return -1;
	}
	mInputData = ( unsigned char * )pData;
	mMaxSamples = maxSamples;
	if ( !mppResidueArrays )
	{
		mNumChannels = numChannels;
		if ( mNumChannels % 2 )
		{
			mResidueArrayInstances = mNumChannels + 1;
		}
		else
		{
			mResidueArrayInstances = mNumChannels;
		}
		if ( numChannels == 1 || numChannels == 2 )
		{
			decoderInstanceCount = 1;
		}
		else if ( numChannels % 2 )
		{
			decoderInstanceCount = numChannels / 2 + 1;
		}
		else
		{
			decoderInstanceCount = numChannels / 2;
		}
		unsigned char *pMemory = ( unsigned char * )System::GetInstance()->Alloc(
			mResidueArrayInstances * sizeof( float * ) + mResidueArrayInstances * 3 * EALAYER3_BLOCKSAMPLES * sizeof( float )
			+ decoderInstanceCount * sizeof( EaLayer3DecoderInstance ), "CEALayer3DecF-Arrays", 16 );
		if ( !pMemory )
		{
			return -1;
		}
		mppResidueArrays = ( float ** )pMemory;
		pMemory += mResidueArrayInstances * sizeof( float * );
		for ( int i = 0; i < mResidueArrayInstances; ++i )
		{
			mppResidueArrays[i] = ( float * )pMemory;
			pMemory += 3 * EALAYER3_BLOCKSAMPLES * sizeof( float );
		}
		pDecoderInstanceArray = ( EaLayer3DecoderInstance * )pMemory;
		for ( int j = 0; j < decoderInstanceCount; ++j )
		{
			new ( &pDecoderInstanceArray[j] ) EaLayer3DecoderInstance;
			pDecoderInstanceArray[j].mLatency = HELPER_MPEG_AUDIO_LAYER_LATENCY[3];
			pDecoderInstanceArray[j].mDecodedCount = 0;
			pDecoderInstanceArray[j].mpRawIntData = 0;
			pDecoderInstanceArray[j].mReset = true;
		}
	}
	return 0;
}

int HELPER_CEALayer3DecF::DecodeGranules( float *pLeft, float *pRight, int instance, int granules, int *pNumSamples )
{
	int totalBytes = 0;
	*pNumSamples = 0;
	float *outputs[2];
	outputs[0] = pLeft;
	outputs[1] = pRight;
	int outputOffset = 0;
	while ( granules )
	{
		int raw;
		if ( *mInputData++ == 0 )
		{
			raw = 0;
		}
		else
		{
			raw = 1;
		}
		totalBytes++;
		if ( pDecoderInstanceArray[instance].mReset )
		{
			int result = pDecoderInstanceArray[instance].mDecoder.Open( mInputData, 0 );
			if ( result < 0 )
			{
				mInputData--;
				return -1;
			}
			pDecoderInstanceArray[instance].mReset = false;
		}
		else
		{
			pDecoderInstanceArray[instance].mDecoder.Seek( mInputData );
		}
		int decodeResult = pDecoderInstanceArray[instance].mDecoder.Decode();
		if ( decodeResult < 0 && pDecoderInstanceArray[instance].mDecoder.mpDecodedFrame )
		{
			MemSet( pDecoderInstanceArray[instance].mDecoder.mpDecodedFrame, 0,
				pDecoderInstanceArray[instance].mDecoder.mFrameSamples * pDecoderInstanceArray[instance].mDecoder.mChannels * sizeof( float ) );
		}
		totalBytes += pDecoderInstanceArray[instance].mDecoder.cFrameSize;
		mInputData += pDecoderInstanceArray[instance].mDecoder.cFrameSize;
		pDecoderInstanceArray[instance].mDecodedCount = EALAYER3_BLOCKSAMPLES;
		pDecoderInstanceArray[instance].mDecodedStart = 0;
		if ( raw )
		{
			short *pSamples = ( short * )mInputData;
			ENDIAN::FromBig( pDecoderInstanceArray[instance].mRawSamples, *( int * )pSamples );
			pSamples += 2;
			ENDIAN::FromBig( pDecoderInstanceArray[instance].mRawOffset, *( int * )pSamples );
			pSamples += 2;
			pDecoderInstanceArray[instance].mpRawIntData = ( float * )System::GetInstance()->Alloc(
				pDecoderInstanceArray[instance].mRawSamples *
				pDecoderInstanceArray[instance].mDecoder.mChannels * sizeof( float ),
				"CEALayer3DecF-rawSamples", 16 );
			if ( !pDecoderInstanceArray[instance].mpRawIntData )
			{
				return -1;
			}
			pDecoderInstanceArray[instance].mRawSamplesConsumed = 0;
			float *pOut = pDecoderInstanceArray[instance].mpRawIntData;
			short *pSrc = pSamples;
			short pcmSample;
			for ( int i = 0; i < pDecoderInstanceArray[instance].mRawSamples; ++i )
			{
				ENDIAN::FromBig( pcmSample, *pSrc );
				pSrc++;
				*pOut++ = ( float )pcmSample;
			}
			if ( pDecoderInstanceArray[instance].mDecoder.mChannels > 1 )
			{
				for ( int j = 0; j < pDecoderInstanceArray[instance].mRawSamples; ++j )
				{
					ENDIAN::FromBig( pcmSample, *pSrc );
					pSrc++;
					*pOut++ = ( float )pcmSample;
				}
			}
			int rawBytes = pDecoderInstanceArray[instance].mRawSamples *
				pDecoderInstanceArray[instance].mDecoder.mChannels * sizeof( short ) + 2 * sizeof( unsigned int );
			mInputData += rawBytes;
			totalBytes += rawBytes;
		}
		if ( pDecoderInstanceArray[instance].mLatency > 0 )
		{
			if ( pDecoderInstanceArray[instance].mLatency < pDecoderInstanceArray[instance].mDecodedCount )
			{
				pDecoderInstanceArray[instance].mDecodedStart += pDecoderInstanceArray[instance].mLatency;
				pDecoderInstanceArray[instance].mDecodedCount -= pDecoderInstanceArray[instance].mLatency;
				pDecoderInstanceArray[instance].mLatency = 0;
				*pNumSamples += pDecoderInstanceArray[instance].mDecodedCount;
			}
			else
			{
				pDecoderInstanceArray[instance].mLatency -= pDecoderInstanceArray[instance].mDecodedCount;
				pDecoderInstanceArray[instance].mDecodedCount = 0;
			}
		}
		else
		{
			*pNumSamples += pDecoderInstanceArray[instance].mDecodedCount;
		}
		if ( pDecoderInstanceArray[instance].mDecodedCount > 0 )
		{
			int count;
			if ( pDecoderInstanceArray[instance].mDecodedCount > EALAYER3_BLOCKSAMPLES )
			{
				count = EALAYER3_BLOCKSAMPLES;
			}
			else
			{
				count = pDecoderInstanceArray[instance].mDecodedCount;
			}
			for ( int ch = 0; ch < pDecoderInstanceArray[instance].mDecoder.mChannels; ++ch )
			{
				MemCpy( outputs[ch] + outputOffset,
					pDecoderInstanceArray[instance].mDecoder.mpDecodedFrame +
					( ch * EALAYER3_BLOCKSAMPLES + pDecoderInstanceArray[instance].mDecodedStart ), count * sizeof( float ) );
			}
			if ( pDecoderInstanceArray[instance].mpRawIntData )
			{
				int remaining = pDecoderInstanceArray[instance].mRawSamples - pDecoderInstanceArray[instance].mRawSamplesConsumed;
				int rawCount = count < remaining ? count : remaining;
				float *pRawData = pDecoderInstanceArray[instance].mpRawIntData;
				for ( int ch = 0; ch < pDecoderInstanceArray[instance].mDecoder.mChannels; ++ch )
				{
					MemCpy( outputs[ch] + ( outputOffset + pDecoderInstanceArray[instance].mRawOffset ),
						pRawData + pDecoderInstanceArray[instance].mRawSamplesConsumed, rawCount * sizeof( float ) );
					pRawData += pDecoderInstanceArray[instance].mRawSamples;
				}
				pDecoderInstanceArray[instance].mRawSamplesConsumed += rawCount;
				if ( pDecoderInstanceArray[instance].mRawSamplesConsumed == pDecoderInstanceArray[instance].mRawSamples )
				{
					if ( pDecoderInstanceArray[instance].mpRawIntData )
					{
						System::GetInstance()->Free( pDecoderInstanceArray[instance].mpRawIntData );
						pDecoderInstanceArray[instance].mpRawIntData = 0;
					}
				}
			}
			outputOffset += count;
			pDecoderInstanceArray[instance].mDecodedStart += count;
			pDecoderInstanceArray[instance].mDecodedCount -= count;
		}
		granules--;
	}
	return totalBytes;
}

int HELPER_CEALayer3DecF::Decode( SampleBuffer *pSampleBuffer, int *pNumSamples )
{
	int totalBytes = 0;
	*pNumSamples = 0;
	int headerFound = 0;
	int decoderIndex = 0;
	unsigned char granules = 0;
	unsigned char *pStart = mInputData;
	for ( int i = 0; i < mResidueArrayInstances; i += 2 )
	{
		if ( !headerFound )
		{
			granules = *mInputData++;
			headerFound = 1;
		}
		else
		{
			mInputData++;
		}
		totalBytes++;
		int decoded = DecodeGranules( mppResidueArrays[i], mppResidueArrays[i + 1], decoderIndex, granules, pNumSamples );
		int channels = 2;
		if ( i == GetNumChannels() - 1 )
		{
			channels = 1;
		}
		for ( int j = i; j < i + channels; ++j )
		{
			float *pDest = pSampleBuffer->LockChannel( j );
			MemCpy( pDest, mppResidueArrays[j], *pNumSamples * sizeof( float ) );
		}
		if ( decoded < 0 )
		{
			mInputData = pStart;
			return -1;
		}
		else
		{
			totalBytes += decoded;
			decoderIndex++;
		}
	}
	if ( mMaxSamples < *pNumSamples )
	{
		*pNumSamples = mMaxSamples;
	}
	if ( mMaxSamples >= 0 )
	{
		mMaxSamples -= *pNumSamples;
	}
	return totalBytes;
}

void HELPER_CEALayer3DecF::Reset()
{
	for ( int i = 0; i < decoderInstanceCount; ++i )
	{
		pDecoderInstanceArray[i].mLatency = HELPER_MPEG_AUDIO_LAYER_LATENCY[3];
		pDecoderInstanceArray[i].mDecodedCount = 0;
		pDecoderInstanceArray[i].mReset = true;
	}
	mMaxSamples = 0;
}

int HELPER_CEALayer3DecF::GetNumChannels()
{
	return mNumChannels;
}

}
}
}
