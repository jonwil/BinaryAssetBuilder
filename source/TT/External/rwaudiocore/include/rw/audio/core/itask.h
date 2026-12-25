#pragma once

#include "rw/audio/core/list.h"

namespace rw
{
namespace audio
{
namespace core
{

class ITask
{
public:
	virtual ~ITask()
	{
	}

	virtual void RwAudioCoreTimer( float deltaTime ) = 0;

	ListDNode listDNode;

	static ITask *GetITaskFromNode( ListDNode *pNode )
	{
		return RWAC_LISTNODE_OBJECT( pNode, ITask, listDNode );
	}
};

}
}
}
