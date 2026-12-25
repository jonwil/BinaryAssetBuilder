#include <windows.h>
#include <eathread/eathread_futex.h>

#include "rw/audio/core/system.h"
#include "rw/audio/core/itask.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/encoderregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

const unsigned int MEM_PERM = 1;

class ObjectRegistry
{
public:
	static const int MAX_OBJECT_REGISTRY_ENTRIES_PER_BLOCK = 16;
	unsigned int guid[MAX_OBJECT_REGISTRY_ENTRIES_PER_BLOCK];
	void *pObject[MAX_OBJECT_REGISTRY_ENTRIES_PER_BLOCK];
	void ( *pReleaseFn[MAX_OBJECT_REGISTRY_ENTRIES_PER_BLOCK] )( System *, void *, unsigned int );
};

void System::InitObjectRegistry()
{
	for ( int i = 0; i < ObjectRegistry::MAX_OBJECT_REGISTRY_ENTRIES_PER_BLOCK; ++i )
	{
		mpObjectIdRegistry->guid[i] = 0;
		mpObjectIdRegistry->pObject[i] = 0;
		mpObjectIdRegistry->pReleaseFn[i] = 0;
	}
}

void System::ReleaseObjectRegistry()
{
	for ( int i = 0; i < ObjectRegistry::MAX_OBJECT_REGISTRY_ENTRIES_PER_BLOCK; ++i )
	{
		if ( !mpObjectIdRegistry->guid[i] )
		{
			break;
		}
		if ( mpObjectIdRegistry->pReleaseFn[i] )
		{
			mpObjectIdRegistry->pReleaseFn[i]( this, mpObjectIdRegistry->pObject[i], mpObjectIdRegistry->guid[i] );
		}
	}
}

System *System::spInstance;

inline unsigned int AlignSize( unsigned int size, unsigned int alignment )
{
	unsigned int mask = alignment - 1;
	return ( size + mask ) & ~mask;
}

template <class T>
inline void PlaceObject( T *&pObject, unsigned int &address, unsigned int alignment )
{
	pObject = ( T * )AlignSize( address, alignment );
	address = ( unsigned int )pObject + sizeof( T );
}

System *System::CreateInstance( EA::Allocator::ICoreAllocator *pAllocator, int commandBufferSize )
{
	unsigned int nextAddress;
	System *pSystem;
	unsigned int memorySize = sizeof( System );
	memorySize = AlignSize( memorySize, 8 );
	memorySize += sizeof( EA::Thread::Futex );
	memorySize = AlignSize( memorySize, 8 );
	memorySize += sizeof( EA::Thread::Futex );
	memorySize = AlignSize( memorySize, 8 );
	memorySize += sizeof( EA::Thread::ThreadId );
	memorySize = AlignSize( memorySize, 8 );
	memorySize += sizeof( EA::Thread::ThreadId );
	pSystem = ( System * )pAllocator->Alloc( memorySize, "rw::audio::core::System", MEM_PERM, 16 );
	if ( !pSystem )
	{
		goto Error;
	}
	pSystem = new( pSystem ) System;
	pSystem->mpCommandBuffer = 0;
	pSystem->mpVoiceListNodes = 0;
	pSystem->mCpuFrequency = 1.0f;
	spInstance = pSystem;
	pSystem->mpAllocator = pAllocator;
	pSystem->mpPhysicalAlloc = 0;
	pSystem->mpPhysicalFree = 0;
	nextAddress = ( unsigned int )pSystem + sizeof( System );
	PlaceObject( pSystem->mpMutex, nextAddress, 8 );
	pSystem->mpMutex = new( pSystem->mpMutex ) EA::Thread::Futex;
	PlaceObject( pSystem->mpExecuteCommandsMutex, nextAddress, 8 );
	pSystem->mpExecuteCommandsMutex = new( pSystem->mpExecuteCommandsMutex ) EA::Thread::Futex;
	PlaceObject( pSystem->mpLockThreadId, nextAddress, 8 );
	PlaceObject( pSystem->mpRwAudioCoreThreadId, nextAddress, 8 );
	pSystem->EnableAllDebugFeatures();
	pSystem->mRefCount = 0;
	pSystem->mSampleRate = 0.0f;
	pSystem->mpMasteringSubMix = 0;
	pSystem->mpPlugInRegistry = 0;
	pSystem->mSystemTime = 0.0;
	pSystem->mCpuLoadLimit = 90.0f;
	pSystem->mMixerCpuTicks = 0;
	pSystem->mCommandExecutionCpuTicks = 0;
	pSystem->mTimerExecutionCpuTicks = 0;
	pSystem->mLoadBalancerCpuTicks = 0;
	pSystem->mExpelVoicesCpuTicks = 0;
	pSystem->mPluginCacheSize = 0;
	pSystem->mpVoiceListNodes = ( VoiceListNode * )pAllocator->Alloc( sizeof( VoiceListNode ), "rw::audio::core::System::mpVoiceListNodes", MEM_PERM, 16 );
	if ( !pSystem->mpVoiceListNodes )
	{
		goto Error;
	}
	pSystem->mNumActiveVoices = 0;
	pSystem->mMaxActiveVoices = 0;
	pSystem->mCommandTimeStamp = 1;
	pSystem->mCommandBufferHighWater = 0;
	pSystem->mCommandIndex = 0;
	pSystem->mCommandBufferSize = commandBufferSize;
	pSystem->mpCommandBuffer = ( char * )pAllocator->Alloc( commandBufferSize, "rw::audio::core::CommandBuffer", MEM_PERM, 4 );
	if ( !pSystem->mpCommandBuffer )
	{
		goto Error;
	}
	pSystem->mpDecoderRegistry = 0;
	pSystem->mpEncoderRegistry = 0;
	pSystem->mpJobScheduler = 0;
	pSystem->mpObjectIdRegistry = ( ObjectRegistry * )pAllocator->Alloc( sizeof( ObjectRegistry ), "rw::audio::core::System::mpObjectIdRegistry", MEM_PERM, 128 );
	if ( !pSystem->mpObjectIdRegistry )
	{
		goto Error;
	}
	pSystem->InitObjectRegistry();
	pSystem->mMutexLockFn = 0;
	pSystem->mMutexUnlockFn = 0;
	pSystem->mMutexIsLockedFn = 0;
	pSystem->mProcessor = ( unsigned char )( pSystem->GetProcessorsCount() - 1 );
	pSystem->mThreadPriority = 15;
	pSystem->mThreadStackSize = 0;
	return pSystem;
Error:
	if ( pSystem )
	{
		if ( pSystem->mpCommandBuffer )
		{
			pSystem->mpAllocator->Free( pSystem->mpCommandBuffer );
		}
		if ( pSystem->mpVoiceListNodes )
		{
			pSystem->mpAllocator->Free( pSystem->mpVoiceListNodes );
		}
		// SDK bug: the earlier allocation failures leave this pointer uninitialised.
		if ( pSystem->mpObjectIdRegistry )
		{
			pSystem->mpAllocator->Free( pSystem->mpObjectIdRegistry );
		}
		pSystem->~System();
		pSystem->mpAllocator->Free( pSystem );
	}
	return 0;
}

