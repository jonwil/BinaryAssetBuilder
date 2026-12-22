#include <eathread/eathread_thread.h>
#include <windows.h>
#include <new>

namespace EA
{
namespace Thread
{

const size_t kMaxThreadDynamicDataCount = 128;

char gThreadDynamicData[kMaxThreadDynamicDataCount][sizeof( EAThreadDynamicData )];

}
}

EA::Thread::RunnableFunctionUserWrapper EA::Thread::Thread::sGlobalRunnableFunctionUserWrapper = NULL;
EA::Thread::RunnableClassUserWrapper EA::Thread::Thread::sGlobalRunnableClassUserWrapper = NULL;
int EA::Thread::Thread::sDefaultProcessor = kProcessorAny;

namespace EA
{
namespace Thread
{

static AtomicInt32 nLastProcessor = 0;

AtomicInt32 gThreadDynamicDataAllocated[kMaxThreadDynamicDataCount];

void FreeThreadDynamicData( EAThreadDynamicData *pEAThreadDynamicData )
{
	if ( pEAThreadDynamicData >= (EAThreadDynamicData *)gThreadDynamicData && pEAThreadDynamicData < (EAThreadDynamicData *)gThreadDynamicData + kMaxThreadDynamicDataCount )
	{
		gThreadDynamicDataAllocated[pEAThreadDynamicData - (EAThreadDynamicData *)gThreadDynamicData].SetValue( 0 );
		pEAThreadDynamicData->~EAThreadDynamicData();
	}
	else
	{
		delete pEAThreadDynamicData;
	}
}

EAThreadDynamicData *FindThreadDynamicData( ThreadId threadId )
{
	for ( size_t i = 0; i < kMaxThreadDynamicDataCount; i++ )
	{
		EAThreadDynamicData *const pTDD = (EAThreadDynamicData *)gThreadDynamicData[i];

		if ( pTDD->mhThread == threadId )
		{
			return pTDD;
		}
	}
	return NULL;
}

}
}

EAThreadDynamicData::~EAThreadDynamicData()
{
	if ( mhThread )
	{
		CloseHandle( mhThread );
	}
}

void EAThreadDynamicData::Release()
{
	if ( mnRefCount.Decrement() == 0 )
	{
		EA::Thread::FreeThreadDynamicData( this );
	}
}
