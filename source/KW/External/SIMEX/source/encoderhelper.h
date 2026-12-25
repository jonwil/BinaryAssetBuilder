#pragma once

#include <rw/audio/core/encoderregistry.h>
#include <rw/audio/core/encoderextended.h>

namespace Simex
{

class EncoderHelper
{
public:
	static EncoderHelper *CreateInstance( void *sound, int guid );
	float GetAverageDataRate();
	int Encode( short *samples[], unsigned char **data, int numSamples, int *numBytes, void *sound );
	int Flush( unsigned char **data, int *numBytes );
	void Release();

private:
	rw::audio::core::EncoderRegistry *mpEncoderRegistry;
	rw::audio::core::EncoderExtended *mpEncoder;
	int mBufferSize;
	unsigned char *mpBuffer;
	bool mEncoded;
	unsigned char *mpFlushBuffer;
};

}
