#include <string.h>

#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

Voice *Voice::CreateInstance( int processingStage, int numPlugIns, PlugInConfig *pPlugInConfigs, PlugIn ***pppPlugIns, System *pSystem )
{
	unsigned int freeAddress;
	Voice *pInstance;
	unsigned int size;
	int inputChannels;
	unsigned int extraBytes = ( numPlugIns - 1 ) * sizeof( PlugIn * );

	size = sizeof( Voice ) + extraBytes;
	LinearAllocAddSize( &size, numPlugIns * sizeof( PlugInLocationDesc ), 8 );
	for ( int i = 0; i < numPlugIns; i++ )
	{
		PlugInConfig *pPlugInConfig = &pPlugInConfigs[i];
		PlugInDescRunTime *pPlugInDescRunTime = pPlugInConfig->plugInHandle;
		LinearAllocAddSize( &size, pPlugInDescRunTime->GetSize( pPlugInConfig ), 16 );
	}

	pSystem->New( &pInstance, size, 16 );
	if ( !pInstance )
	{
		goto Error;
	}

	pInstance->mSize = size;
	for ( int j = 0; j < numPlugIns; j++ )
	{
		pInstance->mpPlugIns[j] = 0;
	}
	pInstance->mpSystem = pSystem;
	pInstance->mNumPlugIns = ( unsigned char )numPlugIns;
	pInstance->mState = STATE_ACTIVE;
	pInstance->mProcessingStage = ( unsigned char )processingStage;
	pInstance->mPitch = 1.0f;
	pInstance->mDecaySamples = 0.0f;
	pInstance->mDecayEatenSamples = 0.0f;
	pInstance->mExpelAfterDecaySamples = 0.0f;
	pInstance->mCreationTimeStamp = pSystem->GetCommandTimeStamp();
	pInstance->mPriority = PRIORITY_PERMANENT;
	pInstance->mDiscontinuityPlugIn = 0;
	pInstance->mCpuCycles = 0;
	pInstance->mCpuCycleAverager.OverRide( 51200.0f );

	freeAddress = ( unsigned int )pInstance + sizeof( Voice ) + extraBytes;
	LinearAlloc( &pInstance->mpPlugInLocationDescs, &freeAddress, numPlugIns * sizeof( PlugInLocationDesc ), 8 );

	inputChannels = 0;
	pInstance->mInputPlugInStartPoint = 0xff;
	for ( int k = 0; k < numPlugIns; k++ )
	{
		PlugInConfig *pPlugInConfig = &pPlugInConfigs[k];
		PlugInLocationDesc *pPlugInLocationDesc = &pInstance->mpPlugInLocationDescs[k];
		PlugInDescRunTime *pPlugInDescRunTime = pPlugInConfig->plugInHandle;
		if ( pPlugInDescRunTime->plugInType <= PLUGINTYPE_INPUT_PROCESS )
		{
			pInstance->mInputPlugInStartPoint = ( unsigned char )k;
		}
		pPlugInLocationDesc->instanceSize = ( unsigned short )pPlugInDescRunTime->GetSize( pPlugInConfig );
		char *pBuffer;
		LinearAlloc( &pBuffer, &freeAddress, pPlugInLocationDesc->instanceSize, 16 );
		pInstance->mpPlugIns[k] = PlugIn::CreateInstance( pBuffer, pInstance, pPlugInDescRunTime, pPlugInConfig, inputChannels );
		if ( !pInstance->mpPlugIns[k] )
		{
			goto Error;
		}
		pPlugInLocationDesc->pProcess = pPlugInDescRunTime->pProcess;
		pPlugInLocationDesc->pPreProcess = pPlugInDescRunTime->pPreProcess;
		inputChannels = pPlugInConfig->outputChannels;
	}

	*pppPlugIns = pInstance->mpPlugIns;
	pSystem->SetHandler( CreateInstanceHandler, pInstance );
	return pInstance;

Error:
	if ( pInstance )
	{
		pInstance->ReleaseImmediate( true );
	}
	return 0;
}

void Voice::Release()
{
	mpSystem->SetHandler( ReleaseHandler, this );
}

void Voice::ReleaseImmediate( bool isCreating )
{
	for ( int i = 0; i < mNumPlugIns; i++ )
	{
		if ( mpPlugIns[i] )
		{
			mpPlugIns[i]->ReleaseEvent();
			mpPlugIns[i]->~PlugIn();
		}
	}
	if ( !isCreating && !RemoveActiveVoice() )
	{
		mpSystem->mExpelledVoiceList.Remove( &mExpelNode );
	}
	mpSystem->Delete( this );
}

