#pragma once

#include "rw/audio/core/decoder.h"

namespace rw
{
namespace audio
{
namespace core
{

class SampleBuffer;

class DecoderExtended
{
public:
	Decoder::RequestHandle Feed( void *pSrc, int numSamples, Decoder::FeedType feedType );
	int Decode( float *ppDst[], int numSamples );
	int Decode( float *pDst, int numSamples );
	int Decode( short *pDst, int numSamples );
	int Decode( short *ppDst[], int numSamples );
	void Release();

private:
	friend class DecoderRegistry;

	~DecoderExtended() {}

	void SetDecoder( Decoder *pDecoder )
	{
		mpDecoder = pDecoder;
	}

	Decoder *GetDecoder()
	{
		return mpDecoder;
	}

	static DecoderExtended *CreateInstance( System *pSystem, unsigned int numChannels );
	static void TranslateF32ToS16( void *pSrc, void *pDst, int numSamples );

	Decoder *mpDecoder;
	SampleBuffer *mpSampleBuffer;
	void *mpSampleBufferStorage;
};

}
}
}
