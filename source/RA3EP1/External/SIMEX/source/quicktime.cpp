#include <string.h>
#include <windows.h>

#include <QTML.h>
#include <Movies.h>

#include "simexi.h"

struct QTFILE
{
	int Unknown00;
	short resrefnum;
	short resid;
	int Unknown08;
	Movie movie;
	int Unknown10;
};

struct QTFILE QTFILE;

int findchunk2( Simex::FileHandle *g, const char *id )
{
	__int64 maxoffset;
	int offset = 0;
	unsigned char rawid[4];

	maxoffset = Simex::FileHandle::Len( g );
	maxoffset -= 3;
	Simex::FileHandle::Seek( g, 0 );
	while ( offset < maxoffset )
	{
		Simex::FileHandle::Read( g, rawid, 4 );
		if ( !strncmp( (const char *)rawid, id, 4 ) )
		{
			Simex::FileHandle::Seek( g, offset );
			return offset;
		}
		offset++;
		Simex::FileHandle::Seek( g, offset );
	}
	return -1;
}

int aboutqtime( SABOUT *about )
{
	about->Unknown000[0] = -1;
	about->Unknown008[0] = -1;
	about->importsamplereps[0] = SIMEX_S16B_INT;
	about->importsamplereps[1] = SIMEX_S8_INT;
	about->importsamplereps[2] = SIMEX_S16L_INT;
	about->importsamplereps[3] = -1;
	about->Unknown040 = 1;
	about->maxchannels = 2;
	about->canimport = 1;
	about->canexport = 0;
	strcpy( about->name, "quicktime" );
	strcpy( about->description, "Quicktime Movie" );
	return 1;
}

int isqtime( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	if ( !g )
		return 0;
	int result = 0;
	unsigned char atomheader[8];

	if ( Simex::FileHandle::Read( g, atomheader, 8 ) )
	{
		if ( !strncmp( (const char *)&atomheader[4], "wide", 4 ) && Simex::FileHandle::GetM( atomheader, 4 ) == 8 )
			Simex::FileHandle::Seek( g, 8 );
		else
			Simex::FileHandle::Seek( g, 0 );
	}
	if ( Simex::FileHandle::Read( g, atomheader, 8 ) && ( !strncmp( (const char *)&atomheader[4], "mdat", 4 ) || !strncmp( (const char *)&atomheader[4], "moov", 4 ) ) )
		result = 100;
	return result;
}

static void expandtofullpath( char *dst, char *filename );

int GetInfo( SINSTANCE *instance, SINFO **info, int element )
{
	int retval = 1;
	Handle soundhandle = NULL;
	char name[512];
	unsigned long offset;
	SINFO *newinfo = NULL;
	OSErr error;
	unsigned long frames;
	SSOUND *cursound;
	SoundComponentData soundinfo;
	FSSpec spec;
	TimeValue moviedur;
	StringPtr pascalpath;

	*info = NULL;
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from a patch element other than 0 was made." );
		return 0;
	}
	*info = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
	newinfo = *info;
	if ( !newinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for an SINFO structure." );
		return 0;
	}
	SIMEX_defaultsinfo( newinfo );
	cursound = newinfo->sound[0];
	if ( InitializeQTML( 0 ) || EnterMovies() )
	{
		SIMEXI_setlasterr( "Couldn't initialize quicktime library - go to www.quicktime.com and do a full install of quicktime run-time if you haven't." );
		return 0;
	}
	strcpy( name, instance->filename );
	expandtofullpath( name, instance->filename );
	pascalpath = c2pstr( name );
	FSMakeFSSpec( 0, 0, pascalpath, &spec );
	OpenMovieFile( &spec, &QTFILE.resrefnum, fsRdPerm );
	error = NewMovieFromFile( &QTFILE.movie, QTFILE.resrefnum, &QTFILE.resid, NULL, newMovieActive, NULL );
	if ( error )
	{
		SIMEXI_setlasterr( "Could not load Quicktime movie data" );
		return 0;
	}
	soundhandle = NewHandle( 4 );
	moviedur = GetMovieDuration( QTFILE.movie );
	error = PutMovieIntoTypedHandle( QTFILE.movie, NULL, 'snd ', soundhandle, 0, moviedur, 0, NULL );
	if ( error )
	{
		SIMEXI_setlasterr( "Could not find audio info in Quicktime movie" );
		return 0;
	}
	error = ParseSndHeader( (SndListHandle)soundhandle, &soundinfo, &frames, &offset );
	if ( error )
	{
		SIMEXI_setlasterr( "Could not parse sound header" );
		return 0;
	}
	cursound->channels = (char)soundinfo.numChannels;
	switch ( soundinfo.format )
	{
	case 'raw ':
		cursound->samplerep = SIMEX_U8_INT;
		break;
	case 'twos':
		cursound->samplerep = SIMEX_S16B_INT;
		break;
	case 'sowt':
		cursound->samplerep = SIMEX_S16L_INT;
		break;
	default:
		SIMEXI_setlasterr( "Unrecognized audio format in Quicktime Movie" );
		return 0;
	}
	cursound->numsamples = frames;
	cursound->samplerate = soundinfo.sampleRate >> 16;
	DisposeHandle( soundhandle );
	return retval;
}

