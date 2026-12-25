#include <stddef.h>

#include "coda.h"

namespace SIMEX
{

static short mStepSizes[89] =
{
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
	34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
	157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
	598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707,
	1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
	5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635,
	13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

static char mIndexDeltas[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

void *CXboxADPCMDecS16::operator new( unsigned int size )
{
	return CODANew( size );
}

void CXboxADPCMDecS16::operator delete( void *p )
{
	CODADelete( p );
}

CXboxADPCMDecS16::CXboxADPCMDecS16()
{
	mBlockSamples = 0;
	mEncodedBlockBytes = 0;
	mEncodedBytes = 0;
}

int CXboxADPCMDecS16::Decode( short *dest[], int samples )
{
	int decoded = 0;
	int tocopy;
	unsigned char *block;
	if ( mBlockSamples )
	{
		tocopy = mBlockSamples < samples ? mBlockSamples : samples;
		Coda::gpMemCpy( dest[0] + decoded, &mDecodedBlock[64 - mBlockSamples], tocopy * sizeof( short ) );
		decoded += tocopy;
		mBlockSamples -= tocopy;
		samples -= tocopy;
	}
	while ( samples >= 64 )
	{
		block = GetEncodedBlock();
		if ( !block )
			return decoded;
		DecodeBlock( block, dest[0] + decoded );
		samples -= 64;
		decoded += 64;
	}
	if ( samples > 0 )
	{
		block = GetEncodedBlock();
		if ( !block )
			return decoded;
		DecodeBlock( block, mDecodedBlock );
		Coda::gpMemCpy( dest[0] + decoded, mDecodedBlock, samples * sizeof( short ) );
		decoded += samples;
		mBlockSamples = 64 - samples;
	}
	return decoded;
}

int CXboxADPCMDecS16::Feed( void *data, int size )
{
	if ( mEncodedBytes )
		return -1;
	mpEncodedSamples = (unsigned char *)data;
	mEncodedBytes = size;
	if ( mEncodedBlockBytes )
	{
		if ( mEncodedBlockBytes == 36 )
			return -1;
		int bytes = 36 - mEncodedBlockBytes < mEncodedBytes ? 36 - mEncodedBlockBytes : mEncodedBytes;
		Coda::gpMemCpy( mEncodedBlock + mEncodedBlockBytes, mpEncodedSamples, bytes );
		mEncodedBlockBytes += bytes;
		mpEncodedSamples += bytes;
		mEncodedBytes -= bytes;
	}
	return 0;
}

unsigned char *CXboxADPCMDecS16::GetEncodedBlock()
{
	if ( !mEncodedBlockBytes )
	{
		if ( mEncodedBytes >= 36 )
		{
			mpEncodedSamples += 36;
			mEncodedBytes -= 36;
			return mpEncodedSamples - 36;
		}
		else
		{
			if ( mEncodedBytes )
			{
				// SDK bug: The partial block is copied without setting mEncodedBlockBytes.
				Coda::gpMemCpy( mEncodedBlock, mpEncodedSamples, mEncodedBytes );
				mEncodedBytes = 0;
			}
			return NULL;
		}
	}
	if ( mEncodedBytes )
	{
		int bytes = 36 - mEncodedBlockBytes < mEncodedBytes ? 36 - mEncodedBlockBytes : mEncodedBytes;
		Coda::gpMemCpy( mEncodedBlock + mEncodedBlockBytes, mpEncodedSamples, bytes );
		mEncodedBlockBytes += bytes;
		mpEncodedSamples += bytes;
		mEncodedBytes -= bytes;
		if ( mEncodedBlockBytes == 36 )
		{
			mEncodedBlockBytes = 0;
			return mEncodedBlock;
		}
	}
	return NULL;
}

void CXboxADPCMDecS16::DecodeBlock( unsigned char *data, short *dest )
{
	int i, code;
	int pred, step;
	mPredSample = *(short *)data;
	mStepIndex = *( (short *)data + 1 );
	dest[0] = (short)mPredSample;
	data += 4;
	for ( i = 1; i < 64; ++i )
	{
		if ( i & 1 )
			code = *data & 15;
		else
			code = *data++ >> 4;
		dest[i] = (short)DecodeSample( code );
	}
}

int CXboxADPCMDecS16::DecodeSample( int code )
{
	int pred, step;
	mPredSample += DecodeDelta( code );
	if ( mPredSample < -32768 )
		mPredSample = -32768;
	else if ( mPredSample > 32767 )
		mPredSample = 32767;
	mStepIndex += mIndexDeltas[code & 7];
	if ( mStepIndex < 0 )
		mStepIndex = 0;
	else if ( mStepIndex > 88 )
		mStepIndex = 88;
	return mPredSample;
}

int CXboxADPCMDecS16::DecodeDelta( int code )
{
	int delta = 0;
	int step = mStepSizes[mStepIndex];
	if ( code & 4 )
		delta = step;
	step >>= 1;
	if ( code & 2 )
		delta += step;
	step >>= 1;
	if ( code & 1 )
		delta += step;
	step >>= 1;
	delta += step;
	if ( code & 8 )
		delta = -delta;
	return delta;
}

}
