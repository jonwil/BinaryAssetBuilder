#include "Stdafx.h"
#include "NameBuffer.h"

using namespace System;
using namespace System::Collections::Generic;
using namespace System::IO;
using namespace System::Runtime::InteropServices;

namespace BinaryAssetBuilder
{
namespace Utility
{

NameBuffer::NameBuffer()
	: m_Data( gcnew List<unsigned char>() )
	, m_Positions( new std::map<int, int>() )
{
}

int NameBuffer::AddName( String ^name )
{
	// SDK bug: a name is known by its GetHashCode, so one whose hash an earlier name has gets that name's position.
	std::map<int, int>::iterator found = m_Positions->find( name->GetHashCode() );
	if ( found != m_Positions->end() )
		return found->second;

	IntPtr ansiName = Marshal::StringToHGlobalAnsi( name );
	unsigned char *current = (unsigned char *)ansiName.ToPointer();
	int position = m_Data->Count;
	while ( *current != 0 )
	{
		m_Data->Add( *current++ );
	}
	m_Data->Add( 0 );
	Marshal::FreeHGlobal( ansiName );

	m_Positions->insert( std::make_pair( name->GetHashCode(), position ) );
	return position;
}

int NameBuffer::Length::get()
{
	return m_Data->Count;
}

void NameBuffer::SaveToStream( Stream ^output )
{
	output->Write( m_Data->ToArray(), 0, m_Data->Count );
}

}
}
