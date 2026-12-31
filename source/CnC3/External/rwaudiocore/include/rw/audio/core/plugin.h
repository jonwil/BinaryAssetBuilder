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

enum ParameterDirection
{
	PARAMETERDIRECTION_INPUT,
	PARAMETERDIRECTION_OUTPUT
};

enum ParameterType
{
	PARAMETERTYPE_ENUM,
	PARAMETERTYPE_FLOAT32,
	PARAMETERTYPE_FLOAT64,
	PARAMETERTYPE_POINTERTOSTRING,
	PARAMETERTYPE_POINTER,
	PARAMETERTYPE_GUID
};

struct EnumMemberDesc
{
	const char *pNameCpp;
	const char *pNameSaf;
	const char *help;
	int value;
};

struct EnumDesc
{
	const char *name;
	const char *help;
	int numMembers;
	EnumMemberDesc *pEnumMemberDesc;
};

struct ParameterDescToolSide
{
	const char *pNameCpp;
	const char *pNameSaf;
	const char *help;
	const char *units;
	double defaultValue;
	double minValue;
	double maxValue;
	EnumDesc *pEnumDesc;
};

struct ParameterDescRunTime
{
	ParameterDirection parameterDirection;
	ParameterType parameterType;
	double minExtremeValue;
	double maxExtremeValue;
	ParameterDescToolSide *pParameterDescToolSide;
};

struct EventDescToolSide
{
	const char *pNameCppEnum;
	const char *pNameCppStruct;
	const char *pNameSaf;
	const char *help;
};

struct EventDescRunTime
{
	int numParameters;
	EventDescToolSide *pEventDescToolSide;
};

struct PlugInDescToolSide
{
	const char *help;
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
	float GetCpu();

	void ExpelAfterDecay();
	void SetLatency( float latencyInSamples );
	void SetDecay( float decaySamples );

	Voice *GetVoice()
	{
		return mpVoice;
	}

	System *GetSystem()
	{
		return mpSystemUseGetSystemAccessor;
	}

	int GetInputChannels()
	{
		return mInputChannels;
	}

	int GetOutputChannels()
	{
		return mOutputChannels;
	}

	void SetInputChannels( unsigned char inputChannels )
	{
		mInputChannels = inputChannels;
	}

	void SetOutputChannels( unsigned char outputChannels )
	{
		mOutputChannels = outputChannels;
	}

protected:
	friend class Voice;

	virtual void ReleaseEvent();
	virtual void EventEvent( int event, void *pData );

	union Attribute_t
	{
		double f64;
		float f32;
	};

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
	unsigned int mCpuCycles;
	unsigned char mInputChannels;
	unsigned char mOutputChannels;
};

}
}
}