void Voice::SetPriority( float priority )
{
	SetPriorityCommand *pCommand = ( SetPriorityCommand * )mpSystem->GetCommandSlot( sizeof( SetPriorityCommand ) );
	pCommand->handler = SetPriorityHandler;
	pCommand->pObject = this;
	pCommand->priority = priority;
}

float Voice::GetLatencyInSamples()
{
	float latency = 0.0f;
	for ( int i = 1; i < mNumPlugIns; i++ )
	{
		latency += mpPlugIns[i]->mLatencyInSamples;
	}
	return latency;
}

float Voice::GetLatency()
{
	float sampleRate = mpSystem->mSampleRate;
	return GetLatencyInSamples() / sampleRate;
}

float Voice::GetDecayTime()
{
	float decaySamples = mDecaySamples;
	return decaySamples / ( mpSystem->mSampleRate );
}

void Voice::ExpelImmediate()
{
	if ( mState == STATE_EXPELLED )
	{
		return;
	}
	mState = STATE_EXPELLED;
	mCpuCycleAverager.OverRide( 0.0f );
	ExpelHandler();
}

void Voice::ExpelAfterDecay()
{
	if ( mState == STATE_ACTIVE )
	{
		mExpelAfterDecaySamples = mDecaySamples;
		mState = STATE_EXPELLING;
	}
}

int Voice::CreateInstanceHandler( Command *pCommand )
{
	int i;
	Voice *pVoice = ( Voice * )pCommand->pObject;
	if ( pVoice->mpSystem->mNumActiveVoices >= pVoice->mpSystem->mMaxActiveVoices )
	{
		int maxActiveVoices = pVoice->mpSystem->mMaxActiveVoices + 32;
		int oldSize = pVoice->mpSystem->mMaxActiveVoices * sizeof( VoiceListNode );
		int newSize = maxActiveVoices * sizeof( VoiceListNode );
		VoiceListNode *pVoiceListNodes = ( VoiceListNode * )pVoice->mpSystem->Alloc( newSize, "rw::audio::core::System::mpVoiceListNodes", 16 );
		if ( pVoiceListNodes )
		{
			MemCpy( pVoiceListNodes, pVoice->mpSystem->mpVoiceListNodes, oldSize );
			pVoice->mpSystem->Free( pVoice->mpSystem->mpVoiceListNodes );
			pVoice->mpSystem->mpVoiceListNodes = pVoiceListNodes;
			pVoice->mpSystem->mMaxActiveVoices = ( unsigned short )maxActiveVoices;
		}
		else
		{
			pVoice->mState = STATE_EXPELLED;
			pVoice->mpSystem->mExpelledVoiceList.Push( &pVoice->mExpelNode );
			goto Done;
		}
	}

	for ( i = 0; i < pVoice->mpSystem->mNumActiveVoices; i++ )
	{
		if ( pVoice->mProcessingStage <= pVoice->mpSystem->mpVoiceListNodes[i].pVoice->mProcessingStage )
		{
			break;
		}
	}
	memmove( &pVoice->mpSystem->mpVoiceListNodes[i + 1], &pVoice->mpSystem->mpVoiceListNodes[i], ( pVoice->mpSystem->mNumActiveVoices - i ) * sizeof( VoiceListNode ) );
	pVoice->mpSystem->mpVoiceListNodes[i].pVoice = pVoice;
	pVoice->mpSystem->mpVoiceListNodes[i].size = pVoice->mSize;
	pVoice->mpSystem->mNumActiveVoices++;

Done:
	return sizeof( Command );
}

void Voice::ExpelHandler()
{
	RemoveActiveVoice();
	mpSystem->mExpelledVoiceList.Push( &mExpelNode );
}

int Voice::ReleaseHandler( Command *pCommand )
{
	Voice *pVoice = ( Voice * )pCommand->pObject;
	pVoice->ReleaseImmediate( false );
	return sizeof( Command );
}

int Voice::SetPriorityHandler( Command *pCommand )
{
	Voice *pThis;
	SetPriorityCommand *pSetPriorityCommand;
	System::HandlerGetThis( pCommand, &pThis, &pSetPriorityCommand );
	pThis->mPriority = pSetPriorityCommand->priority;
	return sizeof( SetPriorityCommand );
}

bool Voice::RemoveActiveVoice()
{
	for ( int i = 0; i < mpSystem->mNumActiveVoices; i++ )
	{
		if ( mpSystem->mpVoiceListNodes[i].pVoice == this )
		{
			mpSystem->mNumActiveVoices--;
			memmove( &mpSystem->mpVoiceListNodes[i], &mpSystem->mpVoiceListNodes[i + 1], ( mpSystem->mNumActiveVoices - i ) * sizeof( VoiceListNode ) );
			return true;
		}
	}
	return false;
}

}
}
}
