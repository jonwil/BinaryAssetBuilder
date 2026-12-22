#include <string.h>

#include "simexi.h"

SABOUT *aboutcdxa()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = -1;
		about->importsamplereps[0] = SIMEX_CDXA_INT;
		about->importsamplereps[1] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = -1;
		about->exportsamplereps[0] = SIMEX_CDXA_INT;
		about->exportsamplereps[1] = -1;
		about->Unknown040 = 1;
		about->Unknown044 = 1;
		about->maxchannels = 2;
		about->canimport = 1;
		about->canexport = 1;
		strcpy( about->name, "cdxa" );
		strcpy( about->description, "CD-ROM XA" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int iscdxa( GSTREAM *g )
{
	__int64 savedpos;
	unsigned char subheader[4];

	if ( glen( g ) % 2336 )
		return 0;
	savedpos = gtell( g );
	if ( gread( g, subheader, 4 ) && subheader[0] == 1 && subheader[1] == 1 && subheader[2] == 100 &&
		( subheader[3] == 0 || subheader[3] == 1 || subheader[3] == 4 || subheader[3] == 5 ) )
	{
		gseek( g, savedpos );
		return 100;
	}
	gseek( g, savedpos );
	return 0;
}

int infocdxa( SINSTANCE *instance, SINFO **info, int element )
{
	SSOUND *sound;
	SINFO *pinfo = NULL;
	unsigned char subheader[4];

	*info = NULL;
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	gseek( instance->g, 0 );
	gread( instance->g, subheader, 4 );
	*info = (SINFO *)galloc( sizeof( SINFO ) );
	pinfo = *info;
	if ( !pinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for an SINFO structure." );
		return 0;
	}
	SIMEX_defaultsinfo( pinfo );
	sound = pinfo->sound[0];
	if ( subheader[3] & 1 )
		sound->channels = 2;
	else
		sound->channels = 1;
	if ( subheader[3] & 4 )
		sound->samplerate = 18900;
	else
		sound->samplerate = 37800;
	sound->samplerep = SIMEX_CDXA_INT;
	sound->numsamples = (int)glen( instance->g ) / 2336 * 4032 / sound->channels;
	return 1;
}

int readcdxa( SINSTANCE *instance, SINFO *info, int element )
{
	SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS] = { 0 };
	__int64 offsets[SIMEX_MAXTSCHANNELS] = { 0 };
	int success = 0;
	SSOUND *sound;

	// The assignment keeps the unused parameter from being reported.
	element = element;
	sound = info->sound[0];
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	if ( SIMEXI_allocatetracks( sound ) < 0 )
		goto exit;
	success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, SIMEX_CDXA_INT, 0, compstate,
		sound->sample, sound );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}

int closecdxa( SINSTANCE *instance )
{
	int result = 1;

	if ( instance && !gfree( instance ) )
		result = 0;
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

int wopencdxa( SINSTANCE **instance, GSTREAM *g )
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

int writecdxa( SINSTANCE *instance, SINFO *info, int element )
{
	SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS] = { 0 };
	int trackoffsets[SIMEX_MAXTSCHANNELS];
	int success = 0;
	SSOUND *sound;
	int i;

	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	if ( element )
	{
		SIMEXI_setlasterr( "A CD XA file can only contain element 0." );
		goto exit;
	}
	sound = info->sound[0];
	if ( sound->samplerate != 37800 && sound->samplerate != 18900 )
	{
		SIMEXI_setlasterr( "CD XA files must be sampled at 18900 or 37800 Hz." );
		goto exit;
	}
	gseek( instance->g, 0 );
	sound->samplerep = SIMEX_CDXA_INT;
	for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
		compstate[i]->samplerate = sound->samplerate;
	success = SIMEXI_exportsamplesfile( instance, instance->g, 0, sound->numsamples, 0, compstate, trackoffsets, sound );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}

int wclosecdxa( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}
