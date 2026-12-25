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

class EaLayer3DecBase : public Decoder
{
protected:
	static int DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );

	static const unsigned short EALAYER3_BLOCKSAMPLES = 576;
	static const char USE_EALAYER31 = 0;
	static const char USE_EALAYER32PCM = 1;
	static const char USE_EALAYER32SPIKE = 2;

	static unsigned int GetSize( unsigned int numChannels, unsigned int *pAlignment );
	static bool CreateInstance( Decoder *pDecoder, char version );
	static void ReleaseEvent( Decoder *pDecoder );

private:
	void Reset();
	void SkipBlocks();
	void DecodePcm( float **ppSamples, void *pData, unsigned int numChannels, unsigned int numSamples );
	int DecodeSpecialBlock( unsigned char *pData, float **ppSamples, EALayer3Core *pCore );
	int DecodeGranule( unsigned char *pData, float **ppSamples, EALayer3Core *pCore,
		int *pSamplesDecoded, int *pSamplesSkipped, int *pSeekSamples, int numChannels );

	EALayer3Core *mpLoadedEALayer3Core;
	unsigned char *mpEncodedSample;
	EALayer3Core **mppEaLayer3Core;
	int mRemainingSamples;
	int mTotalChannels;
	int mNumEaLayer3CoreInstances;
	int mLatency;
	int mSkipSamples;
	char mVersion;
	bool mNewFeed;
};

class EaLayer31Dec : public EaLayer3DecBase
{
public:
	static const unsigned int GUID = 'EL31';
	static DecoderDesc *GetDecoderDesc();

private:
	static DecoderDesc sDecoderDesc;
	static bool CreateInstanceEvent( Decoder *pDecoder );
};

}
}
}
