#pragma once

namespace BinaryAssetBuilder
{
	ref class AnsiString sealed
	{
		System::IntPtr m_Text;

	public:
		AnsiString( System::String ^text )
			: m_Text( System::Runtime::InteropServices::Marshal::StringToHGlobalAnsi( text ) )
		{
		}

		~AnsiString()
		{
			System::Runtime::InteropServices::Marshal::FreeHGlobal( m_Text );
		}

		const char *Get()
		{
			return (const char *)m_Text.ToPointer();
		}
	};
}
