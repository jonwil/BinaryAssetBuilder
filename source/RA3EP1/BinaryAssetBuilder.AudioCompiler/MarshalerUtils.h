#pragma once

#include "FastHash.h"
#include <EASTL/algorithm.h>
#include <EASTL/string.h>
#include <algorithm>
#include <memory>
#include "MarshalerInterfaces.h"
#include "Endian.h"
#include "Tracker.h"
#include <math.h>
#include "SageBinaryDataSupport.h"

template <class T>
struct EnumNameGetter
{
	struct EnumPair
	{
		const char *m_name;
		int m_value;

		friend bool operator<( const EnumPair &pair, int value )
		{
			return pair.m_value < value;
		}

		friend bool operator<( int value, const EnumPair &pair )
		{
			return value < pair.m_value;
		}

		friend bool operator<( const EnumPair &left, const EnumPair &right )
		{
			return left.m_value < right.m_value;
		}
	};

	static const T GetValue( const char *enumName, bool *bFound );
	static const char *GetName( const T enumVal, const char *notFoundVal );
};

namespace EnumLookup
{

template <class T>
const T *FindNVPair( const char *at, const T *app, const unsigned int an )
{
	unsigned int low = 0;
	unsigned int high = an;
	while ( low < high )
	{
		unsigned int mid = ( low + high ) >> 1;
		int result = strcmp( at, app[mid].m_name );
		if ( result == 0 )
			return &app[mid];
		if ( result > 0 )
			low = mid + 1;
		else
			high = mid;
	}
	return NULL;
}

}

namespace Marshaler
{

struct NullState
{
};

namespace Utils
{

bool IsEqual( const eastl::string &left, const char *right )
{
	return left == eastl::string( right );
}

unsigned int Tokenize( std::auto_ptr<char> &buffer, const char *text )
{
	// SDK bug: the auto_ptr frees the array with delete, not delete[].
	buffer.reset( new char[strlen( text ) + 1] );
	char *dest = buffer.get();
	unsigned int count = 0;
	while ( *text )
	{
		while ( isspace( (unsigned char)*text ) && *text )
		{
			text++;
		}
		if ( !*text )
			break;
		while ( !isspace( (unsigned char)*text ) && *text )
		{
			*dest++ = *text++;
		}
		*dest++ = 0;
		count++;
	}
	return count;
}

char CharToLower( char src )
{
	return (char)tolower( src );
}

}

template <class T>
void Marshal( const char *text, Relo::String<T> &string, Relo::Tracker &tracker );

void Marshal( const char *text, Relo::AssetId &string, Relo::Tracker &tracker )
{
	Marshal( text, (Relo::String<char> &)string, tracker );
}

void Marshal( const char *text, Relo::DataBlob &object, Relo::Tracker &tracker )
{
	object.m_data = NULL;
	object.m_size = 0;
	FILE *file = fopen( text, "rb" );
	if ( file )
	{
		fseek( file, 0, SEEK_END );
		unsigned int size = ftell( file );
		object.m_size = size;
		tracker.Push( (char **)&object.m_data, size );
		fseek( file, 0, SEEK_SET );
		if ( fread( object.m_data, 1, size, file ) != size )
			object.m_size = 0;
		fclose( file );
		tracker.Pop();
	}
}

}
