#pragma once

#include "rw/audio/core/decoder.h"
#include "rw/audio/core/decoderregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

class EALayer3Core;

class EaLayer31Dec : public Decoder
{
public:
	static DecoderDesc *GetDecoderDesc();
	static int DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );

private:
	static const unsigned short EALAYER3_BLOCKSAMPLES = 576;
	static DecoderDesc sDecoderDesc;

	static unsigned int GetSize( unsigned int numChannels, unsigned int *pAlignment );
	static bool CreateInstanceEvent( Decoder *pDecoder );
	static void ReleaseEvent( Decoder *pDecoder );
	void Reset();
	int DecodeSpecialBlock( unsigned char *pData, float **ppSamples, EALayer3Core *pCore );
	int DecodeGranule( unsigned char *pData, float **ppSamples, EALayer3Core *pCore,
		int *pSamplesDecoded, int *pSamplesSkipped );

	EALayer3Core *mpLoadedEALayer3Core;
	unsigned char *mpEncodedSample;
	EALayer3Core **mppEaLayer3Core;
	int mRemainingSamples;
	int mTotalChannels;
	int mNumEaLayer3CoreInstances;
	int mLatency;
	bool mNewFeed;
};

}
}
}
