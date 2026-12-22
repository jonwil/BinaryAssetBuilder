#pragma once

#include "rw/audio/core/decoder.h"
#include "rw/audio/core/decoderregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

class Xas1Dec : public Decoder
{
public:
	static const unsigned int GUID = 'Xas1';
	static DecoderDesc *GetDecoderDesc();
	static int DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );

private:
	static const unsigned char SAMPLES_PER_BLOCK = 32;
	static const unsigned char BYTES_PER_BLOCK = 19;
	static const unsigned char BLOCKS_PER_GROUP = 4;
	static const unsigned char SAMPLES_PER_GROUP = SAMPLES_PER_BLOCK * BLOCKS_PER_GROUP;
	static const unsigned char BYTES_PER_GROUP = BYTES_PER_BLOCK * BLOCKS_PER_GROUP;

	void DecodeChannel( unsigned char *pSrc, float *pDst );
	static unsigned int GetSize( unsigned int numChannels, unsigned int *pAlignment )
	{
		*pAlignment = 16;
		return sizeof( Xas1Dec );
	}

	static bool CreateInstanceEvent( Decoder *pDecoder );

	void Reset()
	{
		mRemainingSamples = 0;
		mpEncodedSample = 0;
	}

	static DecoderDesc sDecoderDesc;
	static const float sFilterPairs[][2];
	static const float sShiftMulLut[];

	unsigned char *mpEncodedSample;
	int mRemainingSamples;
};

}
}
}
