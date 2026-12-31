#pragma once

namespace Marshaler
{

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
	virtual IList *GetChildNodes( const char *name ) = 0;
	virtual INode *GetChildNode( const char *name, const char *defaultValue ) = 0;
	virtual IValue *GetAttributeValue( const char *name, const char *defaultValue ) = 0;
	virtual IValue *GetValue() = 0;
	virtual void Release() = 0;
	virtual ~INode()
	{
	}
};

class IList
{
public:
	virtual void Reset() = 0;
	virtual INode *GetNextNode() = 0;
	virtual int GetCount() = 0;
	virtual void Release() = 0;
	virtual ~IList()
	{
	}
};

}
