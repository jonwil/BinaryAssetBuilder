#pragma once

#include <stddef.h>

namespace Simex
{

class FileHandle;

class Buffer
{
public:
	Buffer() : mpData( NULL ), mCapacity( 0 ), mSize( 0 ) {}
	~Buffer() { Clear(); }

	void Clear();
	void Grow( int size );

	unsigned char *Append( int size )
	{
		int end = mSize + size;
		if ( mCapacity < end )
			Grow( end );
		return mpData + mSize;
	}

	void Commit( int size ) { mSize += size; }

	unsigned char *mpData;
	int mCapacity;
	int mSize;
};

class SeekTable
{
public:
	SeekTable( FileHandle *file )
		: mpFile( file ), mVersion( 0 ), mNumEntries( 0 ), mLatency( 0 ) {}
	~SeekTable();
	void AddEntry( int offset, int numSamples, bool newFeed, void *data, int size );
	void Write();

	FileHandle *mpFile;
	Buffer mEntries;
	Buffer mSeekData;
	int mVersion;
	int mNumEntries;
	unsigned short mLatency;
};

class SeekTableEncoder
{
public:
	SeekTableEncoder() : mpColumns( NULL ), mpData( NULL ), mRows( 0 ), mColumns( 0 ) {}
	~SeekTableEncoder() { Clear(); }
	void Init( int rows, int columns, int *data );
	void Clear();
	int Encode( Buffer &buffer );

private:
	struct Run
	{
		int value;
		bool repeat;
		int length;
	};

	struct Column
	{
		Column( SeekTableEncoder *encoder, int index )
			: mpEncoder( encoder ), mIndex( index ), mRow( 0 ), mLast( 0 ), mRemaining( 0 ) {}

		void FindRun( Run &run );
		int Encode( Buffer &buffer );

		SeekTableEncoder *mpEncoder;
		int mIndex;
		int mRow;
		int mLast;
		int mRemaining;
	};

	Column *NextColumn();

	Column *mpColumns;
	int *mpData;
	int mRows;
	int mColumns;
};

}
