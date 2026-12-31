#pragma once

#include <string.h>
#include <vcclr.h>

namespace BinaryAssetBuilder
{
	// The path for the file functions of C++. They take no more than 259 characters without this prefix.
	inline System::String ^GetExtendedPath( System::String ^path )
	{
		if ( path->StartsWith( "\\\\?\\" ) )
			return path;
		path = System::IO::Path::GetFullPath( path );
		// SIMEX adds a few characters.
		if ( path->Length < 240 )
			return path;
		return path->StartsWith( "\\\\" ) ? "\\\\?\\UNC" + path->Substring( 1 ) : "\\\\?\\" + path;
	}

	// The path for SIMEX, which keeps it as UTF-8 text.
	ref class FileName sealed
	{
		literal int MaxLength = 1000;

		System::IntPtr m_Text;

	public:
		FileName( System::String ^path )
		{
			System::String ^extendedPath = GetExtendedPath( path );
			if ( System::Text::Encoding::UTF8->GetByteCount( extendedPath ) > MaxLength )
				throw gcnew System::IO::PathTooLongException( System::String::Format( "The path '{0}' is too long.", path ) );
			m_Text = System::Runtime::InteropServices::Marshal::StringToCoTaskMemUTF8( extendedPath );
		}

		~FileName()
		{
			System::Runtime::InteropServices::Marshal::FreeCoTaskMem( m_Text );
		}

		const char *Get()
		{
			return (const char *)m_Text.ToPointer();
		}
	};
}
