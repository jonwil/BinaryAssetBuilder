#pragma once

#include "rw/audio/core/decoder.h"
#include "rw/audio/core/decoderregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

class Pcm8UnsignedDec : public Decoder
{
public:
	static const unsigned int GUID = 'P8U0';
	static DecoderDesc *GetDecoderDesc();
	static int DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );

private:
	static unsigned int GetSize( unsigned int numChannels, unsigned int *pAlignment )
	{
		*pAlignment = 16;
		return sizeof( Pcm8UnsignedDec );
	}

	static bool CreateInstanceEvent( Decoder *pDecoder );
	void Reset()
	{
		mpSrc = 0;
		mRemainingSamples = 0;
	}

	static DecoderDesc sDecoderDesc;

	unsigned int mpSrc;
	int mRemainingSamples;
};

}
}
}
