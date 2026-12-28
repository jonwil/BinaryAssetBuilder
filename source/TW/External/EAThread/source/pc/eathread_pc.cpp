#include <eathread/eathread.h>
#include <eathread/eathread_thread.h>
#include <windows.h>
#include <string.h>
#include <process.h>
#include <new>

namespace EA
{
namespace Thread
{

AssertionFailureFunction gpAssertionFailureFunction = NULL;
void *gpAssertionFailureContext = NULL;

EAThreadDynamicData *FindThreadDynamicData( ThreadId threadId );

// The handles of the threads the user did not start through EAThread, which GetThreadId duplicated
// for them: each is closed when its thread has ended.
struct DynamicThreadArray
{
	enum
	{
		kDynamicThreadArraySize = 16
	};

	HANDLE mDynamicThreadArray[kDynamicThreadArraySize];
	CRITICAL_SECTION mCriticalSection;

	DynamicThreadArray()
	{
		memset( mDynamicThreadArray, 0, sizeof( mDynamicThreadArray ) );
		InitializeCriticalSection( &mCriticalSection );
	}

	~DynamicThreadArray()
	{
		CheckDynamicThreadArray( true );
		DeleteCriticalSection( &mCriticalSection );
	}

	void CheckDynamicThreadArray( bool bCloseAll );
	void AddDynamicThreadHandle( HANDLE hThread, bool bAdd );
};

void DynamicThreadArray::CheckDynamicThreadArray( bool bCloseAll )
{
	EnterCriticalSection( &mCriticalSection );

	for ( size_t i = 0; i < kDynamicThreadArraySize; i++ )
	{
		if ( mDynamicThreadArray[i] )
		{
			DWORD dwExitCode = 0;

			if ( bCloseAll || !GetExitCodeThread( mDynamicThreadArray[i], &dwExitCode ) || dwExitCode != STILL_ACTIVE )
			{
				CloseHandle( mDynamicThreadArray[i] );
				mDynamicThreadArray[i] = 0;
			}
		}
	}
	LeaveCriticalSection( &mCriticalSection );
}

void DynamicThreadArray::AddDynamicThreadHandle( HANDLE hThread, bool bAdd )
{
	if ( hThread )
	{
		EnterCriticalSection( &mCriticalSection );

		if ( bAdd )
		{
			for ( size_t i = 0; i < kDynamicThreadArraySize; i++ )
			{
				if ( mDynamicThreadArray[i] == 0 )
				{
					mDynamicThreadArray[i] = hThread;
					hThread = 0;
					break;
				}
			}
			if ( hThread )
			{
				CloseHandle( hThread );
			}
		}
		else
		{
			for ( size_t j = 0; j < kDynamicThreadArraySize; j++ )
			{
				if ( mDynamicThreadArray[j] == hThread )
				{
					CloseHandle( hThread );
					mDynamicThreadArray[j] = 0;
					break;
				}
			}
		}
		LeaveCriticalSection( &mCriticalSection );
	}
}

static DynamicThreadArray sDynamicThreadArray;

static DWORD dwThreadHandleTLS = TLS_OUT_OF_INDEXES;

struct TLSAlloc
{
	TLSAlloc()
	{
		if ( dwThreadHandleTLS == TLS_OUT_OF_INDEXES )
		{
			dwThreadHandleTLS = TlsAlloc();
		}
	}
};

static TLSAlloc sTLSAlloc;

void SetCurrentThreadHandle( HANDLE hThread, bool bDynamic )
{
	if ( dwThreadHandleTLS == TLS_OUT_OF_INDEXES )
	{
		dwThreadHandleTLS = TlsAlloc();
	}
	if ( dwThreadHandleTLS != TLS_OUT_OF_INDEXES )
	{
		sDynamicThreadArray.CheckDynamicThreadArray( false );

		if ( bDynamic )
		{
			if ( hThread )
			{
				sDynamicThreadArray.AddDynamicThreadHandle( hThread, true );
			}
			else
			{
				HANDLE hThreadOld = TlsGetValue( dwThreadHandleTLS );

				if ( hThreadOld )
				{
					sDynamicThreadArray.AddDynamicThreadHandle( hThreadOld, false );
				}
			}
		}
		TlsSetValue( dwThreadHandleTLS, hThread );
	}
}

}
}

EA::Thread::ThreadId EA::Thread::GetThreadId()
{
	if ( dwThreadHandleTLS != TLS_OUT_OF_INDEXES )
	{
		void *const pValue = TlsGetValue( dwThreadHandleTLS );

		if ( pValue )
		{
			return pValue;
		}
	}

	HANDLE hThread;
	HANDLE hThreadPseudo = GetCurrentThread();
	const BOOL bResult = DuplicateHandle( GetCurrentProcess(), hThreadPseudo, GetCurrentProcess(), &hThread, 0, true, DUPLICATE_SAME_ACCESS );

	if ( bResult )
	{
		SetCurrentThreadHandle( hThread, true );
	}
	return hThread;
}

