#include "rw/audio/core/encoders/encxas1.h"
#include <rw/core/stdc/memory.h>
#include <string.h>

namespace rw
{
namespace audio
{
namespace core
{

EncoderDesc Xas1Enc::sEncoderDesc = { GUID, CreateInstance, 0, 0, 0, 1, 0 };

const float Xas1Enc::sFilterPairs[][2] =
{
	{ 0.0f, 0.0f },
	{ -0.9375f, 0.0f },
	{ -1.796875f, 0.8125f },
	{ -1.53125f, 0.859375f }
};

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
	float ratio = ( float )XAS_BLOCKBYTES / XAS_BLOCKSAMPLES;
	pThis->mAverageDataRate = sampleRate * numChannels * ratio;
	pThis->mVbrQuality = 0.0f;
	pThis->mCbrRate = 4000;
	pThis->mResidualSamples = 0;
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
		rw::core::stdc::MemCopy( pHeaderDst, pSrc + i * XAS_MINIBLOCKBYTES, 4 );
	}
	pInPos = pSrc + 4;
	pOutPos = pDst + 16;
	for ( byteIndex = 0; byteIndex < 15; byteIndex++ )
	{
		for ( blockIndex = 0; blockIndex < 4; blockIndex++ )
		{
			pOutPos[blockIndex] = pInPos[blockIndex * XAS_MINIBLOCKBYTES + byteIndex];
		}
		pOutPos += 4;
	}
}

void Xas1Enc::EncodeBlock( float *pSrc, unsigned char *pDst, int numChannels )
{
	float history1;
	float history2;
	float samples[4][30];
	unsigned char blockBytes[XAS_BLOCKBYTES];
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
			pSrcChannel += numChannels;
			for ( j = 0; j < 4; j++ )
			{
				lastSample0 = startSample1;
				lastSample1 = startSample0;
				maxResidual[j] = 0.0f;
				for ( i = 0; i < 30; i++ )
				{
					samples[j][i] = pSrcChannel[i * numChannels + channel] * 32767.0f;
					sample = pSrcChannel[i * numChannels + channel] * 32767.0f;
					sample += lastSample0 * sFilterPairs[j][0] + lastSample1 * sFilterPairs[j][1];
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
			history2 = ( float )startSample0;
			history1 = ( float )startSample1;
			startSample0 |= predictor;
			startSample1 |= shift;
			pBlock[0] = startSample0 & 0xff;
			pBlock[1] = ( startSample0 >> 8 ) & 0xff;
			pBlock[2] = startSample1 & 0xff;
			pBlock[3] = ( startSample1 >> 8 ) & 0xff;
			pBlock += 4;

			for ( i = 0; i < 30; i++ )
			{
				prediction = sFilterPairs[predictor][0] * history1;
				prediction += sFilterPairs[predictor][1] * history2;
				scaled = ( int )( ( 1 << shift ) * ( samples[predictor][i] + prediction ) );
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
				mag = ( float )( nib >> shift ) - ( sFilterPairs[predictor][0] * history1 + sFilterPairs[predictor][1] * history2 );
				history2 = history1;
				history1 = mag;
			}
		}
		CustomInterleaveXAS( blockBytes, pWritePos );
		pWritePos += XAS_BLOCKBYTES;
	}
}

int Xas1Enc::Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	int samplesEncoded = 0;
	*pNumBytes = 0;
	if ( pNumSeekBytes )
	{
		*pNumSeekBytes = 0;
	}
	if ( mResidualSamples )
	{
		int numToCopy = numSamples < XAS_BLOCKSAMPLES - mResidualSamples ? numSamples : XAS_BLOCKSAMPLES - mResidualSamples;
		float *pBuf = &mResidueBuffer[GetChannels() * mResidualSamples];
		memcpy( pBuf, pSrc, GetChannels() * numToCopy * sizeof( float ) );
		pSrc += GetChannels() * numToCopy;
		mResidualSamples += numToCopy;
		numSamples -= numToCopy;
		if ( mResidualSamples == XAS_BLOCKSAMPLES )
		{
			pBuf = mResidueBuffer;
			EncodeBlock( pBuf, pDst, GetChannels() );
			pDst += GetChannels() * XAS_BLOCKBYTES;
			samplesEncoded += XAS_BLOCKSAMPLES;
			*pNumBytes += GetChannels() * XAS_BLOCKBYTES;
			mResidualSamples = 0;
		}
	}
	int numBlocks = numSamples / XAS_BLOCKSAMPLES;
	for ( int i = 0; i < numBlocks; i++ )
	{
		EncodeBlock( pSrc, pDst, GetChannels() );
		pSrc += GetChannels() * XAS_BLOCKSAMPLES;
		pDst += GetChannels() * XAS_BLOCKBYTES;
		samplesEncoded += XAS_BLOCKSAMPLES;
		numSamples -= XAS_BLOCKSAMPLES;
		*pNumBytes += GetChannels() * XAS_BLOCKBYTES;
	}
	if ( numSamples )
	{
		mResidualSamples = numSamples;
		memcpy( mResidueBuffer, pSrc, GetChannels() * mResidualSamples * sizeof( float ) );
		pSrc += GetChannels() * mResidualSamples;
	}
	return samplesEncoded;
}

int Xas1Enc::Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	int numResidueBuffered;
	float *pBuf;
	float *pLast;
	float *pPadding;
	int pos;
	int channel;
	if ( pNumSeekBytes )
	{
		*pNumSeekBytes = 0;
	}
	if ( mResidualSamples > 0 && mResidualSamples < XAS_BLOCKSAMPLES )
	{
		numResidueBuffered = mResidualSamples;
		pBuf = mResidueBuffer;
		pLast = &pBuf[( mResidualSamples - 1 ) * GetChannels()];
		pPadding = pLast + GetChannels();
		for ( pos = mResidualSamples; pos < XAS_BLOCKSAMPLES; pos++ )
		{
			for ( channel = 0; channel < GetChannels(); channel++ )
			{
				*pPadding = pLast[channel];
				pPadding++;
			}
		}
		EncodeBlock( pBuf, pDst, GetChannels() );
		mResidualSamples = 0;
		*pNumBytes = GetChannels() * XAS_BLOCKBYTES;
		return numResidueBuffered;
	}
	*pNumBytes = 0;
	return 0;
}

}
}
}
