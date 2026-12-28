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

}

namespace EALA
{
namespace Hash
{

unsigned int FastHash::GetHashCode( String ^text )
{
	IntPtr ansiText = Marshal::StringToHGlobalAnsi( text );
	unsigned int result = FastHashInternal::FastHashFn( text->Length, (const char *)ansiText.ToPointer(), text->Length );
	Marshal::FreeHGlobal( ansiText );
	return result;
}

unsigned int FastHash::GetHashCode( unsigned int hash, String ^text )
{
	IntPtr ansiText = Marshal::StringToHGlobalAnsi( text );
	unsigned int result = FastHashInternal::FastHashFn( hash, (const char *)ansiText.ToPointer(), text->Length );
	Marshal::FreeHGlobal( ansiText );
	return result;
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