int System::GetCommandBufferHighWater()
{
	return mCommandBufferHighWater;
}

int System::GetProcessorsCount()
{
	SYSTEM_INFO systemInfo;
	GetSystemInfo( &systemInfo );
	return systemInfo.dwNumberOfProcessors;
}

void System::SetThreadProcessor( int processor )
{
	mProcessor = ( unsigned char )processor;
}

void System::ExecuteCommandsLock()
{
	mpExecuteCommandsMutex->Lock();
}

void System::ExecuteCommandsUnlock()
{
	mpExecuteCommandsMutex->Unlock();
}

void System::AddRef()
{
	mRefCount++;
}

void System::DecRef()
{
	mRefCount--;
}

int System::GetRefCount()
{
	return mRefCount;
}

void System::Release()
{
	Lock();
	SetHandler( ReleaseHandler, this );
	Unlock();
	ExecuteCommandsLock();
	while ( !CommandBufferEmpty() || GetRefCount() > 0 )
	{
		ExecuteCommands();
		EA::Thread::ThreadSleep( 1 );
	}
	ExecuteCommandsUnlock();
	Lock();
	if ( mpPlugInRegistry )
	{
		mpPlugInRegistry->Release();
	}
	if ( mpDecoderRegistry )
	{
		mpDecoderRegistry->Release();
	}
	if ( mpEncoderRegistry )
	{
		mpEncoderRegistry->Release();
	}
	ReleaseObjectRegistry();
	if ( mpObjectIdRegistry )
	{
		mpAllocator->Free( mpObjectIdRegistry );
	}
	mTimerManager.Release();
	Unlock();
	if ( mpCommandBuffer )
	{
		mpAllocator->Free( mpCommandBuffer );
	}
	if ( mpVoiceListNodes )
	{
		mpAllocator->Free( mpVoiceListNodes );
	}
	this->~System();
	mpAllocator->Free( this );
	spInstance = 0;
}

int System::ReleaseHandler( Command *pCommand )
{
	System *pSystem = ( System * )pCommand->pObject;
	while ( pSystem->mNumActiveVoices )
	{
		pSystem->mpVoiceListNodes->pVoice->ReleaseImmediate( false );
	}
	ListDNode *pNode = pSystem->mExpelledVoiceList.GetHead();
	while ( pNode )
	{
		Voice *pVoice = RWAC_LISTNODE_OBJECT( pNode, Voice, mExpelNode );
		pNode = pNode->GetNext();
		pVoice->ReleaseImmediate( false );
	}
	return sizeof( Command );
}

