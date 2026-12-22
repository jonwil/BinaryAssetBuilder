#include "rw/audio/core/timermanager.h"
#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

TimerManager::TimerManager() : mTimerPeriod( -1.0f ), mpDeferredRemovalNode( 0 )
{
}

bool TimerManager::AddTimerClient( TimerClient *pClient, TimerClient::TimerStage stage )
{
	if ( mTimerCollection[stage].GetCapacity() == 0 )
	{
		mTimerCollection[stage].AddCapacity( 74 );
	}
	bool error = mTimerCollection[stage].AddItem( &pClient->mItemHandle );
	if ( !error )
	{
		pClient->mStage = stage;
	}
	return error;
}

void TimerManager::RemoveTimerClient( TimerClient *pClient )
{
	if ( pClient == mpClientIterator )
	{
		mDeferredRemovalStage = pClient->mStage;
		mpDeferredRemovalNode = mTimerCollection[pClient->mStage].RemoveItemDeferred( &pClient->mItemHandle );
	}
	else if ( pClient->mStage != TimerClient::STAGE_NONE )
	{
		mTimerCollection[pClient->mStage].RemoveItem( &pClient->mItemHandle );
	}
	pClient->mStage = TimerClient::STAGE_NONE;
}

void TimerManager::ExecuteTimers( TimerClient::TimerStage stage )
{
	Collection::ItemNode *pNode = mTimerCollection[stage].GetNodes();
	while ( pNode )
	{
		unsigned int start = GetCpuTicks();
		TimerClient *pClient = RWAC_LISTNODE_OBJECT( pNode->pHandle, TimerClient, mItemHandle );
		mpDeferredRemovalNode = 0;
		mpClientIterator = pClient;
		pClient->mpCallback( pClient->mpContext, mTimerPeriod );
		mpClientIterator = 0;
		pNode = RWAC_LISTNODE_OBJECT( pNode->node.GetNext(), Collection::ItemNode, node );
		if ( !mpDeferredRemovalNode )
		{
			pClient->mCpuTicks = GetCpuTicks() - start;
		}
		else
		{
			mTimerCollection[mDeferredRemovalStage].RemoveNode( mpDeferredRemovalNode );
			mpDeferredRemovalNode = 0;
		}
	}
}

void TimerManager::Defragment()
{
	for ( int i = 0; i < TimerClient::STAGE_MAX; i++ )
	{
		mTimerCollection[i].Defragment();
	}
}

void TimerManager::Release()
{
	for ( int i = 0; i < TimerClient::STAGE_MAX; i++ )
	{
		mTimerCollection[i].Clear();
		mTimerCollection[i].Release();
	}
}

}
}
}
