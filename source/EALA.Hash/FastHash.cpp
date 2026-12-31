#include "Stdafx.h"
#include "FastHash.h"

using namespace System;
using namespace System::Runtime::InteropServices;

namespace FastHashInternal
{

#define get16bits( d ) ( *( (const unsigned short *)( d ) ) )

// Paul Hsieh's SuperFastHash in its first published form, begun at a caller's value.
unsigned int FastHashFn( unsigned int hash, const char *data, unsigned int len )
{
	unsigned int tmp;
	unsigned int rem;

	if ( len <= 0 || data == NULL )
		return 0;

	rem = len & 3;
	len >>= 2;

	for ( ; len > 0; len-- )
	{
		hash += get16bits( data );
		tmp = ( get16bits( data + 2 ) << 11 ) ^ hash;
		hash = ( hash << 16 ) ^ tmp;
		data += 2 * sizeof( unsigned short );
		hash += hash >> 11;
	}

	switch ( rem )
	{
	case 3:
		hash += get16bits( data );
		hash ^= hash << 16;
		hash ^= data[sizeof( unsigned short )] << 18;
		hash += hash >> 11;
		break;
	case 2:
		hash += get16bits( data );
		hash ^= hash << 11;
		hash += hash >> 17;
		break;
	case 1:
		hash += *data;
		hash ^= hash << 10;
		hash += hash >> 1;
	}

	hash ^= hash << 3;
	hash += hash >> 5;
	hash ^= hash << 2;
	hash += hash >> 15;
	hash ^= hash << 10;

	return hash;
}

// The same for text whose characters are all ASCII, so that each stands for one byte. Returns false for any other text.
bool TryHashAscii( unsigned int &hash, const wchar_t *text, unsigned int len )
{
	unsigned int all = 0;
	for ( unsigned int i = 0; i < len; i++ )
		all |= text[i];
	if ( all >= 0x80 )
		return false;

	if ( len == 0 )
	{
		hash = 0;
		return true;
	}

	unsigned int value = hash;
	unsigned int rem = len & 3;
	for ( len >>= 2; len > 0; len-- )
	{
		value += text[0] | text[1] << 8;
		value = ( value << 16 ) ^ ( ( text[2] | text[3] << 8 ) << 11 ) ^ value;
		text += 4;
		value += value >> 11;
	}

	switch ( rem )
	{
	case 3:
		value += text[0] | text[1] << 8;
		value ^= value << 16;
		value ^= text[2] << 18;
		value += value >> 11;
		break;
	case 2:
		value += text[0] | text[1] << 8;
		value ^= value << 11;
		value += value >> 17;
		break;
	case 1:
		value += *text;
		value ^= value << 10;
		value += value >> 1;
	}

	value ^= value << 3;
	value += value >> 5;
	value ^= value << 2;
	value += value >> 15;
	value ^= value << 10;

	hash = value;
	return true;
}

}

namespace EALA
{
namespace Hash
{

unsigned int FastHash::GetHashCode( String ^text )
{
	return GetHashCode( text->Length, text );
}

unsigned int FastHash::GetHashCode( unsigned int hash, String ^text )
{
	pin_ptr<const wchar_t> characters = PtrToStringChars( text );
	if ( FastHashInternal::TryHashAscii( hash, characters, text->Length ) )
		return hash;

	IntPtr ansiText = Marshal::StringToHGlobalAnsi( text );
	unsigned int result = FastHashInternal::FastHashFn( hash, (const char *)ansiText.ToPointer(), text->Length );
	Marshal::FreeHGlobal( ansiText );
	return result;
}

unsigned int FastHash::GetHashCode( unsigned int hash, array<wchar_t> ^text, int length )
{
	if ( length < 0 || length > text->Length )
		throw gcnew ArgumentOutOfRangeException( "length" );
	if ( length == 0 )
		return 0;
	pin_ptr<wchar_t> characters = &text[0];
	if ( FastHashInternal::TryHashAscii( hash, characters, length ) )
		return hash;
	return GetHashCode( hash, gcnew String( text, 0, length ) );
}

unsigned int FastHash::GetHashCode( array<unsigned char> ^buffer )
{
	return GetHashCode( buffer, buffer->Length );
}

unsigned int FastHash::GetHashCode( array<unsigned char> ^buffer, int length )
{
	if ( length < 0 || length > buffer->Length )
		throw gcnew ArgumentOutOfRangeException( "length" );
	if ( length == 0 )
		return 0;
	pin_ptr<unsigned char> data = &buffer[0];
	return FastHashInternal::FastHashFn( length, (const char *)data, length );
}

unsigned int FastHash::GetHashCode( unsigned int hash, array<unsigned char> ^buffer )
{
	return GetHashCode( hash, buffer, buffer->Length );
}

unsigned int FastHash::GetHashCode( unsigned int hash, array<unsigned char> ^buffer, int length )
{
	if ( length < 0 || length > buffer->Length )
		throw gcnew ArgumentOutOfRangeException( "length" );
	if ( length == 0 )
		return 0;
	pin_ptr<unsigned char> data = &buffer[0];
	return FastHashInternal::FastHashFn( hash, (const char *)data, length );
}

}
}
