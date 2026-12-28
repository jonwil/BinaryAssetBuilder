#include "Stdafx.h"
#include "ReferencedFileBuffer.h"

using namespace System;
using namespace System::Collections::Generic;
using namespace System::IO;
using namespace System::Runtime::InteropServices;

namespace BinaryAssetBuilder
{
namespace Utility
{

ReferencedFileBuffer::ReferencedFileBuffer()
	: m_Data( gcnew List<unsigned char>() )
	, m_Positions( gcnew Dictionary<String ^, int>() )
	, m_Patches( gcnew Dictionary<String ^, int>() )
{
}

int ReferencedFileBuffer::AddReference( String ^name, bool isPatch )
{
	Dictionary<String ^, int> ^positions = isPatch ? m_Patches : m_Positions;
	int found;
	if ( positions->TryGetValue( name, found ) )
		return found;

	IntPtr ansiName = Marshal::StringToHGlobalAnsi( name );
	unsigned char *current = (unsigned char *)ansiName.ToPointer();
	int position = m_Data->Count;
	if ( isPatch )
		m_Data->Add( 2 );
	else
		m_Data->Add( 1 );
	while ( *current != 0 )
	{
		m_Data->Add( *current++ );
	}
	m_Data->Add( 0 );
	Marshal::FreeHGlobal( ansiName );

	positions->Add( name, position );
	return position;
}

int ReferencedFileBuffer::Length::get()
{
	return m_Data->Count;
}

void ReferencedFileBuffer::SaveToStream( Stream ^output )
{
	output->Write( m_Data->ToArray(), 0, m_Data->Count );
}

}
}