void System::EnableDebugFeature( DEBUGFEATURE feature )
{
	mDebugFeatures[feature] = 1;
}

void System::EnableAllDebugFeatures()
{
	MemSet( mDebugFeatures, 1, DEBUGFEATURE_MAX );
}

void System::DisableAllDebugFeatures()
{
	MemSet( mDebugFeatures, 0, DEBUGFEATURE_MAX );
}

void System::SetRwAudioCoreThreadId( void *pThreadId )
{
	*mpRwAudioCoreThreadId = *( EA::Thread::ThreadId * )pThreadId;
}

void *System::GetRwAudioCoreThreadId()
{
	return mpRwAudioCoreThreadId;
}

void System::Lock()
{
	if ( !mMutexLockFn )
	{
		mpMutex->Lock();
	}
	else
	{
		mMutexLockFn();
	}
}

void System::Unlock()
{
	if ( !mMutexUnlockFn )
	{
		mpMutex->Unlock();
	}
	else
	{
		mMutexUnlockFn();
	}
}

bool System::IsLocked()
{
	if ( !mMutexIsLockedFn )
	{
		return false;
	}
	return mMutexIsLockedFn();
}

void System::UpdateExpellingVoices()
{
	for ( int i = 0; i < mNumActiveVoices; i++ )
	{
		Voice *pVoice = mpVoiceListNodes[i].pVoice;
		if ( pVoice->mState == Voice::STATE_EXPELLING )
		{
			if ( pVoice->mDecaySamples > pVoice->mExpelAfterDecaySamples )
			{
				pVoice->mExpelAfterDecaySamples = pVoice->mDecaySamples;
			}
			if ( pVoice->mDecayEatenSamples >= pVoice->mExpelAfterDecaySamples )
			{
				pVoice->ExpelImmediate( EXPELREASON_PLAYBACKOVER );
			}
		}
	}
}

void System::ExecuteCommands()
{
	Lock();
	unsigned int start = GetCpuTicks();
	ITask *pITask = ITask::GetITaskFromNode( mTimerList.GetHead() );
	while ( pITask )
	{
		ITask *pNextITask = ITask::GetITaskFromNode( pITask->listDNode.GetNext() );
		pITask->RwAudioCoreTimer( mSystemTimerPeriod );
		pITask = pNextITask;
	}
	mTimerManager.ExecuteTimers( TimerClient::STAGE_BEFORE_EVENTS );
	unsigned int timerTicks = GetCpuTicks() - start;
	Unlock();
	start = GetCpuTicks();
	UpdateExpellingVoices();
	mExpelVoicesCpuTicks = GetCpuTicks() - start;
	Lock();
	start = GetCpuTicks();
	Command *pCommand = ( Command * )mpCommandBuffer;
	Command *pEndCommand = ( Command * )( mpCommandBuffer + mCommandIndex );
	while ( pCommand < pEndCommand )
	{
		int size = pCommand->handler( pCommand );
		pCommand = ( Command * )( ( char * )pCommand + size );
	}
	if ( mCommandIndex > mCommandBufferHighWater )
	{
		mCommandBufferHighWater = mCommandIndex;
	}
	mCommandIndex = 0;
	mCommandTimeStamp++;
	mCommandExecutionCpuTicks = GetCpuTicks() - start;
	Unlock();
	Lock();
	start = GetCpuTicks();
	mTimerManager.ExecuteTimers( TimerClient::STAGE_BEFORE_PROCESS );
	mTimerManager.Defragment();
	mTimerExecutionCpuTicks = timerTicks + ( GetCpuTicks() - start );
	Unlock();
}

bool System::IsMutexVectoredToCsis()
{
	if ( !mMutexLockFn )
	{
		return false;
	}
	else
	{
		return true;
	}
}

bool System::CommandBufferEmpty()
{
	if ( mCommandIndex != 0 )
	{
		return false;
	}
	return true;
}

void *System::Alloc( unsigned int size, const char *name, unsigned int alignment, EA::Allocator::ICoreAllocator *pAllocator )
{
	if ( !pAllocator )
	{
		pAllocator = mpAllocator;
	}
	void *p = pAllocator->Alloc( size, name, MEM_PERM, alignment );
	return p;
}

void System::Free( void *p, EA::Allocator::ICoreAllocator *pAllocator )
{
	if ( !pAllocator )
	{
		pAllocator = mpAllocator;
	}
	pAllocator->Free( p );
}

void System::SetJobScheduler( EA::Jobs::JobScheduler *pJobScheduler )
{
	mpJobScheduler = pJobScheduler;
}

void System::SetAssertHandler( bool ( *pAssertHandler )( const char *message ) )
{
	mpAssertHandler = pAssertHandler;
}

}
}
}
