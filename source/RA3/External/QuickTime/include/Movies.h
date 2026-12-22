#ifndef MOVIES_H
#define MOVIES_H

#include <QTML.h>

#pragma pack( push, 2 )

typedef long TimeValue;
typedef short ScriptCode;
typedef unsigned long UnsignedFixed;
typedef struct MovieRecord *Movie;
typedef struct TrackRecord *Track;
typedef struct MediaRecord *Media;
typedef struct ComponentInstanceRecord *ComponentInstance;
typedef struct SndListResource *SndListPtr;
typedef SndListPtr *SndListHandle;

struct SoundComponentData
{
	long flags;
	OSType format;
	short numChannels;
	short sampleSize;
	UnsignedFixed sampleRate;
	long sampleCount;
	unsigned char *buffer;
	long reserved;
};

#pragma pack( pop )

enum
{
	fsRdPerm = 1
};

enum
{
	smCurrentScript = -2
};

enum
{
	newMovieActive = 1 << 0
};

enum
{
	movieTrackCharacteristic = 1 << 1
};

enum
{
	createMovieFileDeleteCurFile = 1L << 31
};

extern "C"
{
	StringPtr c2pstr( char *aStr );
	OSErr FSMakeFSSpec( short vRefNum, long dirID, ConstStr255Param fileName, FSSpec *spec );
	Handle NewHandle( Size byteCount );
	void DisposeHandle( Handle h );
	OSErr ParseSndHeader( SndListHandle sndHandle, SoundComponentData *sndInfo, unsigned long *numFrames,
		unsigned long *dataOffset );
	OSErr EnterMovies( void );
	void ExitMovies( void );
	OSErr OpenMovieFile( const FSSpec *fileSpec, short *resRefNum, SInt8 permission );
	OSErr CloseMovieFile( short resRefNum );
	OSErr NewMovieFromFile( Movie *theMovie, short resRefNum, short *resId, StringPtr resName, short newMovieFlags,
		Boolean *dataRefWasChanged );
	TimeValue GetMovieDuration( Movie theMovie );
	OSErr PutMovieIntoTypedHandle( Movie theMovie, Track targetTrack, OSType handleType, Handle publicMovie, TimeValue start,
		TimeValue dur, long flags, ComponentInstance userComp );
	long GetMovieTrackCount( Movie theMovie );
	Track GetMovieIndTrackType( Movie theMovie, long index, OSType trackType, long flags );
	Media GetTrackMedia( Track theTrack );
	OSErr ConvertMovieToFile( Movie theMovie, Track onlyTrack, FSSpec *outputFile, OSType fileType, OSType creator,
		ScriptCode scriptTag, short *resID, long flags, ComponentInstance userComp );
}

#endif
