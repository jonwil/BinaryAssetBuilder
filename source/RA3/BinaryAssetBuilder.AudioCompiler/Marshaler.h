#pragma once

#include <vector>

#include "MarshalerUtils.h"
#include "SageBinaryData.h"

namespace Marshaler
{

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

template <class T, class G>
void Marshal( const char *text, T *&pointer, Relo::Tracker &tracker, const G &tag )
{
	tracker.Push( &pointer );
	Marshal( text, *pointer, tracker, tag );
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

template <class T>
void Marshal( INode *node, Relo::List<T> &destList, Relo::Tracker &tracker )
{
	if ( node )
		Marshal( node->GetChildNodes( NULL ), destList, tracker );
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

template <class E, unsigned int N>
void Marshal( const char *text, BitFlags<N, E> &target, Relo::Tracker &tracker )
{
	std::vector<char> buffer;
	unsigned int count = Utils::Tokenize( buffer, text );
	if ( !count )
		return;
	const char *token = &buffer[0];
	Relo::Tracker nullTracker;
	for ( unsigned int i = 0; i < count; i++ )
	{
		unsigned int length = strlen( token ) + 1;
		bool set = true;
		if ( *token == '+' )
		{
			set = true;
			token++;
			length--;
		}
		else if ( *token == '-' )
		{
			set = false;
			token++;
			length--;
		}
		if ( _stricmp( token, "ALL" ) == 0 )
		{
			for ( unsigned int span = 0; span < BitFlags<N, E>::NumSpans; span++ )
			{
				target.m_Value[span] = set ? 0xFFFFFFFF : 0;
			}
			token += length;
			continue;
		}
		E value = (E)-1;
		Marshal( token, value, nullTracker );
		if ( value != (E)-1 && (unsigned int)value < N )
		{
			if ( set )
			{
				target.m_Value[(unsigned int)value / 32] |= 1u << ( (unsigned int)value % 32 );
			}
			else
			{
				target.m_Value[(unsigned int)value / 32] &= ~( 1u << ( (unsigned int)value % 32 ) );
			}
		}
		token += length;
	}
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

template <class E, unsigned int N>
void EndianCorrect( BitFlags<N, E> &target, Endian::EndianHelper &endian )
{
	for ( unsigned int span = 0; span < BitFlags<N, E>::NumSpans; span++ )
	{
		endian.EndianCorrect( target.m_Value[span] );
	}
}

inline void EndianCorrect( void *&pointer, Endian::EndianHelper &endian )
{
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
void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker, const DurationTag & );
void Marshal( const char *text, SageTime &object, Relo::Tracker &tracker, const TimeTag & );
void Marshal( const char *text, float &object, Relo::Tracker &tracker, const PercentageTag & );
void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker, const StringHashTag & );

}
