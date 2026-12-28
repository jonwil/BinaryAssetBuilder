#pragma once

#include "rw/audio/core/encoder.h"
#include "rw/audio/core/decoder.h"
#include "rw/audio/core/encoderregistry.h"

namespace GplLame
{
struct EALAYER3STRUCT;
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

class EaLayer3Enc: public Encoder
{
public:
	static EncoderDesc *GetEncoderDesc();

	int Encode(float *pSrc, unsigned char *pDst, int samples, int *pBytesEncoded);
	int	Flush(unsigned char *pDst, int *pBytesEncoded);
	void Release();

private:
	static const int EALAYER3_AVERAGEDATARATE = 384000/8;
	static const int EALAYER3_GRANULESAMPLES = 576;
	static const int EALAYER3_LATENCY_FRAMES = 1105;
	static const int EALAYER3_RAW_BLOCKSAMPLES = (EALAYER3_GRANULESAMPLES * 2) - EALAYER3_LATENCY_FRAMES;

	static EncoderDesc encoderdesc;
	GplLame::EALAYER3STRUCT *lamestructarray;
	int numencoderinstances;
	int isinitalized;
	int residualsamples;
	short **sourcedata;
	short *sourcedatapadding;
	unsigned char* granule2tempstorage;
	int granule2tempstoragesize;
	int granule2bytes;
	unsigned char *bufferedencodeddata;
	int bufferedencodeddatabytes;
	int granulesproduced;

	void ClearStream();
	bool PreEncodeSetup(float *pSrc, int samples);
	int EncodeBlock(unsigned char *pDst, int numSamples, int *bytesEncoded, int flush);
	int ParseMP3header(unsigned int hdr, GplLame::MPEGAUDIOHDR *pmah);
	lame_global_flags *InitLAYER3(GplLame::EALAYER3STRUCT *pLameStruct, int numChannels);
	static Encoder *CreateInstance(int numChannels, int sampleRate, System *pSystem);
};

}
}
}
