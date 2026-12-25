#pragma once

#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

class Pause : public PlugIn
{
public:
	static const unsigned int GUID;

	static PlugInDescRunTime *GetPlugInDescRunTime();
	static PlugInDescToolSide *GetPlugInDescToolSide();

	enum PauseControl
	{
		PAUSECONTROL_UNPAUSED,
		PAUSECONTROL_PAUSED,
		PAUSECONTROL_MAX
	};

	enum Attribute
	{
		ATTRIBUTE_SETPAUSECONTROL,
		ATTRIBUTE_MAX
	};

private:
	static PlugInDescRunTime sPlugInDescRunTime;
	static ChannelMapPair sChannelMaps[];
	static PlugInDescToolSide sPlugInDescToolSide;
	static ParameterDescRunTime sParameterDescRunTime[];
	static ParameterDescToolSide sParameterDescToolSide[];
	static EventDescRunTime sEventDescRunTime[];
	static EventDescToolSide sEventDescToolSide[];

	static unsigned int GetSize( PlugInConfig *pPlugInConfig )
	{
		return sizeof( Pause );
	}

	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	static int PreProcess( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess, int numSamples );

	enum PauseState
	{
		STATE_PAUSED,
		STATE_PAUSING,
		STATE_UNPAUSED,
		STATE_UNPAUSING
	};

	static const unsigned char PAUSE_RAMP_SAMPLES;

	Attribute_t mAttribute[ATTRIBUTE_MAX];
	float mGain;
	unsigned short mOutputSamplesRequested;
	unsigned char mSamplesRemainingUntilStateChange;
	unsigned char mPauseState;
	unsigned char mDiscontinuity;
};

}
}
}
