#pragma once

#include "rw/audio/core/decoder.h"
#include "rw/audio/core/decoderregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

class Pcm16BigDec : public Decoder
{
public:
	static DecoderDesc *GetDecoderDesc();
	static int DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );

private:
	static unsigned int GetSize( unsigned int numChannels, unsigned int *pAlignment )
	{
		*pAlignment = 16;
		return sizeof( Pcm16BigDec );
	}

	static bool CreateInstanceEvent( Decoder *pDecoder );
	void Reset();

	static DecoderDesc sDecoderDesc;

	short *mpSrc;
	int mSamplesRemaining;
};

}
}
}
