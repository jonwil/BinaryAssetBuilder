#pragma once

#include <new>
#include <coreallocator/icoreallocator_interface.h>
#include "rw/audio/core/private/pbase.h"
#include "rw/audio/core/private/linklist.h"
#include "rw/audio/core/private/collection.h"

#include <eathread/eathread.h>

namespace EA
{
namespace Thread
{

class Mutex;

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
class Profiler;
class Voice;

class ITask
{
public:
	virtual ~ITask()
	{
	}

	virtual void RwAudioCoreTimer( float deltaTime ) = 0;

	ListDNode listDNode;

	static ITask *GetITaskFromNode( ListDNode *pNode )
	{
		return RWAC_LISTNODE_OBJECT( pNode, ITask, listDNode );
	}
};

class TimerClient
{
public:
	enum TimerStage
	{
		STAGE_BEFORE_EVENTS,
		STAGE_BEFORE_PROCESS,
		STAGE_AFTER_PROCESS,
		STAGE_MAX,
		STAGE_NONE
	};

	TimerClient();
	~TimerClient();

	typedef void ( *CallBackFunc )( void *pContext, float deltaTime );

	void SetCallback( CallBackFunc pCallback )
	{
		mpCallback = pCallback;
	}

	void SetContext( void *pContext )
	{
		mpContext = pContext;
	}

private:
	friend class TimerManager;

	Collection::ItemHandle mItemHandle;
	CallBackFunc mpCallback;
	void *mpContext;
	TimerStage mStage;
};

class TimerManager
{
public:
	TimerManager();

	void SetTimerPeriod( float timerPeriod )
	{
		mTimerPeriod = timerPeriod;
	}

	float GetTimerPeriod()
	{
		return mTimerPeriod;
	}

	void ExecuteTimers( TimerClient::TimerStage stage );
	bool AddTimerClient( TimerClient *pClient, TimerClient::TimerStage stage );
	void RemoveTimerClient( TimerClient *pClient );
	void Defragment();
	void Release();

	~TimerManager()
	{
	}

private:
	Collection mTimerCollection[TimerClient::STAGE_MAX];
	float mTimerPeriod;
	TimerClient *mpClientIterator;
	TimerClient::TimerStage mDeferredRemovalStage;
	Collection::ItemNode *mpDeferredRemovalNode;
};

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

	bool IsDebugFeatureEnabled( DEBUGFEATURE feature )
	{
		return mDebugFeatures[feature] != 0;
	}

	void EnableDebugFeature( DEBUGFEATURE feature );
	void DisableDebugFeature( DEBUGFEATURE feature );
	void EnableAllDebugFeatures();
	void DisableAllDebugFeatures();

	static const unsigned char COMMAND_ALIGNMENT = 8;

	static System *CreateInstance( EA::Allocator::ICoreAllocator *pAllocator, int commandBufferSize );
	int GetCommandBufferHighWater();
	void SetJobScheduler( EA::Jobs::JobScheduler *pJobScheduler );

	EA::Jobs::JobScheduler *GetJobScheduler()
	{
		return mpJobScheduler;
	}

	void SetThreadProcessor( int processor );

	int GetThreadProcessor()
	{
		return mProcessor;
	}

	void SetThreadPriority( int priority )
	{
		mThreadPriority = priority;
	}

	int GetThreadPriority()
	{
		return mThreadPriority;
	}

	void SetRwAudioCoreThreadId( void *pThreadId );
	void *GetRwAudioCoreThreadId();

	void SetCpuLoadLimit( float cpuLoadLimit )
	{
		mCpuLoadLimit = cpuLoadLimit;
	}

	void SetAssertHandler( bool ( *pAssertHandler )( const char *message ) );

	void Assert( const char *expression, const char *message, const char *file, int line )
	{
		mpAssertImplementation( this, expression, message, file, line );
	}

	static System *GetInstance();
	void Release();
	void RegisterStandardRunTime();
	void SetMasteringSubMix( PlugIn *pSubMix );
	PlugIn *GetMasteringSubMix();
	PlugInRegistry *GetPlugInRegistry();
	DecoderRegistry *GetDecoderRegistry();
	EncoderRegistry *GetEncoderRegistry();
	Profiler *GetProfiler();
	void Lock();
	void Unlock();
	bool IsLocked();
	void AddTimer( ITask *pTask );
	void RemoveTimer( ITask *pTask );
	void AddTimerClient( TimerClient *pClient, TimerClient::TimerStage stage );
	void RemoveTimerClient( TimerClient *pClient );

