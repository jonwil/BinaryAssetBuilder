#pragma once

#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

class Mixer;

class Fir64
{
public:
	static unsigned int GetSize( int numChannels, unsigned int filterOrder );
	static Fir64 *CreateInstance( System *pSystem, int numChannels, unsigned int filterOrder, unsigned int offset );
	void Filter( Mixer *pMixer, float *pCoefficients );

	static void HammingWindow( float *pCoefficients, int filterOrder )
	{
		for ( int i = 0; i <= filterOrder; i++ )
		{
			pCoefficients[i] *= 0.54f - 0.46f * cosf( 2.0f * PI * i / filterOrder );
		}
	}

	void ClearBuffer();

	static float NormalizedFrequency( float frequency, float sampleRate )
	{
		return frequency / sampleRate;
	}

private:
	static void MultiplyAccumulate( float *pDst, float *pSrc, float *pCoefficients, unsigned int numSamples );

	unsigned short mInHistoryOffset;
	unsigned short mHistoryBytesPerChannel;
	unsigned short mFilterOrder;
	unsigned char mChannels;
};

}
}
}
