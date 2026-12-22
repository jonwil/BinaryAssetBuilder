#pragma once

#include "rw/audio/core/private/mpeg.h"

namespace rw
{
namespace audio
{
namespace core
{

static const int MPEG_AUDIO_LAYER_LATENCY[] = { 0, 481, 481, 1105 };

class System;

class EALayer3Core : public CMpegLayer3Base
{
public:
	EALayer3Core( int numChannels );
	virtual ~EALayer3Core();
	int ProcessEALayer3Header( unsigned int header );
	int Open( void *pData, int size );
	int Decode( float **ppSamples );

	void SetSystem( System *pSystem )
	{
		mpSystemUseGetSystemAccessor = pSystem;
	}

protected:
	short GetBitsSafely( int numBits );
	unsigned int GetBitPos();
	void RewindBits( int numBits );
	bool GetSideInfo( unsigned int gr );
	void GetScaleFactors( int ch, int gr );
	void GetLsfScaleData( int ch, int gr, unsigned char scaleData[] );
	void GetLsfScaleFactors( int ch, int gr );
	void DecodeHuffman( int ch, int gr, float xr[], int part2Start );

private:
	System *mpSystemUseGetSystemAccessor;
};

}
}
}
