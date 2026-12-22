#include "rw/audio/core/xas1enc.h"
#include <rw/core/stdc/memory.h>
#include <string.h>

namespace rw
{
namespace audio
{
namespace core
{

EncoderDesc Xas1Enc::sEncoderDesc = { 'Xas1', CreateInstance, 0 };

const float Xas1Enc::sFilterPairs[][2] =
{
	{ 0.0f, 0.0f },
	{ -0.9375f, 0.0f },
	{ -1.796875f, 0.8125f },
	{ -1.53125f, 0.859375f }
};

const float kSamplesPerBlock = 128.0f;
const float kBytesPerBlock = 76.0f;

EncoderDesc *Xas1Enc::GetEncoderDesc()
{
	return &sEncoderDesc;
}

Encoder *Xas1Enc::CreateInstance( int numChannels, int sampleRate, System *pSystem )
{
	Xas1Enc *pThis;
	pSystem->New( &pThis, 0, 16 );
	if ( !pThis )
	{
		goto Error;
	}
	float ratio = kBytesPerBlock / kSamplesPerBlock;
	pThis->mAverageDataRate = sampleRate * numChannels * ratio;
	pThis->mVbrQuality = 0.0f;
	pThis->mCbrRate = 4000;
	pThis->mNumBufferedSamples = 0;
	return pThis;

Error:
	return 0;
}

void Xas1Enc::CustomInterleaveXAS( unsigned char *pSrc, unsigned char *pDst )
{
	int i;
	int byteIndex;
	int blockIndex;
	unsigned char *pHeaderDst;
	unsigned char *pInPos;
	unsigned char *pOutPos;
	for ( i = 0; i < 4; i++ )
	{
		pHeaderDst = pDst + i * 4;
		rw::core::stdc::MemCopy( pHeaderDst, pSrc + i * SUBBLOCK_BYTES, 4 );
	}
	pInPos = pSrc + 4;
	pOutPos = pDst + 16;
	for ( byteIndex = 0; byteIndex < 15; byteIndex++ )
	{
		for ( blockIndex = 0; blockIndex < 4; blockIndex++ )
		{
			pOutPos[blockIndex] = pInPos[blockIndex * SUBBLOCK_BYTES + byteIndex];
		}
		pOutPos += 4;
	}
}

void Xas1Enc::EncodeBlock( float *pSrc, unsigned char *pDst, int numChannels )
{
	float error1;
	float error2;
	float diff;
	float residual[4][30];
	unsigned char blockBytes[BLOCK_BYTES];
	float sample;
	int nib;
	int scaled;
	float maxResidual[4];
	float minimum;
	float mag;
	int predictor;
	unsigned char *pWritePos;
	float *pSrcChannel;
	float prediction;
	int startSample0;
	int startSample1;
	int lastSample0;
	int lastSample1;
	int shift;
	int j;
	int i;

	predictor = 0;
	pWritePos = pDst;
	for ( int channel = 0; channel < numChannels; channel++ )
	{
		unsigned char *pBlock = blockBytes;
		pSrcChannel = pSrc;
		for ( int subblock = 0; subblock < 4; subblock++ )
		{
			minimum = 1e9f;
			startSample0 = ( int )( pSrcChannel[channel] * 32767.0f + 8.0f ) & ~0xf;
			pSrcChannel += numChannels;
			startSample1 = ( int )( pSrcChannel[channel] * 32767.0f + 8.0f ) & ~0xf;
			if ( startSample0 > 0x7ff0 )
			{
				startSample0 = 0x7ff0;
			}
			if ( startSample1 > 0x7ff0 )
			{
				startSample1 = 0x7ff0;
			}
			error2 = 0.0f;
			error1 = 0.0f;
			pSrcChannel += numChannels;
			for ( j = 0; j < 4; j++ )
			{
				lastSample0 = startSample1;
				lastSample1 = startSample0;
				maxResidual[j] = 0.0f;
				for ( i = 0; i < 30; i++ )
				{
					sample = pSrcChannel[i * numChannels + channel] * 32767.0f;
					sample += lastSample0 * sFilterPairs[j][0] + lastSample1 * sFilterPairs[j][1];
					residual[j][i] = sample;
					mag = sample > 0.0f ? sample : -sample;
					if ( mag > maxResidual[j] )
					{
						maxResidual[j] = mag;
					}
					lastSample1 = lastSample0;
					lastSample0 = ( int )( pSrcChannel[i * numChannels + channel] * 32767.0f );
				}
				if ( minimum > maxResidual[j] )
				{
					minimum = maxResidual[j];
					predictor = j;
				}
				if ( j == 0 && maxResidual[0] <= 7.0 )
				{
					predictor = 0;
					break;
				}
			}
			pSrcChannel += numChannels * 30;

			scaled = ( int )maxResidual[predictor];
			if ( scaled > 32767 )
			{
				scaled = 32767;
			}
			if ( scaled < -32768 )
			{
				scaled = -32768;
			}
			i = 0x4000;
			for ( shift = 0; shift < 12; shift++, i >>= 1 )
			{
				if ( ( scaled + ( i >> 3 ) ) & i )
				{
					break;
				}
			}
			startSample0 |= predictor;
			startSample1 |= shift;
			pBlock[0] = startSample0 & 0xff;
			pBlock[1] = ( startSample0 >> 8 ) & 0xff;
			pBlock[2] = startSample1 & 0xff;
			pBlock[3] = ( startSample1 >> 8 ) & 0xff;
			pBlock += 4;

			for ( i = 0; i < 30; i++ )
			{
				prediction = residual[predictor][i] + sFilterPairs[predictor][0] * error1 + sFilterPairs[predictor][1] * error2;
				scaled = ( int )( ( 1 << shift ) * prediction );
				nib = ( scaled + 0x800 ) & ~0xfff;
				if ( nib > 32767 )
				{
					nib = 32767;
				}
				if ( nib < -32768 )
				{
					nib = -32768;
				}
				if ( i & 1 )
				{
					*pBlock |= ( nib >> 12 ) & 0xf;
					pBlock++;
				}
				else
				{
					*pBlock = ( nib >> 8 ) & 0xf0;
				}
				mag = ( float )( nib >> shift );
				diff = mag - prediction;
				error2 = error1;
				error1 = diff;
			}
		}
		CustomInterleaveXAS( blockBytes, pWritePos );
		pWritePos += BLOCK_BYTES;
	}
}

int Xas1Enc::Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes )
{
	int samplesEncoded = 0;
	*pNumBytes = 0;
	if ( mNumBufferedSamples )
	{
		int numToCopy = numSamples < BLOCK_SAMPLES - mNumBufferedSamples ? numSamples : BLOCK_SAMPLES - mNumBufferedSamples;
		float *pBuf = &mBuffer[GetChannels() * mNumBufferedSamples];
		memcpy( pBuf, pSrc, GetChannels() * numToCopy * sizeof( float ) );
		pSrc += GetChannels() * numToCopy;
		mNumBufferedSamples += numToCopy;
		numSamples -= numToCopy;
		if ( mNumBufferedSamples == BLOCK_SAMPLES )
		{
			pBuf = mBuffer;
			EncodeBlock( pBuf, pDst, GetChannels() );
			pDst += GetChannels() * BLOCK_BYTES;
			samplesEncoded += BLOCK_SAMPLES;
			*pNumBytes += GetChannels() * BLOCK_BYTES;
			mNumBufferedSamples = 0;
		}
	}
	int numBlocks = numSamples / BLOCK_SAMPLES;
	for ( int i = 0; i < numBlocks; i++ )
	{
		EncodeBlock( pSrc, pDst, GetChannels() );
		pSrc += GetChannels() * BLOCK_SAMPLES;
		pDst += GetChannels() * BLOCK_BYTES;
		samplesEncoded += BLOCK_SAMPLES;
		numSamples -= BLOCK_SAMPLES;
		*pNumBytes += GetChannels() * BLOCK_BYTES;
	}
	if ( numSamples )
	{
		mNumBufferedSamples = numSamples;
		memcpy( mBuffer, pSrc, GetChannels() * mNumBufferedSamples * sizeof( float ) );
		pSrc += GetChannels() * mNumBufferedSamples;
	}
	return samplesEncoded;
}

int Xas1Enc::Flush( unsigned char *pDst, int *pNumBytes )
{
	int numBuffered;
	float *pBuf;
	float *pLast;
	float *pPadding;
	int pos;
	int channel;
	if ( mNumBufferedSamples > 0 && mNumBufferedSamples < BLOCK_SAMPLES )
	{
		numBuffered = mNumBufferedSamples;
		pBuf = mBuffer;
		pLast = &pBuf[( mNumBufferedSamples - 1 ) * GetChannels()];
		pPadding = pLast + GetChannels();
		for ( pos = mNumBufferedSamples; pos < BLOCK_SAMPLES; pos++ )
		{
			for ( channel = 0; channel < GetChannels(); channel++ )
			{
				*pPadding = pLast[channel];
				pPadding++;
			}
		}
		EncodeBlock( pBuf, pDst, GetChannels() );
		mNumBufferedSamples = 0;
		*pNumBytes = GetChannels() * BLOCK_BYTES;
		return numBuffered;
	}
	*pNumBytes = 0;
	return 0;
}

}
}
}
