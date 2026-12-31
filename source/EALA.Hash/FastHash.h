#pragma once

namespace EALA
{
namespace Hash
{

public ref class FastHash
{
public:
	static unsigned int GetHashCode( System::String ^text );
	static unsigned int GetHashCode( unsigned int hash, System::String ^text );
	static unsigned int GetHashCode( unsigned int hash, array<wchar_t> ^text, int length );
	static unsigned int GetHashCode( array<unsigned char> ^buffer );
	static unsigned int GetHashCode( array<unsigned char> ^buffer, int length );
	static unsigned int GetHashCode( unsigned int hash, array<unsigned char> ^buffer );
	static unsigned int GetHashCode( unsigned int hash, array<unsigned char> ^buffer, int length );
};

}
}
