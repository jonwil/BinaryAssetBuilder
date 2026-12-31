#pragma once

#include <vector>

#include <algorithm>
#include <memory>
#include <string>
#include <math.h>

#include "FastHash.h"
#include "Endian.h"
#include "Tracker.h"
#include "MarshalerInterfaces.h"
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

unsigned int Tokenize( std::vector<char> &buffer, const char *text );
char CharToLower( char src );

}

template <class T>
void Marshal( const char *text, Relo::String<T> &string, Relo::Tracker &tracker );

void Marshal( const char *text, Relo::AssetId &string, Relo::Tracker &tracker );
void Marshal( const char *text, Relo::DataBlob &object, Relo::Tracker &tracker );

template <class S>
void Marshal( const char *text, unsigned short &object, S &state )
{
	sscanf( text, "%hu", &object );
}

template <class S>
void Marshal( const char *text, short &object, S &state )
{
	object = atoi( text );
}

inline bool IsHexadecimal( const char *text )
{
	return text[0] == '0' && ( text[1] == 'x' || text[1] == 'X' );
}

template <class S>
void Marshal( const char *text, int &object, S &state )
{
	object = IsHexadecimal( text ) ? (int)strtoul( text, NULL, 16 ) : atoi( text );
}

template <class S>
void Marshal( const char *text, unsigned int &object, S &state )
{
	sscanf( text, IsHexadecimal( text ) ? "%x" : "%u", &object );
}

template <class S>
void Marshal( const char *text, float &object, S &state )
{
	object = (float)atof( text );
}

template <class S>
void Marshal( const char *text, bool &object, S &state )
{
	object = *text == '1' || *text == 't' || *text == 'T';
}

template <class S>
void Marshal( const char *text, char &object, S &state )
{
	object = atoi( text );
}

template <class S>
void Marshal( const char *text, unsigned char &object, S &state )
{
	object = atoi( text );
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
	{
		Marshal( node->GetValue(), object, state );
		node->Release();
	}
}

template <class T>
void Marshal( INode *node, T *&pointer, Relo::Tracker &tracker )
{
	if ( !node )
		return;
	tracker.Push( &pointer );
	Marshal( node, *pointer, tracker );
	tracker.Pop();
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
	target.m_count = tracker.ByteSwapped( count );
	if ( count )
	{
		tracker.Push( &target.m_items, count );
		for ( unsigned int i = 0; i < count; i++ )
		{
			INode *node = list->GetNextNode();
			Marshal( node, target.m_items[i], tracker );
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
	if ( !node )
		return;
	Marshal( node->GetChildNodes( NULL ), destList, tracker );
	node->Release();
}

template <class T>
void Marshal( const char *text, Relo::List<T> &target, Relo::Tracker &tracker )
{
	std::vector<char> buffer;
	unsigned int count = Utils::Tokenize( buffer, text );
	if ( !count )
		return;
	target.m_count = tracker.ByteSwapped( count );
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
	string.m_length = tracker.ByteSwapped( length );
	unsigned int size = length + 1;
	tracker.Push( &string.m_text, size );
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
	std::string name( text );
	std::transform( name.begin(), name.end(), name.begin(), Utils::CharToLower );
	reference.m_InstanceId = tracker.ByteSwapped( FastHash( name.c_str(), name.length() ) );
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
	for ( unsigned int span = 0; span < BitFlags<N, E>::NumSpans; span++ )
	{
		tracker.EndianCorrect( target.m_Value[span] );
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
			Marshal( list->GetNextNode(), target, state );
		list->Release();
	}
	node->Release();
}

template <class T, class B>
void MarshalPolymorphicType( INode *node, B *&pointer, Relo::Tracker &tracker )
{
	T *object = tracker.Push( (T **)&pointer );
	Marshal( node, *object, tracker );
	tracker.Pop();
	object->m_typeId = tracker.ByteSwapped( (unsigned int)T::TypeId );
	// Compiles only where T derives from B; the assignment keeps the local from being reported unused.
	B *base = object;
	base = base;
}

template <class B>
void MarshalUnknownPolymorphicType( INode *node, B *&pointer, Relo::Tracker &tracker )
{
	B *object = tracker.Push( &pointer );
	Marshal( node, *object, tracker );
	tracker.Pop();
	object->m_typeId = 0;
}

void Marshal( INode *node, SageBinaryData::W3DMeshMarshalerHelper &object, Relo::Tracker &state );
void Marshal( INode *node, SageBinaryData::BaseAssetType &object, Relo::Tracker &tracker );
void Marshal( INode *node, SageBinaryData::BaseInheritableAsset &object, Relo::Tracker &tracker );
void Marshal( const char *text, unsigned short &object, Relo::Tracker &tracker );
void Marshal( const char *text, short &object, Relo::Tracker &tracker );
void Marshal( const char *text, int &object, Relo::Tracker &tracker );
void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker );
void Marshal( const char *text, float &object, Relo::Tracker &tracker );
void Marshal( const char *text, float &object, Relo::Tracker &tracker, const PercentageTag & );
void Marshal( const char *text, float *&object, Relo::Tracker &tracker, const PercentageTag &dummy );
void Marshal( INode *node, float &object, Relo::Tracker &tracker, const PercentageTag & );
void Marshal( INode *node, float *&object, Relo::Tracker &tracker, const PercentageTag &dummy );
void Marshal( const char *text, float &object, Relo::Tracker &tracker, const PositiveNonZeroRealTag & );
void Marshal( const char *text, float *&object, Relo::Tracker &tracker, const PositiveNonZeroRealTag &dummy );
void Marshal( const char *text, float &object, Relo::Tracker &tracker, const AngleTag & );
void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker, const DurationTag & );
void Marshal( const char *text, float &object, Relo::Tracker &tracker, const VelocityTag & );
void Marshal( const char *text, TextureFileData &texture, Relo::Tracker &tracker );
void Marshal( const char *text, SageBinaryData::AudioFileRuntime &runtimeData, Relo::Tracker &tracker );
void Marshal( INode *node, Color &object, Relo::Tracker &tracker );
void Marshal( const char *text, StringHash &object, Relo::Tracker &tracker );
void Marshal( const char *text, SageAngle &object, Relo::Tracker &tracker );
void Marshal( const char *text, SageTime &object, Relo::Tracker &tracker );
void Initialize( Coord3D &object, Relo::Tracker &tracker, float x, float y, float z );
void Initialize( Coord2D &object, Relo::Tracker &tracker, float x, float y );
void Initialize( Vector4 &object, Relo::Tracker &tracker, float x, float y, float z, float w );
void Initialize( Vector3 &object, Relo::Tracker &tracker, float x, float y, float z );
void Initialize( Vector2 &object, Relo::Tracker &tracker, float x, float y );
void Initialize( Quaternion &object, Relo::Tracker &tracker, float x, float y, float z, float w );
void Initialize( Color &object, Relo::Tracker &tracker, unsigned char r, unsigned char g, unsigned char b, unsigned char a );
void Initialize( RGBColor &object, Relo::Tracker &tracker, float r, float g, float b );
void Initialize( SageBinaryData::RandomVariable &object, Relo::Tracker &tracker, float low, float high, DistributionType type = DistributionType_UNIFORM );

}
