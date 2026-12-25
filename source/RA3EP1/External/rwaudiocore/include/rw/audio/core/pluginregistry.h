#pragma once

#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

class PlugInRegistry
{
public:
	typedef PlugInDescRunTime *PlugInHandle;

	PlugInDescRunTime *GetPlugInHandle( unsigned int guid );
	PlugInDescRunTime *RegisterPlugInRunTime( PlugInDescRunTime *pPlugInDescRunTime );

private:
	friend class System;

	static PlugInDescRunTime *GetPlugInDescRunTimeFromNode( ListNode *pNode )
	{
		return ( PlugInDescRunTime * )( ( char * )pNode - offsetof( PlugInDescRunTime, listNode ) );
	}

	static PlugInRegistry *CreateInstance( System *pSystem );
	void Release();

	ListQueue mPlugInDescRunTimeList;
	ListNode *mpEnumerator;
	System *mpSystem;
	unsigned char mCurrentRegistryIndex;
};

}
}
}
