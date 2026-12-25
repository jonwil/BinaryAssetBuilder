#pragma once

#include <new>
#include <coreallocator/icoreallocator_interface.h>
#include <eathread/eathread.h>

#include "rw/audio/core/util.h"
#include "rw/audio/core/list.h"
#include "rw/audio/core/collection.h"
#include "rw/audio/core/timermanager.h"

namespace EA
{
namespace Thread
{

class Futex;

}

namespace Jobs
{

class JobScheduler;

}
}

namespace rw
{
namespace audio
{
namespace core
{

class StackAllocator;
class PlugIn;
class PlugInRegistry;
class DecoderRegistry;
class EncoderRegistry;
class ObjectRegistry;
class Voice;

struct Command
{
	int ( *handler )( Command *pCommand );
	void *pObject;
};

struct VoiceListNode
{
	Voice *pVoice;
	unsigned int size;
};

class System
{
public:
	enum DEBUGFEATURE
	{
		DEBUGFEATURE_ASSERTONMEMORYALLOCATION,
		DEBUGFEATURE_ASSERTONFEEDBACKLOOP,
		DEBUGFEATURE_ASSERTONINVALIDSAMPLEDATA,
		DEBUGFEATURE_ASSERTONINVALIDPARAMETERS,
		DEBUGFEATURE_PRINTWARNINGS,
		DEBUGFEATURE_ASSERTONINVALIDAEMSPLAYERINPUTS,
		DEBUGFEATURE_MAX
	};

	void EnableDebugFeature( DEBUGFEATURE feature );
	void EnableAllDebugFeatures();
	void DisableAllDebugFeatures();

	static System *CreateInstance( EA::Allocator::ICoreAllocator *pAllocator, int commandBufferSize );
	int GetCommandBufferHighWater();
	void SetJobScheduler( EA::Jobs::JobScheduler *pJobScheduler );
	void SetThreadProcessor( int processor );
	void SetRwAudioCoreThreadId( void *pThreadId );
	void *GetRwAudioCoreThreadId();
	void SetAssertHandler( bool ( *pAssertHandler )( const char *message ) );
	static System *GetInstance()
	{
		return spInstance;
	}

	void Release();
	DecoderRegistry *GetDecoderRegistry();
	EncoderRegistry *GetEncoderRegistry();
	void Lock();
	void Unlock();
	bool IsLocked();

	typedef unsigned int CommandTimeStamp;

	bool IsMutexVectoredToCsis();

	Command *GetCommandSlot( int size )
	{
		Command *pCommand = ( Command * )( mpCommandBuffer + mCommandIndex );
		mCommandIndex += size;
		return pCommand;
	}

	CommandTimeStamp GetCommandTimeStamp()
	{
		return mCommandTimeStamp;
	}

	template <typename T, typename C> static void HandlerGetThis( Command *pCommand, T **ppObject, C **ppCommand )
	{
		*ppObject = ( T * )pCommand->pObject;
		*ppCommand = ( C * )pCommand;
	}

	void SetHandler( int ( *handler )( Command *pCommand ), void *pObject )
	{
		Command *pCommand = GetCommandSlot( sizeof( Command ) );
		pCommand->handler = handler;
		pCommand->pObject = pObject;
	}

	void ExecuteCommandsLock();
	void ExecuteCommandsUnlock();
	void AddRef();
	void DecRef();
	void ExecuteCommands();
	void *Alloc( unsigned int size, const char *name, unsigned int alignment, EA::Allocator::ICoreAllocator *pAllocator = 0 );
	void Free( void *p, EA::Allocator::ICoreAllocator *pAllocator = 0 );

	template <typename T> void Delete( T pObject, EA::Allocator::ICoreAllocator *pAllocator = 0 )
	{
		Free( pObject, pAllocator );
	}

	template <typename T> __forceinline void New( T **ppObject, unsigned int size, unsigned int alignment )
	{
		size = size ? size : sizeof( T );
		*ppObject = ( T * )Alloc( size, 0, alignment );
		if ( !*ppObject )
		{
			return;
		}
		*ppObject = new( *ppObject ) T;
	}

	enum PhysicalMemoryFlags
	{
		PHYSICAL_READONLY = 0x00000002,
		PHYSICAL_READWRITE = 0x00000004,
		PHYSICAL_WRITECOMBINE = 0x00000400,
		PHYSICAL_PAGE_64KB = 0x20000000,
		PHYSICAL_PAGE_16MB = 0x80000000
	};

	typedef void *( *PhysicalAllocCallback )( size_t size, size_t alignment, unsigned int flags, const char *name );
	typedef void ( *PhysicalFreeCallback )( void *p );

private:
	friend class Voice;

	StackAllocator *mpStackAllocator;
	void ( *mpAssertImplementation )( System *pSystem, const char *expression, const char *message, const char *file, int line );

	System();
	void InitObjectRegistry();
	void ReleaseObjectRegistry();

	static int ReleaseHandler( Command *pCommand );
	int GetProcessorsCount();
	int GetRefCount();
	bool CommandBufferEmpty();
	void UpdateExpellingVoices();

	double mSystemTime;
	ListDStack mExpelledVoiceList;
	static System *spInstance;
	EA::Allocator::ICoreAllocator *mpAllocator;
	PhysicalAllocCallback mpPhysicalAlloc;
	PhysicalFreeCallback mpPhysicalFree;
	char *mpCommandBuffer;
	PlugIn *mpMasteringSubMix;
	PlugInRegistry *mpPlugInRegistry;
	DecoderRegistry *mpDecoderRegistry;
	EncoderRegistry *mpEncoderRegistry;
	EA::Jobs::JobScheduler *mpJobScheduler;
	bool ( *mMutexIsLockedFn )();
	void ( *mMutexLockFn )();
	void ( *mMutexUnlockFn )();
	EA::Thread::Futex *mpExecuteCommandsMutex;
	EA::Thread::Futex *mpMutex;
	EA::Thread::ThreadId *mpLockThreadId;
	EA::Thread::ThreadId *mpRwAudioCoreThreadId;
	VoiceListNode *mpVoiceListNodes;
	TimerManager mTimerManager;
	ListDStack mTimerList;
	bool ( *mpAssertHandler )( const char *message );
	unsigned char ( *mGetCsisLibraryType )();
	ObjectRegistry *mpObjectIdRegistry;
	unsigned int mCommandBufferSize;
	unsigned int mCommandIndex;
	unsigned int mCommandBufferHighWater;
	float mSystemTimerPeriod;
	float mSampleRate;
	float mCpuFrequency;
	float mCpuLoadLimit;
	unsigned int mMixerCpuTicks;
	unsigned int mCommandExecutionCpuTicks;
	unsigned int mTimerExecutionCpuTicks;
	unsigned int mLoadBalancerCpuTicks;
	unsigned int mExpelVoicesCpuTicks;
	unsigned int mPluginCacheSize;
	CommandTimeStamp mCommandTimeStamp;
	volatile int mRefCount;
	int mThreadPriority;
	unsigned int mThreadStackSize;
	unsigned short mNumActiveVoices;
	unsigned short mMaxActiveVoices;
	unsigned char mCommandsExecuting;
	unsigned char mMutexLockAttempted;
	unsigned char mProcessor;
	unsigned char mDebugFeatures[DEBUGFEATURE_MAX];
};

}
}
}
