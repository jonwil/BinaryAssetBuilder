#pragma once

#include "eathread/eathread.h"

struct EAMutexData
{
	unsigned __int64 mData[4];
	int mnLockCount;
	bool mbIntraProcess;
	void *mThreadId;

	EAMutexData();
};

namespace EA
{
namespace Thread
{

class Mutex;

}
}
