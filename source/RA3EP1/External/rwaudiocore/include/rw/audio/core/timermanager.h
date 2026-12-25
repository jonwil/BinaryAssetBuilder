#pragma once

#include "rw/audio/core/collection.h"

namespace rw
{
namespace audio
{
namespace core
{

class TimerClient
{
public:
	enum TimerStage
	{
		STAGE_BEFORE_EVENTS,
		STAGE_BEFORE_PROCESS,
		STAGE_MAX,
		STAGE_NONE
	};

	typedef void ( *CallBackFunc )( void *pContext, float deltaTime );

private:
	friend class TimerManager;

	Collection::ItemHandle mItemHandle;
	CallBackFunc mpCallback;
	void *mpContext;
	TimerStage mStage;
	unsigned int mCpuTicks;
};

class TimerManager
{
public:
	TimerManager();
	void ExecuteTimers( TimerClient::TimerStage stage );
	bool AddTimerClient( TimerClient *pClient, TimerClient::TimerStage stage );
	void RemoveTimerClient( TimerClient *pClient );
	void Defragment();
	void Release();

	~TimerManager()
	{
	}

private:
	Collection mTimerCollection[TimerClient::STAGE_MAX];
	float mTimerPeriod;
	TimerClient *mpClientIterator;
	TimerClient::TimerStage mDeferredRemovalStage;
	Collection::ItemNode *mpDeferredRemovalNode;
};

}
}
}
