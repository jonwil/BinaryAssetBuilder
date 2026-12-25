#pragma once

#include "rw/audio/core/decoder.h"
#include "rw/audio/core/decoderregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

class EaLayer3Dec : public Decoder
{
public:
	static DecoderDesc *GetDecoderDesc();
	static int DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );

private:
	static const unsigned short EALAYER3_BLOCKSAMPLES = 1152;
	static DecoderDesc sDecoderDesc;
	static unsigned int GetSize( unsigned int numChannels, unsigned int *pAlignment );
	static bool CreateInstanceEvent( Decoder *pDecoder );
	static void ReleaseEvent( Decoder *pDecoder );
	void Reset();

	void *mpHelperDecoder;
	unsigned char *mpEncodedSample;
	int mRemainingSamples;
};

}
}
}
