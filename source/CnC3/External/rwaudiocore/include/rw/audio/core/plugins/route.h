#pragma once

#include "rw/audio/core/plugin.h"
#include "rw/audio/core/plugins/submix.h"

namespace rw
{
namespace audio
{
namespace core
{

class Route : public PlugIn
{
public:
	static const unsigned int GUID;

	static PlugInDescRunTime *GetPlugInDescRunTime();
	static PlugInDescToolSide *GetPlugInDescToolSide();

	enum EventId
	{
		EVENT_CONNECTBYPOINTER
	};

	struct ConnectByPointerParams
	{
		PlugIn *pSubMix;
		float sourceChannel;
		float targetChannel;
		float numChannels;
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
		return sizeof( Route );
	}

	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	virtual void ReleaseEvent();
	virtual void EventEvent( int event, void *pData );

	struct ConnectByPointerCommand : public Command, public ConnectByPointerParams
	{
	};

	static int ConnectByPointerHandler( Command *pCommand );
	void DisconnectImmediate();

	static const int MAX_CHANNELS = 6;

	SubMixConnector mSubMixConnector;
	float mDeClickValue[MAX_CHANNELS];
	unsigned char mSourceStartChannel;
	unsigned char mTargetStartChannel;
	unsigned char mNumChannels;
};

}
}
}
