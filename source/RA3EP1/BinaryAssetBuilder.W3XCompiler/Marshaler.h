#pragma once

#include <vector>

#include "FastHash.h"
#include <EASTL/algorithm.h>
#include <EASTL/set.h>
#include <EASTL/string.h>
#include <algorithm>
#include <memory>
#include "MarshalerInterfaces.h"
#include "Endian.h"
#include "Tracker.h"
#include "SageBinaryData.h"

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

unsigned int Tokenize( std::vector<char> &buffer, const char *text )
{
	buffer.resize( strlen( text ) + 1 );
	char *dest = &buffer[0];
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

void EndianCorrect( Relo::AssetId &string, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( string.m_length );
}

void Marshal( const char *text, Relo::AssetId &string, Relo::Tracker &tracker )
{
	Marshal( text, (Relo::String<char> &)string, tracker );
}

inline bool IsHexadecimal( const char *text )
{
	return text[0] == '0' && ( text[1] == 'x' || text[1] == 'X' );
}

template <class S>
void Marshal( const char *text, unsigned int &object, S &state )
{
	object = strtoul( text, NULL, IsHexadecimal( text ) ? 16 : 10 );
}

template <class T, class S>
void Marshal( IValue *value, T &object, S &state )
{
	if ( value )
	{
		Marshal( value->GetText(), object, state );
		value->Release();
	}
}

template <class T, class S, class G>
void Marshal( IValue *value, T &object, S &state, const G &tag )
{
	if ( value )
	{
		Marshal( value->GetText(), object, state, tag );
		value->Release();
	}
}

template <class T, class S>
void Marshal( INode *node, T &object, S &state )
{
	if ( node )
		Marshal( node->GetValue(), object, state );
}

template <class T>
void Marshal( INode *node, T *&pointer, Relo::Tracker &tracker )
{
	if ( node )
	{
		tracker.Push( &pointer );
		Marshal( node, *pointer, tracker );
		tracker.Pop();
	}
}

template <class T>
void Marshal( const char *text, T *&pointer, Relo::Tracker &tracker )
{
	tracker.Push( &pointer );
	Marshal( text, *pointer, tracker );
	tracker.Pop();
}

template <class T>
void Marshal( IList *list, Relo::List<T> &target, Relo::Tracker &tracker )
{
	if ( !list )
		return;
	unsigned int count = list->GetCount();
	target.m_count = count;
	if ( count )
	{
		tracker.Push( &target.m_items, count );
		for ( unsigned int i = 0; i < count; i++ )
		{
			Marshal( list->GetNextNode().GetNode(), target.m_items[i], tracker );
		}
		tracker.Pop();
	}
	list->Release();
}

template <class T, int N>
void Marshal( IList *list, Relo::SizedList<T, N> &target, Relo::Tracker &tracker )
{
	Marshal( list, (Relo::List<T> &)target, tracker );
}

template <class T>
void Marshal( INode *node, Relo::List<T> &destList, Relo::Tracker &tracker )
{
	if ( node )
		Marshal( node->GetChildNodes( NULL ), destList, tracker );
}

template <class T>
void Marshal( const char *text, Relo::List<T> &target, Relo::Tracker &tracker )
{
	std::vector<char> buffer;
	unsigned int count = Utils::Tokenize( buffer, text );
	if ( !count )
		return;
	target.m_count = count;
	tracker.Push( &target.m_items, count );
	const char *token = &buffer[0];
	for ( unsigned int i = 0; i < count; i++ )
	{
		Marshal( token, target.m_items[i], tracker );
		token += strlen( token ) + 1;
	}
	tracker.Pop();
}

template <class T>
void Marshal( const char *text, Relo::String<T> &string, Relo::Tracker &tracker )
{
	unsigned int length = strlen( text );
	string.m_length = length;
	tracker.Push( &string.m_text, length + 1 );
	T *dest = (T *)string.m_text;
	do
	{
		*dest = *text++;
	} while ( *dest++ );
	tracker.Pop();
}

template <class T, class F>
void Marshal( const char *text, Relo::AssetReference<T, F> &reference, Relo::Tracker &tracker )
{
	const char *separator = strchr( text, '\\' );
	if ( !separator )
		return;
	separator++;
	unsigned int instance = atoi( separator );
	void *location = &reference;
	tracker.AddReference( location, instance );
}

template <class T>
void Marshal( const char *text, TypedAssetId<T> &reference, Relo::Tracker &tracker )
{
	eastl::string name( text );
	eastl::transform( name.begin(), name.end(), name.begin(), Utils::CharToLower );
	reference.m_InstanceId = FastHash( name.c_str(), name.length() );
}

template <class T, class S>
void MarshalSinglePolymorphic( INode *node, T &target, S &state )
{
	if ( !node )
		return;
	IList *list = node->GetChildNodes( NULL );
	if ( list )
	{
		if ( list->GetCount() == 1 )
			Marshal( list->GetNextNode().GetNode(), target, state );
		list->Release();
	}
}

template <class T, class B>
void MarshalPolymorphicType( INode *node, B *&pointer, Relo::Tracker &tracker )
{
	T *object = (T *)tracker.Push( (void **)&pointer, sizeof( T ), 1 );
	Marshal( node, *object, tracker );
	tracker.Pop();
	object->m_typeId = T::TypeId;
	// Compiles only where T derives from B; the assignment keeps the local from being reported unused.
	B *base = object;
	base = base;
}

template <class B>
void MarshalUnknownPolymorphicType( INode *node, B *&pointer, Relo::Tracker &tracker )
{
	B *object = (B *)tracker.Push( (void **)&pointer, sizeof( B ), 1 );
	Marshal( node, *object, tracker );
	tracker.Pop();
	object->m_typeId = 0;
}

inline void EndianCorrect( bool &object, Endian::EndianHelper &endian )
{
}

inline void EndianCorrect( unsigned char &object, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( object );
}

inline void EndianCorrect( unsigned short &object, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( object );
}

inline void EndianCorrect( int &object, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( object );
}

inline void EndianCorrect( unsigned int &object, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( object );
}

inline void EndianCorrect( float &object, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( object );
}

inline void EndianCorrect( SageTime &object, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( (unsigned int &)object.Value );
}

template <class E>
void EndianCorrect( E &object, Endian::EndianHelper &endian )
{
	object = (E)endian.EndianToPlatform( (int)object );
}

template <class T>
void EndianCorrect( Relo::String<T> &string, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( string.m_length );
}

template <class T, class F>
void EndianCorrect( Relo::AssetReference<T, F> &reference, Endian::EndianHelper &endian )
{
}

template <class T>
void EndianCorrect( TypedAssetId<T> &reference, Endian::EndianHelper &endian )
{
	endian.EndianCorrect( reference.m_InstanceId );
}

template <class T>
void EndianCorrect( T *&pointer, Endian::EndianHelper &endian )
{
	if ( pointer )
		EndianCorrect( *pointer, endian );
}

template <class T>
void EndianCorrect( Relo::List<T> &list, Endian::EndianHelper &endian )
{
	for ( T *it = list.begin(), *end = list.end(); it != end; ++it )
	{
		EndianCorrect( *it, endian );
	}
	endian.EndianCorrect( list.m_count );
}

template <class T, int N>
void EndianCorrect( Relo::SizedList<T, N> &target, Endian::EndianHelper &endian )
{
	EndianCorrect( (Relo::List<T> &)target, endian );
}

template <class T, class B>
void EndianCorrectPolymorphicType( B *&pointer, Endian::EndianHelper &endian )
{
	T *object = static_cast<T *>( pointer );
	EndianCorrect( *object, endian );
	// Compiles only where T derives from B; the assignment keeps the local from being reported unused.
	B *base = object;
	base = base;
}

template <class B>
void EndianCorrectUnknownPolymorphicType( B *&pointer, Endian::EndianHelper &endian )
{
	EndianCorrect( *pointer, endian );
}

void Marshal( const char *text, unsigned short &object, Relo::Tracker &tracker );
void Marshal( const char *text, int &object, Relo::Tracker &tracker );
void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker );
void Marshal( const char *text, float &object, Relo::Tracker &tracker );
void Marshal( const char *text, bool &object, Relo::Tracker &tracker );
void Marshal( const char *text, unsigned char &object, Relo::Tracker &tracker );
void Marshal( const char *text, SageTime &object, Relo::Tracker &tracker, const TimeTag & );

}
