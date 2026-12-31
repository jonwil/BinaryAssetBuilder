#pragma once

#include <eathread/eathread.h>

struct EAMutexData
{
	unsigned __int64 mData[4];
	int mnLockCount;
	bool mbIntraProcess;
	EA::Thread::ThreadId mThreadId;

	EAMutexData();
};

namespace EA
{
namespace Thread
{

const int kResultError = -1;
const int kResultTimeout = -2;

struct MutexParameters
{
	bool mbIntraProcess;
	char mName[16];

	MutexParameters( bool bIntraProcess = true, const char *pName = 0 );
};

class Mutex
{
public:
	Mutex( const MutexParameters *pMutexParameters = 0, bool bDefaultParameters = true );
	~Mutex();

	bool Init( const MutexParameters *pMutexParameters );
	int Lock( const ThreadTime &timeoutAbsolute = kTimeoutNone );
	int Unlock();
	int GetLockCount() const;
	bool HasLock() const;

protected:
	EAMutexData mMutexData;

private:
	Mutex( const Mutex & )
	{
	}

	const Mutex &operator=( const Mutex & );
};

class MutexFactory
{
public:
	static Mutex *CreateMutex();
	static void DestroyMutex( Mutex *pMutex );
	static unsigned int GetMutexSize();
	static Mutex *ConstructMutex( void *pMemory );
	static void DestructMutex( Mutex *pMutex );
};

class AutoMutex
{
public:
	AutoMutex( Mutex &mutex ) : mMutex( mutex )
	{
		mMutex.Lock();
	}

	~AutoMutex()
	{
		mMutex.Unlock();
	}

protected:
	Mutex &mMutex;

private:
	AutoMutex( const AutoMutex & );
	const AutoMutex &operator=( const AutoMutex & );
};

}
}
