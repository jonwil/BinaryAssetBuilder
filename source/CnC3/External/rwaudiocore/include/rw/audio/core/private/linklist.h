#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class ListNode
{
public:
	ListNode *pnext;

	void SetNext( ListNode *pNode )
	{
		pnext = pNode;
	}

	ListNode *GetNext()
	{
		return pnext;
	}
};

class ListDNode
{
public:
	ListDNode *pnext;
	ListDNode *pprev;

	void SetNext( ListDNode *pNode )
	{
		pnext = pNode;
	}

	void SetPrev( ListDNode *pNode )
	{
		pprev = pNode;
	}

	ListDNode *GetNext()
	{
		return pnext;
	}

	ListDNode *GetPrev()
	{
		return pprev;
	}
};

class ListStack
{
public:
	ListNode *phead;

	ListStack() : phead( 0 )
	{
	}

	void Reset()
	{
		phead = 0;
	}

	bool IsEmpty()
	{
		return phead == 0 ? true : false;
	}

	ListNode *GetHead()
	{
		return phead;
	}

	void Push( ListNode *pNode )
	{
		pNode->SetNext( phead );
		phead = pNode;
	}

	ListNode *Pop()
	{
		ListNode *pNode = phead;
		if ( phead )
		{
			phead = phead->GetNext();
		}
		return pNode;
	}
};

class ListDStack
{
public:
	ListDNode *phead;

	ListDStack() : phead( 0 )
	{
	}

	void Reset()
	{
		phead = 0;
	}

	bool IsEmpty()
	{
		return phead == 0 ? true : false;
	}

	ListDNode *GetHead()
	{
		return phead;
	}

	void Push( ListDNode *pNode )
	{
		pNode->SetNext( phead );
		pNode->SetPrev( 0 );
		if ( phead )
		{
			phead->SetPrev( pNode );
		}
		phead = pNode;
	}

	ListDNode *Pop()
	{
		ListDNode *pNode = phead;
		if ( phead )
		{
			phead = phead->GetNext();
			if ( phead )
			{
				phead->SetPrev( 0 );
			}
		}
		return pNode;
	}

	void Remove( ListDNode *pNode )
	{
		if ( pNode == phead )
		{
			phead = phead->GetNext();
		}
		if ( pNode->GetPrev() )
		{
			ListDNode *pPrev = pNode->GetPrev();
			pPrev->SetNext( pNode->GetNext() );
		}
		if ( pNode->GetNext() )
		{
			ListDNode *pNext = pNode->GetNext();
			pNext->SetPrev( pNode->GetPrev() );
		}
	}
};

class ListQueue
{
public:
	ListNode *phead;
	ListNode *ptail;
	int entries;

	ListQueue() : phead( 0 ), ptail( 0 ), entries( 0 )
	{
	}

	void Reset()
	{
		phead = 0;
		ptail = 0;
		entries = 0;
	}

	bool IsEmpty()
	{
		return phead == 0 ? true : false;
	}

	ListNode *GetHead()
	{
		return phead;
	}

	ListNode *GetTail()
	{
		return ptail;
	}

	int GetEntries()
	{
		return entries;
	}

	void Push( ListNode *pNode )
	{
		pNode->SetNext( phead );
		if ( !ptail )
		{
			ptail = pNode;
		}
		phead = pNode;
		entries++;
	}

	void PushTail( ListNode *pNode )
	{
		pNode->SetNext( 0 );
		if ( !phead )
		{
			phead = pNode;
		}
		else
		{
			ptail->SetNext( pNode );
		}
		ptail = pNode;
		entries++;
	}

	ListNode *Pop()
	{
		ListNode *pNode = phead;
		if ( phead )
		{
			phead = phead->GetNext();
			if ( !phead )
			{
				ptail = 0;
			}
			entries--;
		}
		return pNode;
	}
};

class ListDQueue
{
public:
	ListDNode *phead;
	ListDNode *ptail;
	int entries;

	ListDQueue() : phead( 0 ), ptail( 0 ), entries( 0 )
	{
	}

	void Reset()
	{
		phead = 0;
		ptail = 0;
		entries = 0;
	}

	bool IsEmpty()
	{
		return phead == 0 ? true : false;
	}

	ListDNode *GetHead()
	{
		return phead;
	}

	ListDNode *GetTail()
	{
		return ptail;
	}

	int GetEntries()
	{
		return entries;
	}

	void Push( ListDNode *pNode )
	{
		pNode->SetNext( phead );
		pNode->SetPrev( 0 );
		if ( phead )
		{
			phead->SetPrev( pNode );
		}
		if ( !ptail )
		{
			ptail = pNode;
		}
		phead = pNode;
		entries++;
	}

	void PushTail( ListDNode *pNode )
	{
		pNode->SetNext( 0 );
		pNode->SetPrev( ptail );
		if ( !phead )
		{
			phead = pNode;
		}
		else
		{
			ptail->SetNext( pNode );
		}
		ptail = pNode;
		entries++;
	}

	ListDNode *Pop()
	{
		ListDNode *pNode = phead;
		if ( phead )
		{
			phead = phead->GetNext();
			if ( phead )
			{
				phead->SetPrev( 0 );
			}
			else
			{
				ptail = 0;
			}
			entries--;
		}
		return pNode;
	}
};

// The object holding a list node, from the node; a null node gives a null object.
#define RWAC_LISTNODE_OBJECT( node, type, member ) ( ( node ) ? ( type * )( ( char * )( node ) - ( ( char * )&( ( type * )( node ) )->member - ( char * )( node ) ) ) : 0 )

}
}
}
