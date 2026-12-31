#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class System;

class SampleBuffer
{
public:
	static unsigned int GetSize( unsigned int numChannels, unsigned int maxLocks, unsigned int maxSamples, unsigned int *pAlignment, System *pSystem );
	static SampleBuffer *CreateInstance( unsigned int numChannels, unsigned int maxLocks, unsigned int maxSamples, void *pMemory, void *pStorage, System *pSystem );

	float *LockChannel( unsigned int channel )
	{
		return &mpStorage[mMaxSamples * channel];
	}

	void SetNumSamples( unsigned int numSamples )
	{
		mNumSamples = ( unsigned short )numSamples;
	}

private:
	friend class Decoder;

	System *mpSystem;
	float *mpStorage;
	float *mpTempStore;
	unsigned short mNumSamples;
	unsigned short mMaxSamples;
	unsigned char mNumChannels;
};

}
}
}
