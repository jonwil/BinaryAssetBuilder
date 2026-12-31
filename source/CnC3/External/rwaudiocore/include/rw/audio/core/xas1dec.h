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
	static DecoderDesc *GetDecoderDesc();
	static int DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );

private:
	static unsigned int GetSize( unsigned int numChannels, unsigned int *pAlignment )
	{
		*pAlignment = 16;
		return sizeof( Xas1Dec );
	}

	static bool CreateInstanceEvent( Decoder *pDecoder );

	void Reset()
	{
		mSamplesRemaining = 0;
		mpSrc = 0;
	}

	static DecoderDesc sDecoderDesc;
	static const float sFilterPairs[][2];
	static const float sShiftMulLut[];

	unsigned char *mpSrc;
	int mSamplesRemaining;
};

}
}
}
