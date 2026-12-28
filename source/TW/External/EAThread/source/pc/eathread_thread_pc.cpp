#include <eathread/eathread_thread.h>
#include <windows.h>
#include <string.h>
#include <process.h>
#include <new>

namespace EA
{
namespace Thread
{

#ifdef EA_VIEWER_RA3
const size_t kMaxThreadDynamicDataCount = 128;
#else
const size_t kMaxThreadDynamicDataCount = 32;
#endif

char gThreadDynamicData[kMaxThreadDynamicDataCount][sizeof( EAThreadDynamicData )];

void SetCurrentThreadHandle( HANDLE hThread, bool bDynamic );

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

EAThreadDynamicData *AllocateThreadDynamicData()
{
	for ( size_t i = 0; i < kMaxThreadDynamicDataCount; i++ )
	{
		if ( gThreadDynamicDataAllocated[i].SetValueConditional( 1, 0 ) )
		{
			return (EAThreadDynamicData *)gThreadDynamicData[i];
		}
	}
	return new EAThreadDynamicData;
}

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

EAThreadDynamicData::EAThreadDynamicData()
	: mhThread( 0 ), mnThreadId( 0 ), mnStatus( EA::Thread::Thread::kStatusNone ), mnReturnValue( 0 ), mpBeginThreadUserWrapper( NULL ), mnRefCount( 0 )
{
}

EAThreadDynamicData::~EAThreadDynamicData()
{
	if ( mhThread )
	{
		CloseHandle( mhThread );
	}
}

void EAThreadDynamicData::AddRef()
{
	mnRefCount.Increment();
}

void EAThreadDynamicData::Release()
{
	if ( mnRefCount.Decrement() == 0 )
	{
		EA::Thread::FreeThreadDynamicData( this );
	}
}

EA::Thread::ThreadParameters::ThreadParameters()
	: mpStack( NULL ), mnStackSize( 0 ), mnPriority( kThreadPriorityDefault ), mnProcessor( kProcessorDefault ), mbDisablePriorityBoost( false ), mpName( "" )
{
}

EA::Thread::RunnableFunctionUserWrapper EA::Thread::Thread::GetGlobalRunnableFunctionUserWrapper()
{
	return sGlobalRunnableFunctionUserWrapper;
}

void EA::Thread::Thread::SetGlobalRunnableFunctionUserWrapper( RunnableFunctionUserWrapper pUserWrapper )
{
	if ( sGlobalRunnableFunctionUserWrapper )
	{
		EAT_ASSERT( false );
	}
	else
	{
		sGlobalRunnableFunctionUserWrapper = pUserWrapper;
	}
}

EA::Thread::RunnableClassUserWrapper EA::Thread::Thread::GetGlobalRunnableClassUserWrapper()
{
	return sGlobalRunnableClassUserWrapper;
}

void EA::Thread::Thread::SetGlobalRunnableClassUserWrapper( RunnableClassUserWrapper pUserWrapper )
{
	if ( sGlobalRunnableClassUserWrapper )
	{
		EAT_ASSERT( false );
	}
	else
	{
		sGlobalRunnableClassUserWrapper = pUserWrapper;
	}
}

EA::Thread::Thread::Thread()
{
	mThreadData.mpData = NULL;
}

EA::Thread::Thread::Thread( const Thread &t ) : mThreadData( t.mThreadData )
{
#ifdef EA_VIEWER_ORIGINAL
	// SDK bug: a thread that has not started has a null data pointer.
	mThreadData.mpData->mnRefCount.Increment();
#else
	if ( mThreadData.mpData )
		mThreadData.mpData->AddRef();
#endif
}

EA::Thread::Thread &EA::Thread::Thread::operator=( const Thread &t )
{
#ifdef EA_VIEWER_ORIGINAL
	// SDK bug: assignment also drops the old pointer without releasing it.
	mThreadData = t.mThreadData;
	mThreadData.mpData->mnRefCount.Increment();
#else
	if ( t.mThreadData.mpData )
		t.mThreadData.mpData->AddRef();
	if ( mThreadData.mpData )
		mThreadData.mpData->Release();
	mThreadData = t.mThreadData;
#endif
	return *this;
}

EA::Thread::Thread::~Thread()
{
	if ( mThreadData.mpData )
	{
		mThreadData.mpData->Release();
	}
}

struct THREADNAME_INFO
{
	DWORD dwType;
	LPCSTR szName;
	DWORD dwThreadID;
	DWORD dwFlags;
};

static unsigned int __stdcall RunnableFunctionInternal( void *pContext )
{
	EAThreadDynamicData *const pTDD = (EAThreadDynamicData *)pContext;
	EA::Thread::RunnableFunction pFunction = (EA::Thread::RunnableFunction)pTDD->mpStartContext[0];
	void *pCallContext = pTDD->mpStartContext[1];

	EA::Thread::SetCurrentThreadHandle( pTDD->mpStartContext[2], false );
	pTDD->mnStatus = EA::Thread::Thread::kStatusRunning;

	if ( pTDD->mName[0] )
	{
		THREADNAME_INFO info;
		info.dwType = 0x1000;
		info.szName = pTDD->mName;
		info.dwThreadID = pTDD->mnThreadId;
		info.dwFlags = 0;

		__try
		{
			RaiseException( 0x406D1388, 0, sizeof( info ) / sizeof( DWORD ), (ULONG_PTR *)&info );
		}
		__except ( EXCEPTION_CONTINUE_EXECUTION )
		{
		}
	}

	if ( pTDD->mpBeginThreadUserWrapper )
	{
		EA::Thread::RunnableFunctionUserWrapper pWrapperFunction = (EA::Thread::RunnableFunctionUserWrapper)pTDD->mpBeginThreadUserWrapper;
		pTDD->mnReturnValue = pWrapperFunction( pFunction, pCallContext );
	}
	else
	{
		pTDD->mnReturnValue = pFunction( pCallContext );
	}

	const unsigned int nReturnValue = (unsigned int)pTDD->mnReturnValue;
	EA::Thread::SetCurrentThreadHandle( 0, false );
	pTDD->mnStatus = EA::Thread::Thread::kStatusEnded;
	pTDD->Release();
	return nReturnValue;
}

EA::Thread::ThreadId EA::Thread::Thread::Begin( RunnableFunction pFunction, void *pContext, const ThreadParameters *pTP, RunnableFunctionUserWrapper pUserWrapper )
{
	if ( mThreadData.mpData )
	{
		mThreadData.mpData->Release();
	}

	mThreadData.mpData = new( AllocateThreadDynamicData() ) EAThreadDynamicData;
	mThreadData.mpData->AddRef();
	mThreadData.mpData->AddRef();
	mThreadData.mpData->mhThread = 0;
	mThreadData.mpData->mpStartContext[0] = pFunction;
	mThreadData.mpData->mpStartContext[1] = pContext;
	mThreadData.mpData->mpBeginThreadUserWrapper = pUserWrapper;

	const unsigned int nStackSize = pTP ? pTP->mnStackSize : 0;
	mThreadData.mpData->mhThread = (HANDLE)_beginthreadex( NULL, nStackSize, RunnableFunctionInternal, mThreadData.mpData, CREATE_SUSPENDED, &mThreadData.mpData->mnThreadId );

	if ( mThreadData.mpData->mhThread )
	{
		if ( pTP )
		{
			SetName( pTP->mpName );
		}
		mThreadData.mpData->mpStartContext[2] = mThreadData.mpData->mhThread;

		if ( pTP && pTP->mnPriority != kThreadPriorityDefault )
		{
			SetPriority( pTP->mnPriority );
		}

		int nProcessor;

		if ( pTP && pTP->mnProcessor >= 0 )
		{
			nProcessor = pTP->mnProcessor;

			if ( nProcessor == nLastProcessor.GetValue() )
			{
				nLastProcessor.Increment();
			}
		}
		else if ( sDefaultProcessor >= 0 )
		{
			nProcessor = sDefaultProcessor;
		}
		else
		{
			nProcessor = nLastProcessor.Increment();
		}
		SetProcessor( nProcessor );

		ResumeThread( mThreadData.mpData->mhThread );
		return mThreadData.mpData->mhThread;
	}

	mThreadData.mpData->Release();
	mThreadData.mpData->Release();
	mThreadData.mpData = NULL;
	return 0;
}

static unsigned int __stdcall RunnableObjectInternal( void *pContext )
{
	EAThreadDynamicData *const pTDD = (EAThreadDynamicData *)pContext;
	EA::Thread::IRunnable *pRunnable = (EA::Thread::IRunnable *)pTDD->mpStartContext[0];
	void *pCallContext = pTDD->mpStartContext[1];

	EA::Thread::SetCurrentThreadHandle( pTDD->mpStartContext[2], false );
	pTDD->mnStatus = EA::Thread::Thread::kStatusRunning;

	if ( pTDD->mName[0] && pTDD->mhThread )
	{
		THREADNAME_INFO info;
		info.dwType = 0x1000;
		info.szName = pTDD->mName;
		info.dwThreadID = pTDD->mnThreadId;
		info.dwFlags = 0;

		__try
		{
			RaiseException( 0x406D1388, 0, sizeof( info ) / sizeof( DWORD ), (ULONG_PTR *)&info );
		}
		__except ( EXCEPTION_CONTINUE_EXECUTION )
		{
		}
	}

	if ( pTDD->mpBeginThreadUserWrapper )
	{
		EA::Thread::RunnableClassUserWrapper pWrapperClass = (EA::Thread::RunnableClassUserWrapper)pTDD->mpBeginThreadUserWrapper;
		pTDD->mnReturnValue = pWrapperClass( pRunnable, pCallContext );
	}
	else
	{
		pTDD->mnReturnValue = pRunnable->Run( pCallContext );
	}

	const unsigned int nReturnValue = (unsigned int)pTDD->mnReturnValue;
	EA::Thread::SetCurrentThreadHandle( 0, false );
	pTDD->mnStatus = EA::Thread::Thread::kStatusEnded;
	pTDD->Release();
	return nReturnValue;
}

EA::Thread::ThreadId EA::Thread::Thread::Begin( IRunnable *pRunnable, void *pContext, const ThreadParameters *pTP, RunnableClassUserWrapper pUserWrapper )
{
	if ( mThreadData.mpData )
	{
		mThreadData.mpData->Release();
	}

	mThreadData.mpData = new( AllocateThreadDynamicData() ) EAThreadDynamicData;
	mThreadData.mpData->AddRef();
	mThreadData.mpData->AddRef();
	mThreadData.mpData->mhThread = 0;
	mThreadData.mpData->mpStartContext[0] = pRunnable;
	mThreadData.mpData->mpStartContext[1] = pContext;
	mThreadData.mpData->mpBeginThreadUserWrapper = pUserWrapper;

	const unsigned int nStackSize = pTP ? pTP->mnStackSize : 0;
	mThreadData.mpData->mhThread = (HANDLE)_beginthreadex( NULL, nStackSize, RunnableObjectInternal, mThreadData.mpData, CREATE_SUSPENDED, &mThreadData.mpData->mnThreadId );

	if ( mThreadData.mpData->mhThread )
	{
		if ( pTP )
		{
			SetName( pTP->mpName );
		}
		mThreadData.mpData->mpStartContext[2] = mThreadData.mpData->mhThread;

		if ( pTP && pTP->mnPriority != kThreadPriorityDefault )
		{
			SetPriority( pTP->mnPriority );
		}

		int nProcessor;

		if ( pTP && pTP->mnProcessor >= 0 )
		{
			nProcessor = pTP->mnProcessor;

			if ( nProcessor == nLastProcessor.GetValue() )
			{
				nLastProcessor.Increment();
			}
		}
		else if ( sDefaultProcessor >= 0 )
		{
			nProcessor = sDefaultProcessor;
		}
		else
		{
			nProcessor = nLastProcessor.Increment();
		}
		SetProcessor( nProcessor );

		ResumeThread( mThreadData.mpData->mhThread );
		return mThreadData.mpData->mhThread;
	}

	mThreadData.mpData->Release();
	mThreadData.mpData->Release();
	mThreadData.mpData = NULL;
	return 0;
}

EA::Thread::Thread::Status EA::Thread::Thread::WaitForEnd( const ThreadTime &timeoutAbsolute, int *pThreadReturnValue )
{
	if ( mThreadData.mpData )
	{
		if ( mThreadData.mpData->mhThread )
		{
			DWORD timeoutRelative;

			if ( timeoutAbsolute == kTimeoutNone || timeoutAbsolute == kTimeoutImmediate )
			{
				timeoutRelative = timeoutAbsolute;
			}
			else
			{
				const ThreadTime timeCurrent = GetThreadTime();
				timeoutRelative = timeoutAbsolute > timeCurrent ? timeoutAbsolute - timeCurrent : 0;
			}

			const DWORD dw = WaitForSingleObject( mThreadData.mpData->mhThread, timeoutRelative );

			if ( dw == WAIT_TIMEOUT )
			{
				return kStatusRunning;
			}
			CloseHandle( mThreadData.mpData->mhThread );
			mThreadData.mpData->mhThread = 0;
			mThreadData.mpData->mnStatus = kStatusEnded;
		}
		if ( pThreadReturnValue )
		{
			*pThreadReturnValue = mThreadData.mpData->mnReturnValue;
		}
		return kStatusEnded;
	}
	else
	{
		while ( ( !mThreadData.mpData || !mThreadData.mpData->mhThread ) && GetThreadTime() < timeoutAbsolute )
		{
			ThreadSleep( 1 );
		}
		if ( mThreadData.mpData )
		{
			return WaitForEnd( timeoutAbsolute );
		}
	}
	return kStatusNone;
}

EA::Thread::Thread::Status EA::Thread::Thread::GetStatus( int *pThreadReturnValue ) const
{
	if ( mThreadData.mpData )
	{
		if ( mThreadData.mpData->mhThread )
		{
			DWORD dwExitStatus;

			if ( GetExitCodeThread( mThreadData.mpData->mhThread, &dwExitStatus ) )
			{
				if ( dwExitStatus == STILL_ACTIVE )
				{
					return kStatusRunning;
				}
				CloseHandle( mThreadData.mpData->mhThread );
				mThreadData.mpData->mhThread = 0;
			}
		}
		if ( pThreadReturnValue )
		{
			*pThreadReturnValue = mThreadData.mpData->mnReturnValue;
		}
		mThreadData.mpData->mnStatus = kStatusEnded;
		return kStatusEnded;
	}
	return kStatusNone;
}

EA::Thread::ThreadId EA::Thread::Thread::GetId() const
{
	if ( mThreadData.mpData )
	{
		return mThreadData.mpData->mhThread;
	}
	return kThreadIdInvalid;
}

int EA::Thread::Thread::GetPriority() const
{
	if ( mThreadData.mpData )
	{
		const int nPriority = ::GetThreadPriority( mThreadData.mpData->mhThread );
		return kThreadPriorityDefault + ( nPriority - THREAD_PRIORITY_NORMAL );
	}
	return kThreadPriorityUnknown;
}

bool EA::Thread::Thread::SetPriority( int nPriority )
{
	if ( mThreadData.mpData )
	{
		int nNewPriority = THREAD_PRIORITY_NORMAL + ( nPriority - kThreadPriorityDefault );
		bool result = ::SetThreadPriority( mThreadData.mpData->mhThread, nNewPriority ) != 0;

		while ( !result )
		{
			if ( nNewPriority >= THREAD_PRIORITY_TIME_CRITICAL )
			{
				return ::SetThreadPriority( mThreadData.mpData->mhThread, THREAD_PRIORITY_TIME_CRITICAL ) != 0;
			}
			if ( nNewPriority <= THREAD_PRIORITY_IDLE )
			{
				return ::SetThreadPriority( mThreadData.mpData->mhThread, THREAD_PRIORITY_IDLE ) != 0;
			}
			result = ::SetThreadPriority( mThreadData.mpData->mhThread, nNewPriority ) != 0;
			nNewPriority++;
		}
		return result;
	}
	return false;
}

void EA::Thread::Thread::SetProcessor( int nProcessor )
{
	if ( mThreadData.mpData )
	{
		static AtomicInt32 nProcessorCount = 0;

		if ( nProcessorCount.GetValue() == 0 )
		{
			SYSTEM_INFO systemInfo;
			memset( &systemInfo, 0, sizeof( systemInfo ) );
			GetSystemInfo( &systemInfo );
			nProcessorCount.SetValue( (int)systemInfo.dwNumberOfProcessors );
		}

		if ( nProcessor < 0 )
		{
			nProcessor = MAXIMUM_PROCESSORS;
		}
		else if ( nProcessor >= nProcessorCount.GetValue() )
		{
			nProcessor %= nProcessorCount.GetValue();
		}
		SetThreadIdealProcessor( mThreadData.mpData->mhThread, (DWORD)nProcessor );
	}
}

void EA::Thread::Thread::Wake()
{
	struct ThreadWake
	{
		static void WINAPI Empty( ULONG_PTR )
		{
		}
	};

	if ( mThreadData.mpData && mThreadData.mpData->mhThread )
	{
		QueueUserAPC( ThreadWake::Empty, mThreadData.mpData->mhThread, 0 );
	}
}

const char *EA::Thread::Thread::GetName() const
{
	if ( mThreadData.mpData )
	{
		return mThreadData.mpData->mName;
	}
	return "";
}

void EA::Thread::Thread::SetName( const char *pName )
{
	if ( mThreadData.mpData && pName )
	{
		strncpy( mThreadData.mpData->mName, pName, sizeof( mThreadData.mpData->mName ) );
		mThreadData.mpData->mName[sizeof( mThreadData.mpData->mName ) - 1] = 0;

		if ( mThreadData.mpData->mhThread )
		{
			THREADNAME_INFO info;
			info.dwType = 0x1000;
			info.szName = mThreadData.mpData->mName;
			info.dwThreadID = mThreadData.mpData->mnThreadId;
			info.dwFlags = 0;

			__try
			{
				RaiseException( 0x406D1388, 0, sizeof( info ) / sizeof( DWORD ), (ULONG_PTR *)&info );
			}
			__except ( EXCEPTION_CONTINUE_EXECUTION )
			{
			}
		}
	}
}

EA::Thread::Thread *EA::Thread::ThreadFactory::CreateThread()
{
	return new Thread;
}

void EA::Thread::ThreadFactory::DestroyThread( Thread *pThread )
{
	delete pThread;
}

unsigned int EA::Thread::ThreadFactory::GetThreadSize()
{
	return sizeof( Thread );
}

EA::Thread::Thread *EA::Thread::ThreadFactory::ConstructThread( void *pMemory )
{
	return new( pMemory ) Thread;
}

void EA::Thread::ThreadFactory::DestructThread( Thread *pThread )
{
	pThread->~Thread();
}
