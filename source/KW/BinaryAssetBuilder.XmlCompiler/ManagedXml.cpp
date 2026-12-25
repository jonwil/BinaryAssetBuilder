#include "Stdafx.h"
#include "XmlNode.h"

using namespace System;
using namespace System::Runtime::InteropServices;
using namespace System::Xml;
using namespace System::Xml::XPath;

std::set<Node *> _nodes;
std::set<List *> _lists;
std::set<Value *> _values;

void ClearSets()
{
	_nodes.clear();
	_lists.clear();
	_values.clear();
}

bool AllSetsEmpty()
{
	return _nodes.size() == 0 && _lists.size() == 0 && _values.size() == 0;
}

void GetSets( std::set<Node *> &nodes, std::set<List *> &lists, std::set<Value *> &values )
{
	nodes = _nodes;
	lists = _lists;
	values = _values;
}

Node::Node( gcroot<XPathNavigator ^> navigator, gcroot<XmlNamespaceManager ^> namespaceManager ) : m_Navigator( navigator ), m_DefaultValue( nullptr ), m_NamespaceManager( namespaceManager )
{
	_nodes.insert( this );
}

Node::Node( gcroot<String ^> defaultValue ) : m_Navigator( nullptr ), m_DefaultValue( defaultValue ), m_NamespaceManager( nullptr )
{
	_nodes.insert( this );
}

Marshaler::IList *Node::GetChildNodes( const char *name )
{
	if ( m_Navigator )
	{
		if ( name )
			return new List( (XPathNodeIterator ^)m_Navigator->Evaluate( String::Format( "ea:{0}", gcnew String( name ) ), m_NamespaceManager ), m_NamespaceManager );
		return new List( m_Navigator->SelectChildren( XPathNodeType::Element ), m_NamespaceManager );
	}
	return NULL;
}

Marshaler::INode *Node::GetChildNode( const char *name, const char *defaultValue )
{
	Node *node = NULL;
	if ( m_Navigator )
	{
		if ( m_Navigator->MoveToChild( gcnew String( name ), m_Navigator->NamespaceURI ) )
		{
			node = new Node( m_Navigator->CreateNavigator(), m_NamespaceManager );
			m_Navigator->MoveToParent();
		}
	}
	if ( !node && defaultValue )
		node = new Node( gcnew String( defaultValue ) );
	return node;
}

Marshaler::IValue *Node::GetAttributeValue( const char *name, const char *defaultValue )
{
	Value *value = NULL;
	if ( m_Navigator )
	{
		if ( m_Navigator->MoveToAttribute( gcnew String( name ), String::Empty ) )
		{
			value = new Value( m_Navigator->Value );
			m_Navigator->MoveToParent();
		}
	}
	if ( !value && defaultValue )
		value = new Value( gcnew String( defaultValue ) );
	return value;
}

Marshaler::IValue *Node::GetValue()
{
	if ( m_Navigator )
		return new Value( m_Navigator->Value );
	if ( m_DefaultValue )
		return new Value( m_DefaultValue );
	return NULL;
}

void Node::Release()
{
	_nodes.erase( this );
	delete this;
}

List::List( gcroot<XPathNodeIterator ^> iterator, gcroot<XmlNamespaceManager ^> namespaceManager ) : m_Iterator( iterator ), m_Start( iterator->Clone() ), m_NamespaceManager( namespaceManager )
{
	_lists.insert( this );
}

int List::GetCount()
{
	return m_Iterator->Count;
}

Marshaler::INode *List::GetNextNode()
{
	if ( m_Iterator->MoveNext() )
		return new Node( m_Iterator->Current->CreateNavigator(), m_NamespaceManager );
	return NULL;
}

void List::Reset()
{
	m_Iterator = m_Start->Clone();
}

void List::Release()
{
	_lists.erase( this );
	delete this;
}

Value::Value( gcroot<String ^> text )
{
	_values.insert( this );
	m_Text = (char *)Marshal::StringToHGlobalAnsi( text ).ToPointer();
}

const char *Value::GetText()
{
	return m_Text;
}

void Value::Release()
{
	_values.erase( this );
	delete this;
}

Value::~Value()
{
	Marshal::FreeHGlobal( (IntPtr)m_Text );
}
