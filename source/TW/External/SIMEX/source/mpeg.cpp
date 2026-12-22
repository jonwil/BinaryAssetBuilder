#include <string.h>

#include "simexi.h"

int SIMEXI_locatempegsync( GSTREAM *g )
{
	int synced;
	unsigned char rawdata[4];
	MPEGAUDIOHDR header;
	int eof;
	__int64 savedpos;
	__int64 offset;
	int size;
	int i;

	savedpos = gtell( g );
	offset = 0;
	eof = 0;
	do
	{
		gseek( g, offset );
		synced = 1;
		for ( i = 0; i < 7; i++ )
		{
			if ( gread( g, rawdata, 4 ) == 4 )
			{
				size = SIMEXI_mpegparseheader( ggetm( rawdata, 4 ), &header );
				if ( !size )
				{
					synced = 0;
					break;
				}
				gseek( g, gtell( g ) + size );
			}
			else
			{
				eof = 1;
				synced = 0;
				break;
			}
		}
		if ( synced )
		{
			gseek( g, savedpos );
			return (int)offset;
		}
		offset++;
	} while ( !eof );
	gseek( g, savedpos );
	return -1;
}

SABOUT *aboutmpeg()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = -1;
		about->importsamplereps[0] = SIMEX_LAYER3;
		about->importsamplereps[1] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = -1;
		if ( simexgplcodeavailable )
		{
			about->exportsamplereps[0] = SIMEX_LAYER3;
			about->exportsamplereps[1] = -1;
		}
		else
		{
			about->exportsamplereps[0] = -1;
		}
		about->Unknown040 = 1;
		about->Unknown044 = 1;
		about->maxchannels = 2;
		about->canimport = 1;
		if ( simexgplcodeavailable )
			about->canexport = 1;
		else
			about->canexport = 0;
		about->Unknown084_22 = 1;
		about->Unknown084_23 = 1;
		strcpy( about->name, "mpeg" );
		strcpy( about->description, "MPEG" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int ismpeg( GSTREAM *g )
{
	if ( SIMEXI_locatempegsync( g ) >= 0 )
		return 75;
	return 0;
}

int infompeg( SINSTANCE *instance, SINFO **info, int element )
{
	SSOUND *sound;
	int finished;
	__int64 filesize;
	unsigned char rawdata[4];
	MPEGAUDIOHDR header = { 0 };
	SINFO *pinfo = NULL;
	int size;

	filesize = glen( instance->g );
	*info = NULL;
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	gseek( instance->g, SIMEXI_locatempegsync( instance->g ) );
	*info = (SINFO *)galloc( sizeof( SINFO ) );
	pinfo = *info;
	if ( !pinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for an SINFO structure." );
		return 0;
	}
	SIMEX_defaultsinfo( pinfo );
	sound = pinfo->sound[0];
	sound->numsamples = 0;
	finished = 0;
	do
	{
		if ( gtell( instance->g ) + 4 > filesize )
			finished = 1;
		else if ( gread( instance->g, rawdata, 4 ) == 4 )
		{
			size = SIMEXI_mpegparseheader( ggetm( rawdata, 4 ), &header );
			if ( size )
			{
				gseek( instance->g, gtell( instance->g ) + size );
				sound->numsamples += header.framesamples;
			}
			else
				finished = 1;
		}
		else
			finished = 1;
	} while ( !finished );
	sound->channels = header.channels;
	sound->samplerate = header.samplerate;
	sound->quality = header.bitrate * 1000;
	if ( header.layer == 3 )
		sound->samplerep = SIMEX_LAYER3;
	else if ( header.layer == 2 )
		sound->samplerep = SIMEX_LAYER2;
	else if ( header.layer == 1 )
		sound->samplerep = SIMEX_LAYER1;
	return 1;
}

int readmpeg( SINSTANCE *instance, SINFO *info, int element )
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
	gseek( instance->g, SIMEXI_locatempegsync( instance->g ) );
	offsets[0] = (int)gtell( instance->g );
	success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, sound->samplerep, 0, compstate,
		sound->sample, sound );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}

int closempeg( SINSTANCE *instance )
{
	int result = 1;

	if ( instance && !gfree( instance ) )
		result = 0;
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

int wopenmpeg( SINSTANCE **instance, GSTREAM *g )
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

int writempeg( SINSTANCE *instance, SINFO *info, int element )
{
	int trackoffsets[SIMEX_MAXTSCHANNELS];
	SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS] = { 0 };
	int success = 0;

	if ( element )
	{
		SIMEXI_setlasterr( "MPEG files can only contain element 0." );
		goto exit;
	}
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	gseek( instance->g, 0 );
	success = SIMEXI_exportsamplesfile( instance, instance->g, 0, info->sound[0]->numsamples, 0, compstate, trackoffsets,
		info->sound[0] );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}

int wclosempeg( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}
