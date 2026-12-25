#pragma once

#include "Tracker.h"
#include "SageBinaryData.h"
#include "DataInitializers.h"

namespace Tokenized
{

struct ProcTableElement
{
	unsigned int m_Name;
	unsigned int m_Type;
	void *m_Data;
};

}

namespace Tokenizer
{

template <class T, class S>
void Tokenize( void *&table, T &object, S &state )
{
	state.BookmarkMemberOffset( &object, table );
}

template <class T>
void Tokenize( void *&table, T *&pointer, Relo::Tracker &tracker )
{
	if ( pointer )
		Tokenize( table, *pointer, tracker );
	else
		table = NULL;
}

template <class T>
void Tokenize( void *&table, TypedAssetId<T> &reference, Relo::Tracker &tracker )
{
	tracker.BookmarkMemberOffset( &reference, table );
}

template <class T>
void Tokenize( void *&table, Relo::List<T> &list, Relo::Tracker &tracker )
{
	Tokenized::ProcTableElement *element = tracker.Push( (Tokenized::ProcTableElement **)&table, list.m_count + 1 );
	element->m_Type = 0x5D448FD8;
	element->m_Name = 0x6C827073;
	Tokenize( element->m_Data, list.m_count, tracker );
	++element;
	for ( unsigned int i = 0; i < list.m_count; i++, element++ )
	{
		element->m_Type = 0;
		element->m_Name = 0xB151A0EB;
		Tokenize( element->m_Data, list.m_items[i], tracker );
	}
	tracker.Pop();
}

template <class T, int N>
void Tokenize( void *&table, Relo::SizedList<T, N> &list, Relo::Tracker &tracker )
{
	Tokenize( table, (Relo::List<T> &)list, tracker );
}

template <class T, class C>
void Tokenize( void *&table, Relo::SortedList<T, C> &list, Relo::Tracker &tracker )
{
	Tokenize( table, (Relo::List<T> &)list, tracker );
}

template <class T, class B>
void TokenizePolymorphicType( void *&table, B *&pointer, Relo::Tracker &tracker )
{
	T *object = static_cast<T *>( pointer );
	Tokenize( table, *object, tracker );
	// Compiles only where T derives from B; the assignment keeps the local from being reported unused.
	B *base = object;
	base = base;
}

void Tokenize( void *&table, SageBinaryData::WeaponTemplate &object, Relo::Tracker &state );
void Tokenize( void *&table, SageBinaryData::ArmorTemplate &object, Relo::Tracker &state );
void Tokenize( void *&table, SageBinaryData::GameObject &object, Relo::Tracker &state );

}
