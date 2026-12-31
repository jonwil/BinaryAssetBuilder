#include "Stdafx.h"
#include "UInt32Buffer.h"
#include "Endian.h"

using namespace System;
using namespace System::Collections::Generic;
using namespace System::IO;

namespace BinaryAssetBuilder
{
namespace Utility
{

UInt32Buffer::UInt32Buffer()
	: m_Data( gcnew List<unsigned int>() )
{
}

int UInt32Buffer::AddValue( unsigned int value )
{
	int position = m_Data->Count * sizeof( unsigned int );
	m_Data->Add( value );
	return position;
}

int UInt32Buffer::Length::get()
{
	return m_Data->Count * sizeof( unsigned int );
}

void UInt32Buffer::SaveToStream( Stream ^output, bool isBigEndian )
{
	BinaryWriter ^writer = gcnew BinaryWriter( output );
	if ( isBigEndian )
	{
		for ( int i = 0; i < m_Data->Count; i++ )
		{
			writer->Write( EA::Endian::big_endian( m_Data[i] ) );
		}
	}
	else
	{
		for ( int i = 0; i < m_Data->Count; i++ )
		{
			writer->Write( m_Data[i] );
		}
	}
}

}
}
