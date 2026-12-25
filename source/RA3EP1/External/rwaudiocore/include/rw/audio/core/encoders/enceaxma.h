#pragma once

#include "rw/audio/core/encoder.h"

namespace rw
{
namespace audio
{
namespace core
{

class EaXmaEnc : public Encoder
{
public:
	static const unsigned int GUID = 'EXm0';
	static EncoderDesc *GetEncoderDesc();
	virtual int Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes );
	virtual int Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes );
	virtual int GetSeekMemoryRequired( int numSamples );
	virtual void Release();

private:
	static EncoderDesc sEncoderDesc;
	static const unsigned int PACKET_SIZE = 2048;
	static const int SAMPLES_PER_FRAME = 512;
	static const int ENCODER_LATENCY = 384;

	static Encoder *CreateInstance( int numChannels, int sampleRate, System *pSystem );
	void Reset();
	bool EnsureSpace( unsigned int numSamples );
	void DeInterleaveToShort( short *pDst, float *pSrc, int channels, int numChannels, int numSamples );
	int EncodeStreams( unsigned char *pDst );
	int WriteBlock( unsigned char *pDst, unsigned char *pSrc, int size, unsigned int sampleRateIndex );
	int CreateSeekData( unsigned char *pSeekData, unsigned char *pSrc, int maxFrames, int *pSamples, int *pSize, int *pSeekSize );

	short **mpStoredSrcArray;
	unsigned int mNumStreams;
	unsigned int mStoredCapacity;
	unsigned int mStoredSamples;
	unsigned int mBlockSize;
};

}
}
}
