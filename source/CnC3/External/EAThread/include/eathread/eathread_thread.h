#pragma once

#include <eathread/eathread.h>
#include <eathread/eathread_atomic.h>

struct EAThreadDynamicData
{
	EAThreadDynamicData();
	~EAThreadDynamicData();
	void AddRef();
	void Release();

	void *mhThread;
	unsigned int mnThreadId;
	int mnStatus;
	int mnReturnValue;
	void *mpStartContext[3];
	void *mpBeginThreadUserWrapper;
	EA::Thread::AtomicInt32 mnRefCount;
	char mName[64];
};

namespace EA
{
namespace Thread
{

typedef int ( *RunnableFunction )( void *pContext );

struct IRunnable
{
	virtual ~IRunnable()
	{
	}

	virtual int Run( void *pContext = 0 ) = 0;
};

typedef int ( *RunnableFunctionUserWrapper )( RunnableFunction pRunnableFunction, void *pContext );
typedef int ( *RunnableClassUserWrapper )( IRunnable *pRunnable, void *pContext );

struct ThreadParameters
{
	void *mpStack;
	unsigned int mnStackSize;
	int mnPriority;
	int mnProcessor;
	bool mbDisablePriorityBoost;
	const char *mpName;

	ThreadParameters();
};

struct ThreadData
{
	EAThreadDynamicData *mpData;
};

class Thread
{
public:
	enum Status
	{
		kStatusNone,
		kStatusRunning,
		kStatusEnded
	};

	Thread();
	Thread( const Thread &t );
	Thread &operator=( const Thread &t );
	~Thread();

	static RunnableFunctionUserWrapper GetGlobalRunnableFunctionUserWrapper();
	static void SetGlobalRunnableFunctionUserWrapper( RunnableFunctionUserWrapper pUserWrapper );
	static RunnableClassUserWrapper GetGlobalRunnableClassUserWrapper();
	static void SetGlobalRunnableClassUserWrapper( RunnableClassUserWrapper pUserWrapper );

	ThreadId Begin( RunnableFunction pFunction, void *pContext = 0, const ThreadParameters *pTP = 0, RunnableFunctionUserWrapper pUserWrapper = GetGlobalRunnableFunctionUserWrapper() );
	ThreadId Begin( IRunnable *pRunnable, void *pContext = 0, const ThreadParameters *pTP = 0, RunnableClassUserWrapper pUserWrapper = GetGlobalRunnableClassUserWrapper() );

	Status WaitForEnd( const ThreadTime &timeoutAbsolute = kTimeoutNone, int *pThreadReturnValue = 0 );
	Status GetStatus( int *pThreadReturnValue = 0 ) const;
	ThreadId GetId() const;
	int GetPriority() const;
	bool SetPriority( int nPriority );
	void SetProcessor( int nProcessor );
	void Wake();
	const char *GetName() const;
	void SetName( const char *pName );

protected:
	static RunnableFunctionUserWrapper sGlobalRunnableFunctionUserWrapper;
	static RunnableClassUserWrapper sGlobalRunnableClassUserWrapper;
	static int sDefaultProcessor;

	ThreadData mThreadData;
};

class ThreadFactory
{
public:
	static Thread *CreateThread();
	static void DestroyThread( Thread *pThread );
	static unsigned int GetThreadSize();
	static Thread *ConstructThread( void *pMemory );
	static void DestructThread( Thread *pThread );
};

}
}
