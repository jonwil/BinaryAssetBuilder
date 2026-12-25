#include <eathread/eathread.h>
#include <eathread/eathread_thread.h>
#include <windows.h>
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
		kDynamicThreadArraySize = 128
	};

	HANDLE mDynamicThreadArray[kDynamicThreadArraySize];
	CRITICAL_SECTION mCriticalSection;

	DynamicThreadArray()
	{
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
