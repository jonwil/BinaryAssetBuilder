#include "coda.h"

namespace SIMEX
{

void *CGCADPCMDec::operator new( unsigned int size )
{
	return CODANew( size );
}

void CGCADPCMDec::operator delete( void *p )
{
	CODADelete( p );
}

CGCADPCMDec::CGCADPCMDec()
{
	mRemainingSamples = 0;
	mSampleDataSize = 0;
	mResidual = 0;
	mSample0 = 0;
	mSample1 = 0;
	mIgnoreSamples = 0;
	mSamplesDecoded = 0;
	mMustSetState = 0;
}

int CGCADPCMDec::Feed( void *data, int size, int samples )
{
	if ( !data )
		return -1;
	if ( mRemainingSamples )
		return -1;
	else
		mRemainingSamples = samples;
	mSampleDataSize = size;
	mpSrc = (unsigned char *)data;
	mSamplesDecoded = 0;
	return 0;
}

void CGCADPCMDec::decodega( int samples )
{
	short *pDest = mpDst;
	short unpacked[14];
	short level, i, index, copy;
	short *pOut;
	int accum, k, j;

	while ( samples > 0 )
	{
		if ( mSamplesDecoded >= 14 )
			mSamplesDecoded %= 14;
		if ( mIgnoreSamples > 0 )
		{
			pDest = mGaBlock;
			if ( mIgnoreSamples > 14 )
			{
				k = 14;
				mIgnoreSamples -= 14;
			}
			else
				k = mIgnoreSamples;
		}
		else
			k = 14 - mSamplesDecoded;

		pOut = mGaBlock;
		if ( ( !mIgnoreSamples && k < 14 ) || mMustSetState )
		{
			pOut[0] = mLoopSample0;
			pOut[1] = mLoopSample1;
			level = 1 << ( mLoopAdpcm & 15 );
			index = mLoopAdpcm >> 4;
			if ( mMustSetState )
			{
				mMustSetState = 0;
				++mpSrc;
			}
		}
		else
		{
			pOut[0] = mSample0;
			pOut[1] = mSample1;
			level = 1 << ( *mpSrc & 15 );
			index = *mpSrc++ >> 4;
		}
		pOut += 2;
		for ( i = 0; i < k; i += 2 )
		{
			unpacked[i] = *mpSrc >> 4;
			unpacked[i + 1] = *mpSrc++ & 15;
		}
		for ( i = 0; i < k; ++i )
		{
			if ( unpacked[i] >= 8 )
				unpacked[i] -= 16;
		}
		for ( i = 0; i < k; ++i )
		{
			accum = ( unpacked[i] * level ) << 11;
			for ( j = 0; j < 2; ++j )
				accum += *( pOut - ( j + 1 ) ) * mCoeftable[2 * index + j];
			accum += 1024;
			accum >>= 11;
			if ( accum > 32767 )
				accum = 32767;
			else if ( accum < -32768 )
				accum = -32768;
			*pOut++ = (short)accum;
		}
		pOut = mGaBlock + 2;
		if ( samples >= k )
			copy = (short)k;
		else
			copy = (short)samples;
		for ( i = 0; i < copy; ++i )
		{
			*pDest++ = *pOut++;
			++mSamplesDecoded;
		}
		if ( samples < k )
		{
			mResidual = k - samples;
			mpResidue = pOut;
		}
		mSample0 = mGaBlock[k];
		mSample1 = mGaBlock[k + 1];
		samples -= k;
	}
}

int CGCADPCMDec::Decode( short *dest[], int samples )
{
	int decoded = 0;
	int i, tocopy;
	if ( !mRemainingSamples )
		return 0;
	if ( mIgnoreSamples > 0 )
	{
		// SDK bug: decodega reduces mIgnoreSamples when skipping more than one block.
		decodega( mIgnoreSamples );
		mRemainingSamples -= mIgnoreSamples;
		mIgnoreSamples = 0;
	}
	if ( !mRemainingSamples )
		return 0;
	mpDst = dest[0];
	int remaining = samples < mRemainingSamples ? samples : mRemainingSamples;
	if ( mResidual )
	{
		if ( mResidual <= remaining )
			tocopy = mResidual;
		else
			tocopy = remaining;
		for ( i = 0; i < tocopy; ++i )
		{
			*mpDst = *mpResidue;
			++mpDst;
			++mpResidue;
		}
		mRemainingSamples -= tocopy;
		mResidual -= tocopy;
		remaining -= tocopy;
		decoded += tocopy;
		mSamplesDecoded += tocopy;
	}
	decodega( remaining );
	mRemainingSamples -= remaining;
	decoded += remaining;
	if ( mRemainingSamples <= 0 )
		mResidual = 0;
	return decoded;
}

void CGCADPCMDec::SetState( unsigned char *state, int skip )
{
	short *history = (short *)state;
	mLoopSample1 = *history++;
	mLoopSample0 = *history;
	mLoopAdpcm = state[4];
	mIgnoreSamples = skip;
	if ( !mIgnoreSamples )
		mMustSetState = 1;
}

void CGCADPCMDec::SetTable( short *table )
{
	for ( int i = 0; i < 16; ++i )
		mCoeftable[i] = table[i];
}

}
