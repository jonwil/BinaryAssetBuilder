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
	int GetSeekDataVersion() { return mpEncoder->GetSeekDataVersion(); }
	unsigned short GetMaxLatency() { return mpEncoder->GetMaxLatency(); }
	bool IsSeekable();
	void SetIsChunked( bool isChunked );
	int Encode( short *samples[], unsigned char **data, int numSamples, int *numBytes, void *sound,
		unsigned char **seekData, int *numSeekBytes );
	int Flush( unsigned char **data, int *numBytes, unsigned char **seekData, int *numSeekBytes );
	void Release();

private:
	rw::audio::core::EncoderRegistry *mpEncoderRegistry;
	rw::audio::core::EncoderExtended *mpEncoder;
	unsigned char *mpBuffer;
	unsigned char *mpSeekBuffer;
	unsigned char *mpFlushBuffer;
	unsigned char *mpSeekFlushBuffer;
	int mBufferSize;
	int mSeekBufferSize;
	bool mEncoded;
};

}
