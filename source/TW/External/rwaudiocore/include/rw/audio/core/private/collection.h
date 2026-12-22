#pragma once

#include "rw/audio/core/private/linklist.h"

namespace rw
{
namespace audio
{
namespace core
{

class Collection
{
public:
	struct ItemHandle;

	struct ItemNode
	{
		ListDNode node;
		ItemHandle *pHandle;
	};

	struct ItemHandle
	{
		ItemHandle() : pNode( 0 )
		{
		}

		ItemNode *pNode;
	};

	Collection() : mSize( 0 ), mCapacity( 0 )
	{
	}

	~Collection();
	bool AddItem( ItemHandle *pHandle );
	void RemoveItem( ItemHandle *pHandle );
	ItemNode *RemoveItemDeferred( ItemHandle *pHandle );
	void RemoveNode( ItemNode *pNode );
	bool Contains( ItemNode *pNode );
	bool Contains( ItemHandle *pHandle );
	ItemNode *GetNodes();

	int GetSize()
	{
		return mSize;
	}

	int GetCapacity()
	{
		return mCapacity;
	}

	bool AddCapacity( int capacity );
	bool Defragment();
	void Clear();
	void Release();

private:
	struct NodeBlockHeader
	{
		ListNode node;
		int size;

		ItemNode *GetNodeArray()
		{
			return ( ItemNode * )( this + 1 );
		}
	};

	ListQueue mNodeBlocks;
	ListDStack mFree;
	ListDStack mUsed;
	int mSize;
	int mCapacity;
};

}
}
}
