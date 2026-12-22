#include "rw/audio/core/private/collection.h"
#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

Collection::~Collection()
{
}

bool Collection::AddItem( ItemHandle *pHandle )
{
	bool error = false;
	if ( mFree.IsEmpty() )
	{
		error = AddCapacity( mSize + 1 );
	}
	if ( !error )
	{
		ListDNode *pListNode = mFree.Pop();
		ItemNode *pItemNode = RWAC_LISTNODE_OBJECT( pListNode, ItemNode, node );
		pItemNode->pHandle = pHandle;
		pHandle->pNode = pItemNode;
		mUsed.Push( &pItemNode->node );
		mSize++;
	}
	return error;
}

void Collection::RemoveItem( ItemHandle *pHandle )
{
	ItemNode *pNode = RemoveItemDeferred( pHandle );
	RemoveNode( pNode );
}

Collection::ItemNode *Collection::RemoveItemDeferred( ItemHandle *pHandle )
{
	ItemNode *pNode = pHandle->pNode;
	pHandle->pNode = 0;
	pNode->pHandle = 0;
	return pNode;
}

void Collection::RemoveNode( ItemNode *pNode )
{
	mUsed.Remove( &pNode->node );
	mFree.Push( &pNode->node );
	mSize--;
}

bool Collection::AddCapacity( int capacity )
{
	bool error = true;
	int numNodes = mCapacity + capacity;
	int size = sizeof( NodeBlockHeader ) + numNodes * sizeof( ItemNode );
	NodeBlockHeader *pHeader = ( NodeBlockHeader * )System::GetInstance()->Alloc( size, "rw::audio::core::Collection: NodeBlock", 16 );
	if ( pHeader )
	{
		pHeader->size = numNodes;
		mNodeBlocks.PushTail( &pHeader->node );
		ItemNode *pNodes = pHeader->GetNodeArray();
		for ( int i = 0; i < numNodes; i++ )
		{
			pNodes[i].pHandle = 0;
			mFree.Push( &pNodes[i].node );
		}
		mCapacity += numNodes;
		error = false;
	}
	return error;
}

bool Collection::Defragment()
{
	bool defragmented = false;
	NodeBlockHeader *pBlock = RWAC_LISTNODE_OBJECT( mNodeBlocks.GetHead(), NodeBlockHeader, node );
	if ( pBlock && pBlock->node.GetNext() )
	{
		int numFreeNodes = mCapacity - mSize;
		if ( pBlock->size <= numFreeNodes )
		{
			ItemNode *pNodes = pBlock->GetNodeArray();
			for ( int i = 0; i < pBlock->size; i++ )
			{
				if ( !pNodes[i].pHandle )
				{
					mFree.Remove( &pNodes[i].node );
				}
			}
			for ( int j = 0; j < pBlock->size; j++ )
			{
				ItemHandle *pHandle = pNodes[j].pHandle;
				if ( pHandle )
				{
					RemoveItem( pHandle );
					mFree.Remove( &pNodes[j].node );
					AddItem( pHandle );
				}
			}
			mNodeBlocks.Pop();
			mCapacity -= pBlock->size;
			System::GetInstance()->Free( pBlock );
			defragmented = true;
		}
	}
	return defragmented;
}

bool Collection::Contains( ItemHandle *pHandle )
{
	bool contains = false;
	if ( pHandle && pHandle->pNode && pHandle == pHandle->pNode->pHandle )
	{
		contains = Contains( pHandle->pNode );
	}
	return contains;
}

bool Collection::Contains( ItemNode *pNode )
{
	bool result = false;
	NodeBlockHeader *pHeader = RWAC_LISTNODE_OBJECT( mNodeBlocks.GetHead(), NodeBlockHeader, node );
	while ( pHeader )
	{
		ItemNode *pNodes = pHeader->GetNodeArray();
		if ( pNodes <= pNode && pNode < &pNodes[pHeader->size] )
		{
			result = true;
			break;
		}
		ListNode *pNext = pHeader->node.GetNext();
		pHeader = RWAC_LISTNODE_OBJECT( pNext, NodeBlockHeader, node );
	}
	return result;
}

Collection::ItemNode *Collection::GetNodes()
{
	return RWAC_LISTNODE_OBJECT( mUsed.GetHead(), ItemNode, node );
}

void Collection::Clear()
{
	while ( !mUsed.IsEmpty() )
	{
		ListDNode *pListNode = mUsed.GetHead();
		ItemNode *pItemNode = RWAC_LISTNODE_OBJECT( pListNode, ItemNode, node );
		if ( pItemNode->pHandle )
		{
			RemoveItem( pItemNode->pHandle );
		}
		else
		{
			RemoveNode( pItemNode );
		}
		mSize--;
	}
}

void Collection::Release()
{
	ListNode *pListNode = mNodeBlocks.Pop();
	while ( pListNode )
	{
		NodeBlockHeader *pBlock = RWAC_LISTNODE_OBJECT( pListNode, NodeBlockHeader, node );
		System::GetInstance()->Free( pBlock );
		pListNode = mNodeBlocks.Pop();
	}
	mFree.Reset();
	mUsed.Reset();
	mNodeBlocks.Reset();
	mSize = 0;
	mCapacity = 0;
}

}
}
}
