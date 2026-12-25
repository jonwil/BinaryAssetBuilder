#pragma once

#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

class Mixer;
class Voice;
struct PlugInConfig;
struct ChannelMapPair;
struct ParameterDescRunTime;
struct EventDescRunTime;
struct PlugInDescToolSide;

enum BufferStatus
{
	BUFFERSTATUS_UNAVAILABLE,
	BUFFERSTATUS_AVAILABLE
};

enum PlugInType
{
	PLUGINTYPE_INPUT_SOURCE,
	PLUGINTYPE_INPUT_RECHANNEL,
	PLUGINTYPE_INPUT_RESAMPLE,
	PLUGINTYPE_INPUT_PROCESS,
	PLUGINTYPE_STANDARD,
	PLUGINTYPE_MAX
};

struct PlugInDescRunTime
{
	char *name;
	unsigned int ( *GetSize )( PlugInConfig *pPlugInConfig );
	bool ( *CreateInstance )( PlugIn *pPlugIn, void *pParameters );
	int ( *pPreProcess )( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess, int numSamples );
	BufferStatus ( *pProcess )( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	ChannelMapPair *pChannelMaps;
	ParameterDescRunTime *pParameterDescRunTime;
	EventDescRunTime *pEventDescRunTime;
	PlugInDescToolSide *pPlugInDescToolSide;
	void *listNode;
	unsigned int guid;
	unsigned char plugInType;
	unsigned char numConstructorParameters;
	unsigned char numAttributes;
	unsigned char numEvents;
	unsigned char isVariableInputChannels;
	unsigned char isVariableOutputChannels;
	unsigned char registryIndex;
};

struct PlugInConfig
{
	void *pConstructorParams;
	PlugInDescRunTime *plugInHandle;
	unsigned char outputChannels;
};

struct PlugInLocationDesc
{
	int ( *pPreProcess )( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess, int numSamples );
	BufferStatus ( *pProcess )( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	unsigned short instanceSize;
};

class PlugIn
{
public:
	void SetAttribute( int attribute, float value );
	void GetAttribute( int attribute, float *pValue );
	void GetAttribute( int attribute, double *pValue );
	void Event( int event, void *pData );

	System *GetSystem()
	{
		return mpSystemUseGetSystemAccessor;
	}

private:
	friend class Voice;

	virtual void ReleaseEvent();
	virtual void EventEvent( unsigned int event, class Param *pData );
	virtual unsigned int GetPpuTicksEvent();

	union Attribute_t
	{
		double f64;
		float f32;
	};

protected:
	virtual ~PlugIn();

private:
	static PlugIn *CreateInstance( void *pMemory, Voice *pVoice, PlugInDescRunTime *pPlugInDescRunTime, PlugInConfig *pPlugInConfig, int inputChannels );

	struct SetAttributeCommand : public Command
	{
		int attribute;
		float value;
	};

	static int SetAttributeHandler( Command *pCommand );

	System *mpSystemUseGetSystemAccessor;
	Voice *mpVoice;
	Attribute_t *mpAttribute;
	PlugInDescRunTime *mpPlugInDescRunTime;
	float mLatencyInSamples;
	float mDecaySamples;
	unsigned int mCpuTicks;
	unsigned char mInputChannels;
	unsigned char mOutputChannels;
};

}
}
}
