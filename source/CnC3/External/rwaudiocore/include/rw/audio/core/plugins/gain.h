#pragma once

#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

class Gain : public PlugIn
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

private:
	static PlugInDescRunTime sPlugInDescRunTime;
	static ChannelMapPair sChannelMaps[];
	static PlugInDescToolSide sPlugInDescToolSide;
	static ParameterDescRunTime sParameterDescRunTime[];
	static ParameterDescToolSide sParameterDescToolSide[];

	static unsigned int GetSize( PlugInConfig *pPlugInConfig )
	{
		return sizeof( Gain );
	}

	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );

	Attribute_t mAttribute[ATTRIBUTE_MAX];
	float mPreviousGain;
};

}
}
}
