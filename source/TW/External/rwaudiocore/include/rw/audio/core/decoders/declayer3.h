#pragma once

#include "rw/audio/core/decoder.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/private/mpeg.h"

namespace rw
{
namespace audio
{
namespace core
{

class Bit_Reserve
{
public:
	Bit_Reserve() { reset(); }

	void reset();
	unsigned int hsstell() const;
	unsigned int hgetbits( unsigned int numBits );
	unsigned int hget1bit();
	void hputbuf( int value );
	void rewindNbits( int numBits );
	void rewindNbytes( int numBytes );

private:
	static const unsigned int BUFFER_SIZE = 2048;
	unsigned int mInPtr;
	unsigned int mOutPtr;
	unsigned int mCached;
	unsigned int mCacheData;
	unsigned char mBuffer[BUFFER_SIZE];
};

class Layer3Dec : public Decoder, private CMpegLayer3Base
{
public:
	Layer3Dec( int numChannels );
	virtual ~Layer3Dec() {}
	int Open( void *pData, int size );
	static DecoderDesc *GetDecoderDesc();
	static int DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );

private:
	static const unsigned short LAYER3_BLOCKSAMPLES = 1152;
	static DecoderDesc sDecoderDesc;

	static unsigned int GetSize( unsigned int numChannels, unsigned int *pAlignment );
	static bool CreateInstanceEvent( Decoder *pDecoder );
	static void ReleaseEvent( Decoder *pDecoder );

	int Decode( float *pOutput );
	int OpenLayer();
	bool GetSideInfo();
	void GetScaleFactors( unsigned int ch, unsigned int gr );
	void GetLsfScaleData( int ch, int gr, unsigned char scaleData[] );
	void GetLsfScaleFactors( int ch, int gr );
	void DecodeHuffman( int ch, int gr, float xr[], int part2Start );

	__declspec( align( 16 ) ) float mFrameBuf[2 * LAYER3_BLOCKSAMPLES];
	Bit_Reserve br;
	unsigned char *mpEncodedSample;
	int mRemainingSamples;
	unsigned char mReset;
};

}
}
}
