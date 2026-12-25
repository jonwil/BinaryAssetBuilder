#pragma once

#include <windows.h>

namespace EA
{
namespace Thread
{

class Futex
{
public:
	Futex()
	{
		InitializeCriticalSection( ( CRITICAL_SECTION * )mCRITICAL_SECTION );
	}

	~Futex()
	{
		DeleteCriticalSection( ( CRITICAL_SECTION * )mCRITICAL_SECTION );
	}

	void Lock()
	{
		EnterCriticalSection( ( CRITICAL_SECTION * )mCRITICAL_SECTION );
	}

	void Unlock()
	{
		LeaveCriticalSection( ( CRITICAL_SECTION * )mCRITICAL_SECTION );
	}

private:
	unsigned __int64 mCRITICAL_SECTION[4];
};

}
}
