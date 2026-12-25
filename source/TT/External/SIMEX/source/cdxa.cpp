#include <string.h>

#include "simexi.h"

int aboutcdxa( SABOUT *about )
{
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
	return 1;
}

int iscdxa( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	if ( !g )
		return 0;
	unsigned char subheader[4];

	if ( Simex::FileHandle::Len( g ) % 2336 )
		return 0;
	if ( Simex::FileHandle::Read( g, subheader, 4 ) && subheader[0] == 1 && subheader[1] == 1 && subheader[2] == 100 &&
		( subheader[3] == 0 || subheader[3] == 1 || subheader[3] == 4 || subheader[3] == 5 ) )
	{
		return 100;
	}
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
	Simex::FileHandle::Seek( instance->g, 0 );
	Simex::FileHandle::Read( instance->g, subheader, 4 );
	*info = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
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
	sound->numsamples = (int)Simex::FileHandle::Len( instance->g ) / 2336 * 4032 / sound->channels;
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
	return 1;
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
	Simex::FileHandle::Seek( instance->g, 0 );
	sound->samplerep = SIMEX_CDXA_INT;
	for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
		compstate[i]->samplerate = sound->samplerate;
	success = SIMEXI_exportsamplesfile( instance, instance->g, 0, sound->numsamples, 0, compstate, trackoffsets, sound );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}
