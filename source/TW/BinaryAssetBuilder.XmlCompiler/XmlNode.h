#pragma once

#include "MarshalerInterfaces.h"

#include <set>

class Node : public Marshaler::INode
{
public:
	Node( gcroot<System::Xml::XPath::XPathNavigator ^> navigator, gcroot<System::Xml::XmlNamespaceManager ^> namespaceManager );
	Node( gcroot<System::String ^> defaultValue );

	virtual Marshaler::IList *GetChildNodes( const char *name );
	virtual Marshaler::INode *GetChildNode( const char *name, const char *defaultValue );
	virtual Marshaler::IValue *GetAttributeValue( const char *name, const char *defaultValue );
	virtual Marshaler::IValue *GetValue();
	virtual void Release();

private:
	gcroot<System::Xml::XPath::XPathNavigator ^> m_Navigator;
	gcroot<System::String ^> m_DefaultValue;
	gcroot<System::Xml::XmlNamespaceManager ^> m_NamespaceManager;
};

class List : public Marshaler::IList
{
public:
	List( gcroot<System::Xml::XPath::XPathNodeIterator ^> iterator, gcroot<System::Xml::XmlNamespaceManager ^> namespaceManager );

	virtual int GetCount();
	virtual Marshaler::INode *GetNextNode();
	virtual void Reset();
	virtual void Release();

private:
	gcroot<System::Xml::XPath::XPathNodeIterator ^> m_Iterator;
	gcroot<System::Xml::XPath::XPathNodeIterator ^> m_Start;
	gcroot<System::Xml::XmlNamespaceManager ^> m_NamespaceManager;
};

class Value : public Marshaler::IValue
{
public:
	Value( gcroot<System::String ^> text );

	virtual const char *GetText();
	virtual void Release();

	~Value();

private:
	char *m_Text;
};

void ClearSets();
bool AllSetsEmpty();
void GetSets( std::set<Node *> &nodes, std::set<List *> &lists, std::set<Value *> &values );
