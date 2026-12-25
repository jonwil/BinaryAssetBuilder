#pragma once

#include <eathread/eathread.h>
#include <eathread/eathread_atomic.h>

struct EAThreadDynamicData
{
	~EAThreadDynamicData();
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

class Thread
{
protected:
	static RunnableFunctionUserWrapper sGlobalRunnableFunctionUserWrapper;
	static RunnableClassUserWrapper sGlobalRunnableClassUserWrapper;
	static int sDefaultProcessor;
};

}
}
