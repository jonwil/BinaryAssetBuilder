#pragma once

namespace Marshaler
{

class INode;

class NodeHolder
{
public:
	NodeHolder( INode *node ) : m_Node( node )
	{
	}

	~NodeHolder();

	INode *GetNode()
	{
		return m_Node;
	}

private:
	INode *m_Node;
};

class IValue
{
public:
	virtual const char *GetText() = 0;
	virtual void Release() = 0;
	virtual ~IValue()
	{
	}
};

class IList;

class INode
{
public:
	virtual void Release() = 0;
	virtual IList *GetChildNodes( const char *name ) = 0;
	virtual NodeHolder GetChildNode( const char *name, const char *defaultValue ) = 0;
	virtual IValue *GetAttributeValue( const char *name, const char *defaultValue ) = 0;
	virtual IValue *GetValue() = 0;
	virtual ~INode()
	{
	}
};

class IList
{
public:
	virtual void Reset() = 0;
	virtual NodeHolder GetNextNode() = 0;
	virtual int GetCount() = 0;
	virtual void Release() = 0;
	virtual ~IList()
	{
	}
};

inline NodeHolder::~NodeHolder()
{
	if ( m_Node )
		m_Node->Release();
}

}
