#pragma once

#include "rw/audio/core/encoder.h"
#include "rw/audio/core/encoderregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

class Xas1Enc : public Encoder
{
public:
	static EncoderDesc *GetEncoderDesc();
	virtual int Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes );
	virtual int Flush( unsigned char *pDst, int *pNumBytes );

private:
	enum
	{
		MAX_CHANNELS = 64,
		BLOCK_SAMPLES = 128,
		SUBBLOCK_BYTES = 19,
		BLOCK_BYTES = 76
	};

	static Encoder *CreateInstance( int numChannels, int sampleRate, System *pSystem );
	void CustomInterleaveXAS( unsigned char *pSrc, unsigned char *pDst );
	void EncodeBlock( float *pSrc, unsigned char *pDst, int numChannels );

	static EncoderDesc sEncoderDesc;
	static const float sFilterPairs[][2];

	int mNumBufferedSamples;
	float mBuffer[BLOCK_SAMPLES * MAX_CHANNELS];
};

}
}
}
