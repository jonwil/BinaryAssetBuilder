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
	, m_Positions( gcnew Dictionary<String ^, int>() )
{
}

int NameBuffer::AddName( String ^name )
{
	int found;
	if ( m_Positions->TryGetValue( name, found ) )
		return found;

	IntPtr ansiName = Marshal::StringToHGlobalAnsi( name );
	unsigned char *current = (unsigned char *)ansiName.ToPointer();
	int position = m_Data->Count;
	while ( *current != 0 )
	{
		m_Data->Add( *current++ );
	}
	m_Data->Add( 0 );
	Marshal::FreeHGlobal( ansiName );

	m_Positions->Add( name, position );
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
