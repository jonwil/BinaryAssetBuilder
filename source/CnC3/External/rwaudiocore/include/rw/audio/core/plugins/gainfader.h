#pragma once

#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

class GainFader : public PlugIn
{
public:
	static const unsigned int GUID;

	static PlugInDescRunTime *GetPlugInDescRunTime();
	static PlugInDescToolSide *GetPlugInDescToolSide();

	enum Attribute
	{
		ATTRIBUTE_GETCURRENTGAIN,
		ATTRIBUTE_MAX
	};

	enum EventId
	{
		EVENT_STARTFADE
	};

	enum FadeType
	{
		FADETYPE_LINEARAMPLITUDE,
		FADETYPE_LINEARPOWER,
		FADETYPE_SINAMPLITUDE,
		FADETYPE_MAX
	};

	struct StartFadeParams
	{
		double startTime;
		float fadeTime;
		float endGain;
		float fadeType;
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
		return sizeof( GainFader );
	}

	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	virtual void EventEvent( int event, void *pData );
	static int StartFadeHandler( Command *pCommand );

	enum FadeState
	{
		FADESTATE_FINISHED,
		FADESTATE_PENDING,
		FADESTATE_FADING,
		NUM_STATES
	};

	struct StartFadeCommand : public Command
	{
		double startTime;
		float fadeTime;
		float endGain;
		FadeType fadeType;
	};

	struct Request
	{
		double startTime;
		float fadeTime;
		float endGain;
		FadeType fadeType;
	};

	Attribute_t mAttribute[ATTRIBUTE_MAX];
	Request mLastRequest;
	double mStartTime;
	float mFadeTime;
	int mFadeSamplesTotal;
	int mCurrentFadeSample;
	float mStartGain;
	float mEndGain;
	float mLastGain;
	unsigned char mUnservicedRequest;
	unsigned char mFadeState;
	unsigned char mFadeType;
};

}
}
}