static void expandtofullpath( char *dst, char *filename )
{
	char fullpath[512];
	char *filepart;

	GetFullPathNameA( filename, 512, fullpath, &filepart );
	strcpy( dst, fullpath );
}

int infoqtime( SINSTANCE *instance, SINFO **info, int element )
{
	int result = 1;

	if ( !GetInfo( instance, info, element ) )
		return 0;
	return result;
}

Media GetMedia()
{
	int nonsoundcount;
	StringPtr pascalpath;
	FSSpec spec;
	char tmpname[] = "smxqtime.tmp";
	Track soundtrack = NULL;
	OSErr errnum;
	short resrefnum;
	Media trackmedia;
	long numtrack;
	char name[512];
	int i;

	numtrack = GetMovieTrackCount( QTFILE.movie );
	if ( !numtrack )
	{
		SIMEXI_setlasterr( "Could not read tracks from Quicktime movie" );
		return NULL;
	}
	nonsoundcount = 0;
	for ( i = 0; i < numtrack; i++ )
	{
		soundtrack = GetMovieIndTrackType( QTFILE.movie, i, 'ears', movieTrackCharacteristic );
		if ( !soundtrack )
			nonsoundcount++;
		else
			break;
	}
	if ( nonsoundcount == numtrack )
	{
		SIMEXI_setlasterr( "could not find any sound tracks" );
		return NULL;
	}
	trackmedia = GetTrackMedia( soundtrack );
	expandtofullpath( name, tmpname );
	pascalpath = c2pstr( name );
	FSMakeFSSpec( 0, 0, pascalpath, &spec );
	errnum = ConvertMovieToFile( QTFILE.movie, soundtrack, &spec, 'WAVE', 'TVOD', smCurrentScript, &resrefnum,
		createMovieFileDeleteCurFile, NULL );
	if ( errnum )
	{
		SIMEXI_setlasterr( "could not convert sound track to a file" );
		return NULL;
	}
	CloseMovieFile( resrefnum );
	return trackmedia;
}

int readqtime( SINSTANCE *instance, SINFO *info, int element )
{
	Media media;
	int srcrep;
	SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS] = { 0 };
	__int64 offsets[SIMEX_MAXTSCHANNELS] = { 0 };
	int success = 0;
	char tmpfilename[] = "smxqtime.tmp";
	int chunkpos;
	Simex::FileHandle *stream = NULL;
	unsigned char datachunk[8];
	SSOUND *sound;

	// The assignment keeps the unused parameter from being reported.
	element = element;
	media = GetMedia();
	if ( !media )
	{
		SIMEXI_setlasterr( "could not obtain sound media" );
		return 0;
	}
	sound = info->sound[0];
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	if ( SIMEXI_allocatetracks( sound ) < 0 )
		goto exit;
	stream = Simex::FileHandle::Open( tmpfilename );
	instance->g = stream;
	chunkpos = findchunk2( instance->g, "data" );
	if ( chunkpos < 0 )
	{
		SIMEXI_setlasterr( "Couldn't find data chunk." );
		goto exit;
	}
	if ( !Simex::FileHandle::Read( instance->g, datachunk, 8 ) )
	{
		SIMEXI_setlasterr( "Couldn't read from file." );
		goto exit;
	}
	offsets[0] = (int)Simex::FileHandle::Tell( instance->g );
	if ( sound->samplerep == SIMEX_S16B_INT )
		srcrep = SIMEX_S16L_INT;
	else
		srcrep = sound->samplerep;
	success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, srcrep, 0, compstate,
		sound->sample, sound );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	Simex::FileHandle::Close( stream );
	return success;
}

int closeqtime( SINSTANCE *instance )
{
	OSErr err;

	err = CloseMovieFile( QTFILE.resrefnum );
	if ( err )
	{
		SIMEXI_setlasterr( "Error in closing quicktime movie" );
		return 0;
	}
	ExitMovies();
	TerminateQTML();
	return 1;
}
