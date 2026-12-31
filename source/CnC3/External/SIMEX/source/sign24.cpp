#include "coda.h"

namespace SIMEX
{

void *CSign24IntDecS16::operator new( unsigned int size )
{
	return CODANew( size );
}

void CSign24IntDecS16::operator delete( void *p )
{
	CODADelete( p );
}

CSign24IntDecS16::CSign24IntDecS16()
{
	mRemainingSamples = 0;
	mSampleDataSize = 0;
	mChannels = 1;
}

int CSign24IntDecS16::Feed( void *data, int size, int samples )
{
	if ( !data )
		return -1;
	if ( mRemainingSamples )
		return -1;
	else
		mRemainingSamples = samples;
	mSampleDataSize = size;
	mpSrc = (unsigned char *)data;
	return 0;
}

int CSign24IntDecS16::Decode( short *dest[], int samples )
{
	if ( !mRemainingSamples )
		return 0;
	int i;
	int samplesToDecode = samples < mRemainingSamples ? samples : mRemainingSamples;
	short channel = 0;
	for ( i = 0; i < samplesToDecode; ++i )
	{
		for ( channel = 0; channel < mChannels; ++channel )
		{
			mpDst = &dest[channel][i];
			*mpDst = (short)( ( mpSrc[2] << 8 ) | mpSrc[1] );
			mpSrc += 3;
		}
	}
	mRemainingSamples -= samplesToDecode;
	return samplesToDecode;
}

int CSign24IntDecS16::GetState()
{
	return mChannels;
}

void CSign24IntDecS16::SetState( short *state )
{
	mChannels = *state;
}

void *CSign24bIntDecS16::operator new( unsigned int size )
{
	return CODANew( size );
}

void CSign24bIntDecS16::operator delete( void *p )
{
	CODADelete( p );
}

CSign24bIntDecS16::CSign24bIntDecS16()
{
	mRemainingSamples = 0;
	mSampleDataSize = 0;
	mChannels = 1;
}

int CSign24bIntDecS16::Feed( void *data, int size, int samples )
{
	if ( !data )
		return -1;
	if ( mRemainingSamples )
		return -1;
	else
		mRemainingSamples = samples;
	mSampleDataSize = size;
	mpSrc = (unsigned char *)data;
	return 0;
}

int CSign24bIntDecS16::Decode( short *dest[], int samples )
{
	if ( !mRemainingSamples )
		return 0;
	int i;
	int samplesToDecode = samples < mRemainingSamples ? samples : mRemainingSamples;
	short channel = 0;
	for ( i = 0; i < samplesToDecode; ++i )
	{
		for ( channel = 0; channel < mChannels; ++channel )
		{
			mpDst = &dest[channel][i];
			*mpDst = (short)( ( mpSrc[0] << 8 ) | mpSrc[1] );
			mpSrc += 3;
		}
	}
	mRemainingSamples -= samplesToDecode;
	return samplesToDecode;
}

int CSign24bIntDecS16::GetState()
{
	return mChannels;
}

void CSign24bIntDecS16::SetState( short *state )
{
	mChannels = *state;
}

}
