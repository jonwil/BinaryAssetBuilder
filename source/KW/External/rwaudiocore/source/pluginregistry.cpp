#include "rw/audio/core/pluginregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

PlugInRegistry *PlugInRegistry::CreateInstance( System *pSystem )
{
	PlugInRegistry *pPlugInRegistry;
	pSystem->New( &pPlugInRegistry, sizeof( PlugInRegistry ), 16 );
	if ( !pPlugInRegistry )
	{
		return pPlugInRegistry;
	}
	pPlugInRegistry->mpSystem = pSystem;
	pPlugInRegistry->mpEnumerator = 0;
	pPlugInRegistry->mCurrentRegistryIndex = 0;
	return pPlugInRegistry;
}

void PlugInRegistry::Release()
{
	mpSystem->Delete( this );
}

PlugInDescRunTime *PlugInRegistry::GetPlugInHandle( unsigned int guid )
{
	ListNode *pNode = mPlugInDescRunTimeList.GetHead();
	while ( pNode )
	{
		PlugInDescRunTime *pPlugInDescRunTime = GetPlugInDescRunTimeFromNode( pNode );
		pNode = pNode->GetNext();
		if ( pPlugInDescRunTime->guid == guid )
		{
			return pPlugInDescRunTime;
		}
	}
	return 0;
}

PlugInDescRunTime *PlugInRegistry::RegisterPlugInRunTime( PlugInDescRunTime *pPlugInDescRunTime )
{
	ListNode *pNode = mPlugInDescRunTimeList.GetHead();
	while ( pNode )
	{
		PlugInDescRunTime *pRegisteredPlugInDescRunTime = GetPlugInDescRunTimeFromNode( pNode );
		pNode = pNode->GetNext();
		if ( pRegisteredPlugInDescRunTime->guid == pPlugInDescRunTime->guid )
		{
			return pRegisteredPlugInDescRunTime;
		}
	}
	mPlugInDescRunTimeList.Push( ( ListNode * )&pPlugInDescRunTime->listNode );
	pPlugInDescRunTime->registryIndex = mCurrentRegistryIndex;
	mCurrentRegistryIndex++;
	return pPlugInDescRunTime;
}

}
}
}
