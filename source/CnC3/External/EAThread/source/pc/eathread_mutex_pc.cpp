#include <eathread/eathread_mutex.h>
#include <windows.h>
#include <string.h>
#include <new.h>

// windows.h names CreateMutex as CreateMutexA or CreateMutexW.
#ifdef CreateMutex
#undef CreateMutex
#endif

EAMutexData::EAMutexData() : mnLockCount( 0 ), mbIntraProcess( true ), mThreadId( 0 )
{
	memset( &mData, 0, sizeof( mData ) );
}

EA::Thread::MutexParameters::MutexParameters( bool bIntraProcess, const char *pName ) : mbIntraProcess( bIntraProcess )
{
	if ( pName )
	{
		strncpy( mName, pName, sizeof( mName ) - 1 );
		mName[sizeof( mName ) - 1] = 0;
	}
	else
	{
		mName[0] = 0;
	}
}

EA::Thread::Mutex::Mutex( const MutexParameters *pMutexParameters, bool bDefaultParameters )
{
	if ( !pMutexParameters && bDefaultParameters )
	{
		MutexParameters parameters;
		Init( &parameters );
	}
	else
	{
		Init( pMutexParameters );
	}
}

EA::Thread::Mutex::~Mutex()
{
	if ( mMutexData.mbIntraProcess )
	{
		DeleteCriticalSection( (CRITICAL_SECTION *)mMutexData.mData );
	}
	else
	{
		CloseHandle( *(HANDLE *)mMutexData.mData );
	}
}

bool EA::Thread::Mutex::Init( const MutexParameters *pMutexParameters )
{
	if ( pMutexParameters )
	{
		mMutexData.mnLockCount = 0;
		mMutexData.mbIntraProcess = pMutexParameters->mbIntraProcess;

		if ( mMutexData.mbIntraProcess )
		{
			InitializeCriticalSection( (CRITICAL_SECTION *)mMutexData.mData );
			return true;
		}
		else
		{
			*(HANDLE *)mMutexData.mData = CreateMutexA( NULL, false, pMutexParameters->mName[0] ? pMutexParameters->mName : NULL );
			return *(HANDLE *)mMutexData.mData != 0;
		}
	}
	return false;
}

int EA::Thread::Mutex::Lock( const ThreadTime &timeoutAbsolute )
{
	if ( mMutexData.mbIntraProcess )
	{
		if ( timeoutAbsolute == kTimeoutNone )
		{
			EnterCriticalSection( (CRITICAL_SECTION *)mMutexData.mData );
		}
		else
		{
			while ( !TryEnterCriticalSection( (CRITICAL_SECTION *)mMutexData.mData ) )
			{
				if ( GetThreadTime() >= timeoutAbsolute )
				{
					return kResultTimeout;
				}
				Sleep( 1 );
			}
		}
	}
	else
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

		const DWORD dw = WaitForSingleObject( *(HANDLE *)mMutexData.mData, timeoutRelative );

		if ( dw == WAIT_TIMEOUT )
		{
			return kResultTimeout;
		}
		if ( dw != WAIT_OBJECT_0 )
		{
			return kResultError;
		}
	}
	return ++mMutexData.mnLockCount;
}

int EA::Thread::Mutex::Unlock()
{
	const int nLockCount = --mMutexData.mnLockCount;

	if ( mMutexData.mbIntraProcess )
	{
		LeaveCriticalSection( (CRITICAL_SECTION *)mMutexData.mData );
	}
	else
	{
		ReleaseMutex( *(HANDLE *)mMutexData.mData );
	}
	return nLockCount;
}

int EA::Thread::Mutex::GetLockCount() const
{
	return mMutexData.mnLockCount;
}

bool EA::Thread::Mutex::HasLock() const
{
	return mMutexData.mnLockCount > 0;
}

EA::Thread::Mutex *EA::Thread::MutexFactory::CreateMutex()
{
	return new Mutex;
}

void EA::Thread::MutexFactory::DestroyMutex( Mutex *pMutex )
{
	delete pMutex;
}

unsigned int EA::Thread::MutexFactory::GetMutexSize()
{
	return sizeof( Mutex );
}

EA::Thread::Mutex *EA::Thread::MutexFactory::ConstructMutex( void *pMemory )
{
	return new( pMemory ) Mutex;
}

void EA::Thread::MutexFactory::DestructMutex( Mutex *pMutex )
{
	pMutex->~Mutex();
}
