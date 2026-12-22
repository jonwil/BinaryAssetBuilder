#include "Stdafx.h"
#include "FileSystemUtils.h"

using namespace System;

namespace BinaryAssetBuilder
{
namespace Utility
{

String ^FileSystemUtils::GetErrorString( DWORD code )
{
	wchar_t message[256];
	memset( message, 0, 80 );
	DWORD length = FormatMessageW( FORMAT_MESSAGE_FROM_SYSTEM, NULL, code, 0, message, 256, NULL );
	String ^text = gcnew String( message, 0, length );
	return String::Concat( code, " " ) + text;
}

// Writes out what the system still holds in memory for a drive, so that another process sees the files.
void FileSystemUtils::FlushVolume( Char drive )
{
	String ^volumeName = String::Concat( "\\\\.\\", drive ) + ":\0";
	array<Char> ^characters = volumeName->ToCharArray();
	wchar_t volumePath[7];
	for ( int i = 0; i < 7; ++i )
	{
		volumePath[i] = characters[i];
	}

	HANDLE volume = CreateFileW( volumePath, GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL );
	if ( volume == INVALID_HANDLE_VALUE )
	{
		DWORD error = GetLastError();
		throw gcnew Exception( "Could not open handle to " + volumeName + ", error: " + GetErrorString( error ) );
	}
	if ( !FlushFileBuffers( volume ) )
	{
		DWORD error = GetLastError();
		throw gcnew Exception( "Could not flush " + volumeName + ", error: " + GetErrorString( error ) );
	}
	if ( !CloseHandle( volume ) )
	{
		DWORD error = GetLastError();
		throw gcnew Exception( "Could not close " + volumeName + ", error: " + GetErrorString( error ) );
	}
}

}
}
