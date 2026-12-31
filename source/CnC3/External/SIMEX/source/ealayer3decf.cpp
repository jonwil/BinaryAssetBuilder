#include <string.h>

#include "coda.h"

namespace SIMEX
{

static const int MPEG_AUDIO_LAYER_LATENCY[] = { 0, 481, 481, 1105 };

void *CEALayer3DecF::operator new( unsigned int size )
{
	return CODANew( size );
}

void CEALayer3DecF::operator delete( void *p )
{
	CODADelete( p );
}

int CEALayer3DecF::Feed( void *data, int size, int samples )
{
	if ( mMaxSamples >= 0 )
	{
		if ( mMaxSamples > 0 )
			return -1;
	}
	else if ( mInputSize > 0 )
		return -1;
	if ( size < 10 )
		return -2;
	mInputData = (unsigned char *)data;
	mInputSize = size;
	mMaxSamples = samples;
	mDecodedCount = 0;
	return 0;
}

int CEALayer3DecF::Decode( float *dest[], int samples )
{
	int compressedSize, status;
	float *destBuf;
	int k;
	short rawframes, offset;
	unsigned char *saved;
	int decoded;

	if ( mMaxSamples >= 0 )
	{
		if ( !mMaxSamples )
			return 0;
		if ( samples > mMaxSamples )
			samples = mMaxSamples;
	}

	decoded = 0;
	while ( samples > 0 )
	{
		if ( !mDecodedCount )
		{
			if ( mInputSize < 2 )
				return decoded;
			if ( mReset )
			{
				mDecoder.Open( mInputData + 1, 0 );
				mLatency = MPEG_AUDIO_LAYER_LATENCY[3];
				mReset = false;
			}
			else
				mDecoder.Seek( mInputData + 1 );
			status = mDecoder.Decode();
			if ( status < 0 && mDecoder.mpDecodedFrame )
				memset( mDecoder.mpDecodedFrame, 0, mDecoder.mFrameSize );
			compressedSize = mDecoder.cFrameSize;
			if ( compressedSize < 0 || compressedSize >= mInputSize || !mDecoder.mChannels )
				return -1;
			mInputData += compressedSize + 1;
			mInputSize -= compressedSize + 1;
			mDecodedCount = mDecoder.mFrameSize / ( sizeof( float ) * mDecoder.mChannels );
			mDecodedStart = 0;
			if ( mInputSize > 0 && *mInputData == 0xee )
			{
				if ( mInputSize < 5 )
					return -1;
				saved = mInputData;
				ENDIAN::FromBig( offset, mInputData + 1 );
				mInputData += 2;
				ENDIAN::FromBig( rawframes, mInputData + 1 );
				mInputData += 2;
				if ( offset < 0 || offset > mDecodedCount || rawframes < 0 || rawframes > offset ||
					 5 + rawframes * 2 * mDecoder.mChannels > mInputSize )
					return -1;
				destBuf = mDecoder.mpDecodedFrame + ( mDecodedCount - offset );
				if ( mDecoder.mChannels == 2 )
				{
					short value;
					for ( k = 0; k < rawframes; ++k )
					{
						ENDIAN::FromBig( value, mInputData + 1 );
						destBuf[0] = (float)value;
						ENDIAN::FromBig( value, mInputData + 3 );
						destBuf[576] = (float)value;
						mInputData += 4;
						++destBuf;
					}
				}
				else
				{
					short value;
					for ( k = 0; k < rawframes; ++k )
					{
						ENDIAN::FromBig( value, mInputData + 1 );
						mInputData += 2;
						*destBuf++ = (float)value;
					}
				}
				mInputData = saved;
				mInputData = mInputData + mDecoder.mChannels * ( rawframes * 2 ) + 5;
				mInputSize -= 5 + mDecoder.mChannels * ( rawframes * 2 );
			}
		}
		if ( mLatency > 0 )
		{
			if ( mLatency < mDecodedCount )
			{
				mDecodedStart += mLatency;
				mDecodedCount -= mLatency;
				mLatency = 0;
			}
			else
			{
				mLatency -= mDecodedCount;
				mDecodedCount = 0;
			}
		}
		if ( mDecodedCount > 0 )
		{
			int copy = mDecodedCount > samples ? samples : mDecodedCount;
			for ( int ch = 0; ch < mDecoder.mChannels; ++ch )
			{
				Coda::gpMemCpy( &dest[ch][decoded], mDecoder.mpDecodedFrame + ( ch * 576 + mDecodedStart ), copy * sizeof( float ) );
			}
			mDecodedStart += copy;
			mDecodedCount -= copy;
			if ( mMaxSamples >= 0 )
				mMaxSamples -= copy;
			decoded += copy;
			samples -= copy;
		}
	}
	return decoded;
}

void CEALayer3DecF::Reset()
{
	mInputSize = 0;
	mMaxSamples = 0;
	mDecodedCount = 0;
	mReset = true;
}

int CEALayer3DecF::GetNumChannels()
{
	return mDecoder.mChannels;
}
}
