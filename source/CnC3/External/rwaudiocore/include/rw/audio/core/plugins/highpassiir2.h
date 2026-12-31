#pragma once

#include "rw/audio/core/plugin.h"
#include "rw/audio/core/private/iir2.h"

namespace rw
{
namespace audio
{
namespace core
{

class HighPassIir2 : public PlugIn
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

private:
	static PlugInDescRunTime sPlugInDescRunTime;
	static ChannelMapPair sChannelMaps[];
	static PlugInDescToolSide sPlugInDescToolSide;
	static ParameterDescRunTime sParameterDescRunTime[];
	static ParameterDescToolSide sParameterDescToolSide[];

	static unsigned int GetSize( PlugInConfig *pPlugInConfig )
	{
		return sizeof( HighPassIir2 );
	}

	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	void CalculateFilterCoefficients( float normalizedFrequency );

	static const unsigned char HIGHPASS_INIT_FREQUENCY;
	static const unsigned char FILTER_ORDER = 2;
	static const int MAX_CHANNELS = 6;

	Attribute_t mAttribute[ATTRIBUTE_MAX];
	Iir2 mIir2[MAX_CHANNELS];
	Iir2::FilterCoefficients mCoefficients;
	float mLastNormalizedFrequency;
};

}
}
}