EA::Thread::SysThreadId EA::Thread::GetSysThreadId( ThreadId id )
{
	typedef DWORD ( WINAPI *GetThreadIdFunc )( HANDLE hThread );
#ifdef EA_VIEWER_ORIGINAL
	// SDK bug: the TW viewer pops the five arguments again after the Win32 call.
	typedef LONG ( *NtQueryInformationThreadFunc )( HANDLE hThread, int threadInformationClass, void *pThreadInformation, ULONG threadInformationLength, ULONG *pReturnLength );
#else
	typedef LONG ( WINAPI *NtQueryInformationThreadFunc )( HANDLE hThread, int threadInformationClass, void *pThreadInformation, ULONG threadInformationLength, ULONG *pReturnLength );
#endif

	struct THREAD_BASIC_INFORMATION
	{
		LONG ExitStatus;
		void *TebBaseAddress;
		HANDLE UniqueProcess;
		HANDLE UniqueThread;
		ULONG_PTR AffinityMask;
		LONG Priority;
		LONG BasePriority;
	};

	HMODULE hKernel32 = GetModuleHandleA( "kernel32.dll" );

	if ( hKernel32 )
	{
		GetThreadIdFunc pGetThreadId = (GetThreadIdFunc)GetProcAddress( hKernel32, "GetThreadId" );

		if ( pGetThreadId )
		{
			return pGetThreadId( id );
		}
	}

	HMODULE hNTDLL = GetModuleHandleA( "ntdll.dll" );

	if ( hNTDLL )
	{
		NtQueryInformationThreadFunc pNtQueryInformationThread = (NtQueryInformationThreadFunc)GetProcAddress( hNTDLL, "NtQueryInformationThread" );

		if ( pNtQueryInformationThread )
		{
			THREAD_BASIC_INFORMATION tbi;

			if ( pNtQueryInformationThread( id, 0, &tbi, sizeof( tbi ), NULL ) == 0 )
			{
				return (SysThreadId)(ULONG_PTR)tbi.UniqueThread;
			}
		}
	}
	return 0;
}

int EA::Thread::GetThreadPriority()
{
	const int nPriority = ::GetThreadPriority( GetCurrentThread() );
	return kThreadPriorityDefault + ( nPriority - THREAD_PRIORITY_NORMAL );
}

bool EA::Thread::SetThreadPriority( int nPriority )
{
	int nNewPriority = THREAD_PRIORITY_NORMAL + ( nPriority - kThreadPriorityDefault );
	bool result = ::SetThreadPriority( GetCurrentThread(), nNewPriority ) != 0;
	HANDLE thread = GetCurrentThread();

	while ( !result )
	{
		if ( nNewPriority >= THREAD_PRIORITY_TIME_CRITICAL )
		{
			return ::SetThreadPriority( thread, THREAD_PRIORITY_TIME_CRITICAL ) != 0;
		}
		if ( nNewPriority <= THREAD_PRIORITY_IDLE )
		{
			return ::SetThreadPriority( thread, THREAD_PRIORITY_IDLE ) != 0;
		}
		result = ::SetThreadPriority( thread, nNewPriority ) != 0;
		nNewPriority++;
	}
	return result;
}

void EA::Thread::SetThreadProcessor( int nProcessor )
{
	static int nProcessorCount = 0;

	if ( nProcessorCount == 0 )
	{
		SYSTEM_INFO systemInfo;
		memset( &systemInfo, 0, sizeof( systemInfo ) );
		GetSystemInfo( &systemInfo );
		nProcessorCount = (int)systemInfo.dwNumberOfProcessors;
	}

	if ( nProcessor < 0 )
	{
		nProcessor = MAXIMUM_PROCESSORS;
	}
	else if ( nProcessor >= nProcessorCount )
	{
		nProcessor %= nProcessorCount;
	}
	SetThreadIdealProcessor( GetCurrentThread(), (DWORD)nProcessor );
}

void EA::Thread::ThreadSleep( const ThreadTime &timeRelative )
{
	SleepEx( timeRelative, true );
}

void EA::Thread::ThreadEnd( int threadReturnValue )
{
	EAThreadDynamicData *const pTDD = FindThreadDynamicData( GetThreadId() );

	if ( pTDD )
	{
		pTDD->mnReturnValue = threadReturnValue;
		pTDD->Release();
	}
	SetCurrentThreadHandle( 0, true );
	_endthreadex( (unsigned int)threadReturnValue );
}

EA::Thread::ThreadTime EA::Thread::GetThreadTime()
{
	return (ThreadTime)GetTickCount();
}

void EA::Thread::SetAssertionFailureFunction( AssertionFailureFunction pAssertionFailureFunction, void *pContext )
{
	gpAssertionFailureFunction = pAssertionFailureFunction;
	gpAssertionFailureContext = pContext;
}

void EA::Thread::AssertionFailure( const char *pExpression )
{
	if ( gpAssertionFailureFunction )
	{
		gpAssertionFailureFunction( pExpression, gpAssertionFailureContext );
	}
}
