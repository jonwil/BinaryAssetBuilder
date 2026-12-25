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
	static const unsigned int GUID = 'Xas1';
	static EncoderDesc *GetEncoderDesc();
	virtual int Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes );
	virtual int Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes );

private:
	enum
	{
		MAX_CHANNELS = 64,
		XAS_BLOCKSAMPLES = 128,
		XAS_MINIBLOCKBYTES = 19,
		XAS_BLOCKBYTES = 76
	};

	static Encoder *CreateInstance( int numChannels, int sampleRate, System *pSystem );
	void CustomInterleaveXAS( unsigned char *pSrc, unsigned char *pDst );
	void EncodeBlock( float *pSrc, unsigned char *pDst, int numChannels );

	static EncoderDesc sEncoderDesc;
	static const float sFilterPairs[][2];

	int mResidualSamples;
	float mResidueBuffer[XAS_BLOCKSAMPLES * MAX_CHANNELS];
};

}
}
}
