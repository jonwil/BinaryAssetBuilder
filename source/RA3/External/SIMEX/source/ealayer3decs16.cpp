#include <rw/audio/core/ftoi.h>
#include "coda.h"

namespace SIMEX
{

void *CEALayer3DecS16::operator new( unsigned int size )
{
	return CODANew( size );
}

void CEALayer3DecS16::operator delete( void *p )
{
	CODADelete( p );
}

int CEALayer3DecS16::Feed( void *data, int size, int samples )
{
	return mDecF.Feed( data, size, samples );
}

int CEALayer3DecS16::Decode( short *dest[], int samples )
{
	const int blockSize = 512;
	float buffer[2][blockSize];
	float *src[2];
	int total = 0;
	short *dst[2];

	src[0] = buffer[0];
	src[1] = buffer[1];
	dst[0] = dest[0];
	dst[1] = dest[1];
	while ( samples > 0 )
	{
		int count = samples > blockSize ? blockSize : samples;
		int decoded = mDecF.Decode( src, count );
		if ( decoded > 0 )
		{
			for ( int ch = 0; ch < mDecF.GetNumChannels(); ++ch )
			{
				for ( int i = 0; i < decoded; ++i )
				{
					if ( src[ch][i] > 32767.0f )
						dst[ch][i] = 32767;
					else if ( src[ch][i] < -32768.0f )
						dst[ch][i] = -32768;
					else
						dst[ch][i] = (short)rw::audio::core::FToI::Fast( src[ch][i] );
				}
				dst[ch] += decoded;
			}
		}
		if ( decoded < 0 )
			return decoded;
		total += decoded;
		if ( decoded < count )
			break;
		samples -= decoded;
	}
	return total;
}

void CEALayer3DecS16::Reset()
{
	mDecF.Reset();
}
}
