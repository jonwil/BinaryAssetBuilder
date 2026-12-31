#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

PlugIn *PlugIn::CreateInstance( void *pMemory, Voice *pVoice, PlugInDescRunTime *pPlugInDescRunTime, PlugInConfig *pPlugInConfig, int inputChannels )
{
	PlugIn *pPlugIn = ( PlugIn * )pMemory;
	pPlugIn->mLatencyInSamples = 0.0f;
	pPlugIn->mDecaySamples = 0.0f;
	pPlugIn->mCpuCycles = 0;
	pPlugIn->mpVoice = pVoice;
	pPlugIn->mpPlugInDescRunTime = pPlugInDescRunTime;
	pPlugIn->mpSystemUseGetSystemAccessor = System::GetInstance();
	pPlugIn->mInputChannels = ( unsigned char )inputChannels;
	pPlugIn->mOutputChannels = pPlugInConfig->outputChannels;
	if ( !pPlugInDescRunTime->CreateInstance( pPlugIn, pPlugInConfig->pConstructorParams ) )
	{
		pPlugIn->ReleaseEvent();
		pPlugIn->~PlugIn();
		pPlugIn = 0;
	}
	return pPlugIn;
}

void PlugIn::SetAttribute( int attribute, float value )
{
	SetAttributeCommand *pCommand = ( SetAttributeCommand * )GetSystem()->GetCommandSlot( sizeof( SetAttributeCommand ) );
	pCommand->handler = SetAttributeHandler;
	pCommand->pObject = this;
	pCommand->attribute = attribute;
	pCommand->value = value;
}

int PlugIn::SetAttributeHandler( Command *pCommand )
{
	PlugIn *pThis;
	SetAttributeCommand *pSetAttributeCommand;
	System::HandlerGetThis( pCommand, &pThis, &pSetAttributeCommand );
	pThis->mpAttribute[pSetAttributeCommand->attribute].f32 = pSetAttributeCommand->value;
	return sizeof( SetAttributeCommand );
}

void PlugIn::GetAttribute( int attribute, float *pValue )
{
	*pValue = mpAttribute[attribute].f32;
}

void PlugIn::GetAttribute( int attribute, double *pValue )
{
	*pValue = mpAttribute[attribute].f64;
}

void PlugIn::Event( int event, void *pData )
{
	EventEvent( event, pData );
}

}
}
}
