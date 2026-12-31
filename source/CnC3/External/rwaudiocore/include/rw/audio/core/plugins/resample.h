#pragma once

#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

class Resample : public PlugIn
{
public:
	static const unsigned int GUID;

	enum ResampleMethod
	{
		LINEAR_INTERPOLATION,
		MAX_METHODS
	};

	enum Attribute
	{
		ATTRIBUTE_SETPITCH,
		ATTRIBUTE_MAX
	};

	static PlugInDescRunTime *GetPlugInDescRunTime();
	static PlugInDescToolSide *GetPlugInDescToolSide();

private:
	static PlugInDescRunTime sPlugInDescRunTime;
	static ChannelMapPair sChannelMaps[];
	static PlugInDescToolSide sPlugInDescToolSide;
	static ParameterDescRunTime sParameterDescRunTime[];
	static ParameterDescToolSide sParameterDescToolSide[];
	static EventDescRunTime sEventDescRunTime[];
	static EventDescToolSide sEventDescToolSide[];

	static unsigned int GetSize( PlugInConfig *pPlugInConfig );
	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static int PreProcess( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess, int numSamples );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	static void LinearInterpolate( unsigned int numSamples, float *pDst, float *pSrc, unsigned int *pAcc16_16, unsigned int *pIncr16_16, unsigned int numChannels );
	int GetInputSamples( int numOutputSamples );
	unsigned int GetOutputSamples( unsigned int numInputSamples );
	void SetResampleIncrement( float resampleRatio );

	float *GetHistoryBuffer()
	{
		return ( float * )( ( char * )this + mHistoryBufferOffset );
	}

	static const unsigned int RESAMPLE_UNITY = 0x10000;
	static const unsigned char MAX_RESAMPLE_RATIO;
	static const unsigned char MAX_RESAMPLE_HISTORY;
	static const unsigned int MAX_INPUTSIZE;
	static const unsigned int MAX_OUTPUTSIZE;

	Attribute_t mAttribute[ATTRIBUTE_MAX];
	float mActualResampleRatio;
	float mRequestedResampleRatio;
	float mPreviousSampleRate;
	unsigned int mIncr16_16;
	unsigned int mAcc16_16;
	unsigned short mHistoryBufferOffset;
	unsigned short mOutputSamplesRequested;
	unsigned char mCurrentHistorySamples;
	unsigned char mTargetHistorySamples;
};

}
}
}
