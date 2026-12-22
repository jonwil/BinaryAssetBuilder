#pragma once

#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

class SinePlayer : public PlugIn
{
public:
	static const unsigned int GUID;

	static PlugInDescRunTime *GetPlugInDescRunTime();
	static PlugInDescToolSide *GetPlugInDescToolSide();

	enum Attribute
	{
		ATTRIBUTE_SETFREQUENCY,
		ATTRIBUTE_MAX
	};

	enum EventId
	{
		EVENT_PLAY,
		EVENT_STOP
	};

	struct PlayParams
	{
		double startTime;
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
		return sizeof( SinePlayer );
	}

	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static int PreProcess( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess, int numSamples );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	virtual void EventEvent( int event, void *pData );

	struct PlayCommand : public Command, public PlayParams
	{
	};

	static int PlayHandler( Command *pCommand );
	static int StopHandler( Command *pCommand );

	double mStartTime;
	Attribute_t mAttribute[ATTRIBUTE_MAX];
	float mAngle;
	bool mPlaying;
	int mOutputSamplesRequested;
};

}
}
}
