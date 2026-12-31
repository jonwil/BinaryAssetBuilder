#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class Iir2
{
public:
	struct FilterCoefficients
	{
		float a1;
		float a2;
		float b0;
		float b1;
		float b2;
	};

	Iir2()
	{
		ClearBuffer();
	}

	void Filter( float *pDst, float *pSrc, FilterCoefficients *pCoefficients );

	void ClearBuffer()
	{
		mInHistory.delay1 = 0.0f;
		mInHistory.delay2 = 0.0f;
		mOutHistory.delay1 = 0.0f;
		mOutHistory.delay2 = 0.0f;
	}

	static float NormalizedFrequency( float frequency, float sampleRate );

private:
	struct History
	{
		float delay1;
		float delay2;
	};

	History mInHistory;
	History mOutHistory;
	static const unsigned char HISTORY_LENGTH = 2;
};

}
}
}
