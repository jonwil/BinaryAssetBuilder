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

int findchunk2( GSTREAM *g, unsigned int id )
{
	__int64 maxoffset;
	int offset = 0;
	unsigned char rawid[4];

	maxoffset = glen( g );
	maxoffset -= 3;
	gseek( g, 0 );
	while ( offset < maxoffset )
	{
		gread( g, rawid, 4 );
		if ( ggetm( rawid, 4 ) == id )
		{
			gseek( g, offset );
			return offset;
		}
		offset++;
		gseek( g, offset );
	}
	return -1;
}

SABOUT *aboutqtime()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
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
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isqtime( GSTREAM *g )
{
	int result = 0;
	__int64 savedpos;
	unsigned char atomheader[8];

	savedpos = gtell( g );
	if ( gread( g, atomheader, 8 ) )
	{
		if ( ggetm( &atomheader[4], 4 ) == 'wide' && ggetm( atomheader, 4 ) == 8 )
			gseek( g, 8 );
		else
			gseek( g, 0 );
	}
	if ( gread( g, atomheader, 8 ) && ( ggetm( &atomheader[4], 4 ) == 'mdat' || ggetm( &atomheader[4], 4 ) == 'moov' ) )
		result = 100;
	gseek( g, savedpos );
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
	*info = (SINFO *)galloc( sizeof( SINFO ) );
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
	strcpy( name, SIMEXfilename );
	expandtofullpath( name, SIMEXfilename );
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
	GSTREAM *stream = NULL;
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
	stream = gopen( tmpfilename );
	instance->g = stream;
	chunkpos = findchunk2( instance->g, 'data' );
	if ( chunkpos < 0 )
	{
		SIMEXI_setlasterr( "Couldn't find data chunk." );
		goto exit;
	}
	if ( !gread( instance->g, datachunk, 8 ) )
	{
		SIMEXI_setlasterr( "Couldn't read from file." );
		goto exit;
	}
	offsets[0] = (int)gtell( instance->g );
	if ( sound->samplerep == SIMEX_S16B_INT )
		srcrep = SIMEX_S16L_INT;
	else
		srcrep = sound->samplerep;
	success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, srcrep, 0, compstate,
		sound->sample, sound );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	gclose( stream );
	return success;
}

int closeqtime( SINSTANCE *instance )
{
	OSErr err;
	int result = 1;

	err = CloseMovieFile( QTFILE.resrefnum );
	if ( err )
	{
		SIMEXI_setlasterr( "Error in closing quicktime movie" );
		return 0;
	}
	ExitMovies();
	TerminateQTML();
	if ( instance && !gfree( instance ) )
		result = 0;
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}
