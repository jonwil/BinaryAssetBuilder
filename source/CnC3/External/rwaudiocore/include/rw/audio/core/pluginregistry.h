#pragma once

#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

class PlugInRegistry
{
public:
	typedef ParameterDescRunTime *ParameterHandle;
	typedef EnumDesc *EnumHandle;
	typedef PlugInDescRunTime *PlugInHandle;

	void RegisterStandardRunTimePlugIns();
	PlugInHandle GetPlugInHandle( unsigned int guid );
	PlugInHandle RegisterPlugInRunTime( PlugInDescRunTime *pPlugInDescRunTime );
	void RegisterAllPlugIns();
	void EnumerateReset();
	bool EnumerateGuid( unsigned int *pGuid );
	const char *GetPlugInName( PlugInHandle plugInHandle );
	const char *GetPlugInHelp( PlugInHandle plugInHandle );
	ChannelMapPair *GetSupportedChannelMaps( PlugInHandle plugInHandle );
	bool IsChannelMapSupported( ChannelMapPair *pChannelMaps, int inputChannels, int outputChannels );
	bool IsVariableInputChannelsSupported( PlugInHandle plugInHandle );
	bool IsVariableOutputChannelsSupported( PlugInHandle plugInHandle );
	bool AreMultiplePlugInsOfThisTypeLegal( PlugInType plugInType );
	int GetNumConstructorParameters( PlugInHandle plugInHandle );
	ParameterHandle GetConstructorParameter( PlugInHandle plugInHandle, int parameter );
	int GetNumAttributes( PlugInHandle plugInHandle );
	ParameterHandle GetAttribute( PlugInHandle plugInHandle, int attribute );
	int GetNumEvents( PlugInHandle plugInHandle );
	const char *GetEventNameSaf( PlugInHandle plugInHandle, int event );
	const char *GetEventNameCppEnum( PlugInHandle plugInHandle, int event );
	const char *GetEventNameCppStruct( PlugInHandle plugInHandle, int event );
	const char *GetEventHelp( PlugInHandle plugInHandle, int event );
	int GetNumParameters( PlugInHandle plugInHandle, int event );
	ParameterHandle GetEventParameter( PlugInHandle plugInHandle, int event, int parameter );
	const char *GetParameterNameSaf( ParameterHandle parameterHandle );
	const char *GetParameterNameCpp( ParameterHandle parameterHandle );
	const char *GetParameterHelp( ParameterHandle parameterHandle );
	ParameterType GetParameterType( ParameterHandle parameterHandle );
	const char *GetParameterUnits( ParameterHandle parameterHandle );
	ParameterDirection GetParameterDirection( ParameterHandle parameterHandle );
	double GetParameterMinValue( ParameterHandle parameterHandle );
	double GetParameterMaxValue( ParameterHandle parameterHandle );
	double GetParameterMinExtremeValue( ParameterHandle parameterHandle );
	double GetParameterMaxExtremeValue( ParameterHandle parameterHandle );
	double GetParameterDefaultValue( ParameterHandle parameterHandle );
	EnumHandle GetParameterEnum( ParameterHandle parameterHandle );
	int GetEnumNumMembers( EnumHandle enumHandle );
	const char *GetEnumName( EnumHandle enumHandle );
	const char *GetEnumHelp( EnumHandle enumHandle );
	const char *GetEnumMemberNameSaf( EnumHandle enumHandle, int member );
	const char *GetEnumMemberNameCpp( EnumHandle enumHandle, int member );
	const char *GetEnumMemberHelp( EnumHandle enumHandle, int member );
	int GetEnumMemberValue( EnumHandle enumHandle, int member );
	void RegisterParameterDescToolSide( PlugInHandle plugInHandle, ParameterDescToolSide *pParameterDescToolSide, EventDescToolSide *pEventDescToolSide );

private:
	friend class System;

	static PlugInDescRunTime *GetPlugInDescRunTimeFromNode( ListNode *pNode )
	{
		return ( PlugInDescRunTime * )( ( char * )pNode - offsetof( PlugInDescRunTime, listNode ) );
	}

	static PlugInRegistry *CreateInstance( System *pSystem );
	void Release();

	ListQueue mPlugInDescRunTimeList;
	ListNode *mpEnumerator;
	System *mpSystem;
	unsigned char mCurrentRegistryIndex;
};

}
}
}