	double GetTime()
	{
		return mSystemTime;
	}

	typedef unsigned int CommandTimeStamp;

	CommandTimeStamp GetCommandTimeStamp()
	{
		return mCommandTimeStamp;
	}

	bool IsCommandComplete( CommandTimeStamp timeStamp );
	float GetMixerCpu();

	void SetMixerCpuCycles( unsigned int cycles )
	{
		mMixerCpuCycles = cycles;
	}

	void VectorToCsisMutex();
	bool IsMutexVectoredToCsis();

	void AdvanceTime()
	{
		mSystemTime += mSystemTimerPeriod;
	}

	void SetSampleRate( float sampleRate )
	{
		mSampleRate = sampleRate;
	}

	float GetSampleRate()
	{
		return mSampleRate;
	}

	Command *GetCommandSlot( int size )
	{
		Command *pCommand = ( Command * )( mpCommandBuffer + mCommandIndex );
		mCommandIndex += size;
		return pCommand;
	}

	void ExecuteCommandsLock();
	void ExecuteCommandsUnlock();
	void AddRef();
	void DecRef();
	void ExecuteCommands();

	void SetHandler( int ( *handler )( Command *pCommand ), void *pObject )
	{
		Command *pCommand = GetCommandSlot( sizeof( Command ) );
		pCommand->handler = handler;
		pCommand->pObject = pObject;
	}

	template <typename T, typename C> static void HandlerGetThis( Command *pCommand, T **ppObject, C **ppCommand )
	{
		*ppObject = ( T * )pCommand->pObject;
		*ppCommand = ( C * )pCommand;
	}

	void *Alloc( unsigned int size, const char *name, unsigned int alignment, EA::Allocator::ICoreAllocator *pAllocator = 0 );
	void Free( void *p, EA::Allocator::ICoreAllocator *pAllocator = 0 );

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

	template <typename T> void Delete( T pObject, EA::Allocator::ICoreAllocator *pAllocator = 0 )
	{
		Free( pObject, pAllocator );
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

	void SetPhysicalAllocators( PhysicalAllocCallback pPhysicalAlloc, PhysicalFreeCallback pPhysicalFree );

	StackAllocator *GetStackAllocator()
	{
		return mpStackAllocator;
	}

	VoiceListNode *GetVoiceListNodes()
	{
		return mpVoiceListNodes;
	}

	int GetNumActiveVoices()
	{
		return mNumActiveVoices;
	}

	void *PhysicalAlloc( size_t size, size_t alignment, unsigned int flags, const char *name );
	void PhysicalFree( void *p );
	static void *DefaultPhysicalAlloc( size_t size, size_t alignment, unsigned int flags, const char *name );
	static void DefaultPhysicalFree( void *p );
	void InitStackAllocator();
	static void AssertImplementation( System *pSystem, const char *expression, const char *message, const char *file, int line );

	void SetCpuFrequency( float cpuFrequency )
	{
		mCpuFrequency = cpuFrequency;
	}

	float GetCpuFrequency()
	{
		return mCpuFrequency;
	}

private:
	friend class Voice;

	StackAllocator *mpStackAllocator;
	void ( *mpAssertImplementation )( System *pSystem, const char *expression, const char *message, const char *file, int line );

	System();
	System( const System & )
	{
	}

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
	Profiler *mpProfiler;
	EA::Jobs::JobScheduler *mpJobScheduler;
	bool ( *mMutexIsLockedFn )();
	void ( *mMutexLockFn )();
	void ( *mMutexUnlockFn )();
	EA::Thread::Mutex *mpExecuteCommandsMutex;
	EA::Thread::Mutex *mpMutex;
	EA::Thread::ThreadId *mpLockThreadId;
	EA::Thread::ThreadId *mpRwAudioCoreThreadId;
	VoiceListNode *mpVoiceListNodes;
	ListDStack mTimerList;
	TimerManager mTimerManager;
	bool ( *mpAssertHandler )( const char *message );
	unsigned char ( *mGetCsisLibraryType )();
	int mCommandBufferSize;
	int mCommandIndex;
	int mCommandBufferHighWater;
	float mSystemTimerPeriod;
	float mSampleRate;
	float mCpuFrequency;
	float mCpuLoadLimit;
	unsigned int mMixerCpuCycles;
	CommandTimeStamp mCommandTimeStamp;
	volatile int mRefCount;
	int mThreadPriority;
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
