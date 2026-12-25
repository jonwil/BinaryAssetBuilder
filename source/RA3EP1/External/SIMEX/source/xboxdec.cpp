#include <stddef.h>

#include "coda.h"

namespace SIMEX
{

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

}
