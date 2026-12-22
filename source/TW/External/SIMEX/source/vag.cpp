#include <string.h>

#include "simexi.h"

struct VAGHEADER
{
	int id;
	int version;
	int reserved1;
	int size;
	int samplerate;
	unsigned char reserved2[12];
	char name[16];
};

SABOUT *aboutvag()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = -1;
		about->importsamplereps[0] = SIMEX_VAG_BLK;
		about->importsamplereps[1] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = -1;
		about->exportsamplereps[0] = SIMEX_VAG_BLK;
		about->exportsamplereps[1] = -1;
		about->Unknown040 = 1;
		about->Unknown044 = 1;
		about->maxchannels = 1;
		about->canimport = 1;
		about->canexport = 1;
		about->Unknown084_20 = 1;
		strcpy( about->name, "vag" );
		strcpy( about->description, "Sony VAG" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isvag( GSTREAM *g )
{
	int ret = 0;
	VAGHEADER head;
	__int64 pos;

	pos = gtell( g );
	if ( gread( g, &head, sizeof( VAGHEADER ) ) && ggetm( &head.id, 4 ) == 'VAGp' )
		ret = 100;
	gseek( g, pos );
	return ret;
}

int infovag( SINSTANCE *instance, SINFO **info, int element )
{
	SCOMPSTATE *decoderstate[SIMEX_MAXTSCHANNELS] = { 0 };
	__int64 dataoffsets[SIMEX_MAXTSCHANNELS] = { 0 };
	SINFO *sinfo = NULL;
	int result = 0;
	int nbytes;
	VAGHEADER head;
	SSOUND *cursound;

	*info = NULL;
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from an element other than 0 was made." );
		goto exit;
	}
	if ( SIMEXI_allocatecompstate( decoderstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	gseek( instance->g, 0 );
	result = gread( instance->g, &head, sizeof( VAGHEADER ) );
	if ( !result )
	{
		SIMEXI_setlasterr( "Problem reading VAG header from disk." );
		goto exit;
	}
	result = 0;
	*info = (SINFO *)galloc( sizeof( SINFO ) );
	sinfo = *info;
	if ( !sinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for an SINFO structure." );
		goto exit;
	}
	SIMEX_defaultsinfo( sinfo );
	cursound = sinfo->sound[0];
	cursound->samplerate = ggetm( &head.samplerate, 4 );
	cursound->channels = 1;
	cursound->numsamples = ggetm( &head.size, 4 ) * 28 / 16;
	cursound->samplerep = SIMEX_VAG_BLK;
	nbytes = cursound->numsamples * 2;
	if ( SIMEXI_allocatetracks( cursound ) < 0 )
		goto exit;
	dataoffsets[0] = sizeof( VAGHEADER );
	result = SIMEXI_importsamples( instance->g, dataoffsets, 0, 0, cursound->numsamples, cursound->channels, SIMEX_VAG_BLK, 0,
		decoderstate, cursound->sample, cursound );
	cursound->loopstart = decoderstate[0]->loopstart;
	cursound->loopend = decoderstate[0]->loopend;
	SIMEX_filterremovesilentvagblocks( cursound );
exit:
	SIMEXI_freecompstate( decoderstate, SIMEX_MAXTSCHANNELS );
	return result;
}

int readvag( SINSTANCE *instance, SINFO *info, int element )
{
	// The assignments keep the unused parameters from being reported.
	instance = instance;
	info = info;
	element = element;
	return 1;
}

int closevag( SINSTANCE *instance )
{
	int result = 1;

	if ( instance && !gfree( instance ) )
		result = 0;
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

int wopenvag( SINSTANCE **instance, GSTREAM *g )
{
	int result = 0;
	SINSTANCE *newinstance;

	newinstance = (SINSTANCE *)galloc( sizeof( SINSTANCE ) );
	if ( newinstance )
	{
		memset( newinstance, 0, sizeof( SINSTANCE ) );
		newinstance->g = g;
		*instance = newinstance;
		result = 1;
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for a SINSTANCE structure." );
	return result;
}

int writevag( SINSTANCE *instance, SINFO *info, int element )
{
	SINFO *copy;
	SCOMPSTATE *encoderstate[SIMEX_MAXTSCHANNELS] = { 0 };
	int result = 0;
	VAGHEADER head;
	int frames;
	SSOUND *cursound;
	int trackoffsets[SIMEX_MAXTSCHANNELS];
	int i;

	copy = (SINFO *)galloc( sizeof( SINFO ) );
	if ( !copy )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
		goto exit;
	}
	if ( !SIMEX_copysinfo( copy, info ) )
		goto exit;
	if ( element )
	{
		SIMEXI_setlasterr( "VAG files can only contain element 0." );
		goto exit;
	}
	cursound = copy->sound[0];
	if ( cursound->channels != 1 )
	{
		SIMEXI_setlasterr( "VAG files can only be mono." );
		goto exit;
	}
	if ( SIMEXI_allocatecompstate( encoderstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	SIMEX_filtertruncatesustainendsinfo( copy );
	frames = SIMEX_filtercalcpsxnumframes( cursound );
	cursound->samplerep = SIMEX_VAG_BLK;
	gputm( &head.id, 'VAGp', 4 );
	gputm( &head.version, 2, 4 );
	gputm( &head.size, frames * 16 / 28, 4 );
	gputm( &head.samplerate, cursound->samplerate, 4 );
	head.reserved1 = 0;
	head.reserved2[0] = 0xc6;
	head.reserved2[1] = 0x76;
	head.reserved2[2] = 0xff;
	head.reserved2[3] = 0xff;
	head.reserved2[4] = 0x58;
	head.reserved2[5] = 0xa2;
	head.reserved2[6] = 0x00;
	head.reserved2[7] = 0x34;
	head.reserved2[8] = 0x99;
	head.reserved2[9] = 0xde;
	head.reserved2[10] = 0x00;
	head.reserved2[11] = 0x11;
	for ( i = 0; i < 16; i++ )
		head.name[i] = 0;
	head.name[0] = 'P';
	head.name[1] = 'S';
	head.name[2] = 'X';
	head.name[3] = '.';
	head.name[4] = 'A';
	head.name[5] = 'I';
	head.name[6] = 'F';
	head.name[7] = 'F';
	gseek( instance->g, 0 );
	if ( !gwrite( instance->g, &head, sizeof( VAGHEADER ) ) )
	{
		SIMEXI_setlasterr( "Error writing VAG header." );
		goto exit;
	}
	encoderstate[0]->loopstart = cursound->loopstart;
	encoderstate[0]->loopend = cursound->loopend;
	result = SIMEXI_exportsamplesfile( instance, instance->g, 0, cursound->numsamples, 0, encoderstate, trackoffsets, cursound );
exit:
	SIMEX_freesinfo( copy );
	SIMEXI_freecompstate( encoderstate, SIMEX_MAXTSCHANNELS );
	return result;
}

int wclosevag( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}
