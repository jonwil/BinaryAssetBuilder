#pragma once
#include "rw/audio/core/encoder.h"

namespace GplLame
{
	struct MPEGAUDIOHDR;
}

struct lame_global_struct;
typedef struct lame_global_struct lame_global_flags;

namespace rw
{
namespace audio
{
namespace core
{

class EaLayer32BlockBuilder;

class EaLayer32Enc: public Encoder
{
public:

	int Encode(float* pSrc, unsigned char* pDst, int samples,  int* pBytesEncoded, void* pSeekData, int *pSeekDataBytes);
	int Flush(unsigned char* pDst, int* pBytesEncoded, void* pSeekData, int* pSeekDataBytes);
	virtual int GetSeekMemoryRequired(int numFrames);
	void Reset();
	void Release();

protected:
	static Encoder* CreateInstance(int numChannels, int sampleRate, char startupType, System* pSystem);

private:
	static const int TEMP_BUFFER_SIZE_SAMPLES	= 1024;
	static const int EALAYER32_CROSSFADE_SAMPLES = 47;
	static const int EALAYER3_AVERAGEDATARATE = 384000/8;

	static float ScaleSample(const float&  value);
	static void SampleCopyDeinterleaveScaleClip(float* pDst, int dstSize, int numChannels, float* pSrc, int numSamples, int stride);
	void InitBuilders();
	void FeedBlockBuilders(float* pSampleData, int numSamples);
	void FlushBlockBuilders();
	bool IsBlockSetReady();
	void WriteBlockSet(unsigned char* pDst, int* pBytesWritten, int* pSamplesWritten);

	float* tempsamplebuffer;
	EaLayer32BlockBuilder* blockbuilder;
	int numchannelpairs;
	char startuptype;
	bool isbuilderinitdone;
};

class EaLayer32PcmEnc: public EaLayer32Enc
{
public:
	static EncoderDesc* GetEncoderDesc();

private:
	static Encoder* CreateInstance(int numChannels, int sampleRate, System* pSystem);
	static EncoderDesc encoderdesc;
};


class EaLayer32SpikeEnc: public EaLayer32Enc
{
public:
	static EncoderDesc* GetEncoderDesc();

private:

	static Encoder* CreateInstance(int numChannels, int sampleRate, System* pSystem);
	static EncoderDesc encoderdesc;
};

}
}
}
