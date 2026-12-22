#include <new>
#include <stdlib.h>

#include "seektable.h"

namespace Simex
{

int PackInt( unsigned char *dest, int value )
{
	int sign = ( value >> 31 ) & 1;
	int magnitude = value;
	if ( sign )
		magnitude = -1 - value;
	if ( magnitude < 0x60 )
	{
		dest[0] = (unsigned char)( ( magnitude << 1 ) | sign );
		return 1;
	}
	if ( magnitude < 0x1860 )
	{
		int packed = ( ( magnitude - 0x60 ) << 1 ) | sign | 0xc000;
		dest[0] = (unsigned char)( packed >> 8 );
		dest[1] = (unsigned char)packed;
		return 2;
	}
	if ( magnitude < 0x61860 )
	{
		int packed = ( ( magnitude - 0x1860 ) << 1 ) | sign | 0xf00000;
		dest[0] = (unsigned char)( packed >> 16 );
		dest[1] = (unsigned char)( packed >> 8 );
		dest[2] = (unsigned char)packed;
		return 3;
	}
	if ( magnitude < 0x1861860 )
	{
		int packed = ( ( magnitude - 0x61860 ) << 1 ) | sign | 0xfc000000;
		dest[0] = (unsigned char)( packed >> 24 );
		dest[1] = (unsigned char)( packed >> 16 );
		dest[2] = (unsigned char)( packed >> 8 );
		dest[3] = (unsigned char)packed;
		return 4;
	}
	dest[0] = 0xff;
	dest[1] = (unsigned char)( value >> 24 );
	dest[2] = (unsigned char)( value >> 16 );
	dest[3] = (unsigned char)( value >> 8 );
	dest[4] = (unsigned char)value;
	return 5;
}

void SeekTableEncoder::Init( int rows, int columns, int *data )
{
	mRows = rows;
	mColumns = columns;
	mpData = data;
	mpColumns = (Column *)malloc( sizeof( Column ) * columns );
	for ( int i = 0; i < mColumns; ++i )
		new ( mpColumns + i ) Column( this, i );
}

SeekTableEncoder::Column *SeekTableEncoder::NextColumn()
{
	int maxRemaining = 0;
	Column *column = NULL;
	for ( int i = 0; i < mColumns; ++i )
	{
		int remaining = mRows - mpColumns[i].mRow;
		if ( maxRemaining < remaining )
		{
			maxRemaining = remaining;
			column = &mpColumns[i];
		}
	}
	return column;
}

void SeekTableEncoder::Clear()
{
	if ( mpColumns )
	{
		free( mpColumns );
		mpColumns = NULL;
		mRows = 0;
		mColumns = 0;
		mpData = NULL;
	}
}

void SeekTableEncoder::Column::FindRun( Run &run )
{
	int stride = mpEncoder->mColumns;
	int *end = mpEncoder->mpData + mpEncoder->mRows * stride;
	int *p = mpEncoder->mpData + mRow * stride + mIndex;
	run.value = *p;
	int last = *p;
	p += stride;
	// SDK bug: the second row is read even for a single remaining row.
	run.repeat = *p == last;
	run.length = 2;
	last = *p;
	p += stride;
	if ( run.repeat )
	{
		while ( p < end && *p == run.value )
		{
			++run.length;
			p += stride;
		}
	}
	else
	{
		while ( p < end )
		{
			// SDK bug: the bounds test counts two integers instead of two rows.
			if ( *p == last && p + 2 < end && p[stride] == last && p[stride * 2] == last )
			{
				--run.length;
				break;
			}
			++run.length;
			last = *p;
			p += stride;
		}
	}
}

int SeekTableEncoder::Column::Encode( Buffer &buffer )
{
	int bytes = 0;
	int value;
	Run run;
	run.value = 0;
	run.length = 0;
	run.repeat = false;
	if ( mRemaining <= 0 )
	{
		FindRun( run );
		int length = run.length;
		int count = length - 1;
		if ( !run.repeat )
			count = 1 - length;
		int packed = PackInt( buffer.Append( 5 ), count );
		buffer.Commit( packed );
		bytes += packed;
		if ( run.repeat )
			value = run.value;
		else
		{
			mRemaining = length;
			value = run.value;
		}
	}
	else
		value = mpEncoder->mpData[mRow * mpEncoder->mColumns + mIndex];
	int delta = value - mLast;
	mLast = value;
	int size = PackInt( buffer.Append( 5 ), delta );
	buffer.Commit( size );
	bytes += size;
	if ( mRemaining > 0 )
	{
		++mRow;
		--mRemaining;
	}
	else
		mRow += run.length;
	return bytes;
}

int SeekTableEncoder::Encode( Buffer &buffer )
{
	int bytes = 0;
	Column *column;
	do
	{
		column = NextColumn();
		if ( column )
			bytes += column->Encode( buffer );
	} while ( column );
	return bytes;
}

}
