#include "Stdafx.h"
#include "XmlNode.h"
#include "../../FileName.h"

using namespace System;
using namespace System::Runtime::InteropServices;
using namespace System::Xml;
using namespace System::Xml::XPath;

Node::Node( gcroot<XPathNavigator ^> navigator, gcroot<XmlNamespaceManager ^> namespaceManager ) : m_Navigator( navigator ), m_DefaultValue( nullptr ), m_NamespaceManager( namespaceManager )
{
}

Node::Node( gcroot<String ^> defaultValue ) : m_Navigator( nullptr ), m_DefaultValue( defaultValue ), m_NamespaceManager( nullptr )
{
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

Marshaler::NodeHolder Node::GetChildNode( const char *name, const char *defaultValue )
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
			const char *text = value->GetText();
			if ( *text == '\\' )
			{
				String ^unescaped = gcnew String( text + 1 );
				value->Release();
				value = new Value( unescaped );
			}
			if ( !strcmp( name, "File" ) )
				value->SetFileName( m_Navigator->Value );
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
	{
		Value *value = new Value( m_Navigator->Value );
		if ( m_Navigator->LocalName == "File" )
			value->SetFileName( m_Navigator->Value );
		return value;
	}
	if ( m_DefaultValue )
		return new Value( m_DefaultValue );
	return NULL;
}

void Node::Release()
{
	delete this;
}

List::List( gcroot<XPathNodeIterator ^> iterator, gcroot<XmlNamespaceManager ^> namespaceManager ) : m_Iterator( iterator ), m_Start( iterator->Clone() ), m_NamespaceManager( namespaceManager )
{
}

int List::GetCount()
{
	return m_Iterator->Count;
}

Marshaler::NodeHolder List::GetNextNode()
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
	delete this;
}

Value::Value( gcroot<String ^> text ) : m_FileName( NULL )
{
	m_Text = (char *)Marshal::StringToHGlobalAnsi( text ).ToPointer();
}

// A path can hold characters that the text has not, and be too long for the file functions of C++.
void Value::SetFileName( gcroot<String ^> path )
{
	m_FileName = (wchar_t *)Marshal::StringToHGlobalUni( BinaryAssetBuilder::GetExtendedPath( path ) ).ToPointer();
}

const wchar_t *Value::GetFileName()
{
	if ( !m_FileName )
		SetFileName( gcnew String( m_Text ) );
	return m_FileName;
}

const char *Value::GetText()
{
	return m_Text;
}

void Value::Release()
{
	delete this;
}

Value::~Value()
{
	Marshal::FreeHGlobal( (IntPtr)m_Text );
	Marshal::FreeHGlobal( (IntPtr)m_FileName );
}
