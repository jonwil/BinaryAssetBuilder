#pragma once

#include "rw/audio/core/encoder.h"
#include "rw/audio/core/encoderregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

class Pcm16BigEnc : public Encoder
{
public:
	static EncoderDesc *GetEncoderDesc();
	virtual int Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes );
	virtual int Flush( unsigned char *pDst, int *pNumBytes );

private:
	static Encoder *CreateInstance( int numChannels, int sampleRate, System *pSystem );

	static EncoderDesc sEncoderDesc;
};

}
}
}
