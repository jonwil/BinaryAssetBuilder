#pragma once

#include "rw/audio/core/plugin.h"
#include "rw/audio/core/plugins/submix.h"

namespace rw
{
namespace audio
{
namespace core
{

class Send : public PlugIn
{
public:
	static const unsigned int GUID;

	static PlugInDescRunTime *GetPlugInDescRunTime();
	static PlugInDescToolSide *GetPlugInDescToolSide();

	enum Attribute
	{
		ATTRIBUTE_SETGAIN,
		ATTRIBUTE_MAX
	};

	enum EventId
	{
		EVENT_CONNECTBYPOINTER,
		EVENT_CONNECTBYNAME
	};

	struct ConnectByPointerParams
	{
		PlugIn *pSubMix;
	};

	struct ConnectByNameParams
	{
		const char *pName;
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
		return sizeof( Send );
	}

	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	virtual void ReleaseEvent();
	virtual void EventEvent( int event, void *pData );

	struct ConnectByPointerCommand : public Command, public ConnectByPointerParams
	{
	};

	struct ConnectByNameCommand : public Command, public ConnectByNameParams
	{
	};

	static int ConnectByPointerHandler( Command *pCommand );
	static int ConnectByNameHandler( Command *pCommand );
	void DisconnectImmediate();

	static const int MAX_CHANNELS = 6;

	Attribute_t mAttribute[ATTRIBUTE_MAX];
	SubMixConnector mSubMixConnector;
	float mDeClickValue[MAX_CHANNELS];
	float mPreviousGain;
	unsigned char mDiscontinuity;
};

}
}
}
