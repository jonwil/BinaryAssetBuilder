#include <string.h>

#include "simexi.h"

SABOUT *aboutraw()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = -1;
		about->importsamplereps[0] = SIMEX_S8_INT;
		about->importsamplereps[1] = SIMEX_S8_BLK;
		about->importsamplereps[2] = SIMEX_U8_INT;
		about->importsamplereps[3] = SIMEX_S16B_INT;
		about->importsamplereps[4] = SIMEX_S16B_BLK;
		about->importsamplereps[5] = SIMEX_S16L_INT;
		about->importsamplereps[6] = SIMEX_S16L_BLK;
		about->importsamplereps[7] = SIMEX_S24L_INT;
		about->importsamplereps[8] = SIMEX_S24B_INT;
		about->importsamplereps[9] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = -1;
		about->exportsamplereps[0] = SIMEX_S8_INT;
		about->exportsamplereps[1] = SIMEX_S8_BLK;
		about->exportsamplereps[2] = SIMEX_U8_INT;
		about->exportsamplereps[3] = SIMEX_S16B_INT;
		about->exportsamplereps[4] = SIMEX_S16B_BLK;
		about->exportsamplereps[5] = SIMEX_S16L_INT;
		about->exportsamplereps[6] = SIMEX_S16L_BLK;
		about->exportsamplereps[7] = SIMEX_EAXA_BLK;
		about->exportsamplereps[8] = SIMEX_CDXA_INT;
		about->exportsamplereps[9] = SIMEX_VAG_BLK;
		about->exportsamplereps[10] = SIMEX_DVI_INT;
		about->exportsamplereps[11] = SIMEX_MT_BLK;
		about->exportsamplereps[12] = SIMEX_MT5_BLK;
		about->exportsamplereps[13] = SIMEX_S24L_INT;
		about->exportsamplereps[14] = SIMEX_S24B_INT;
		about->exportsamplereps[15] = -1;
		about->Unknown040 = 1;
		about->Unknown044 = 1;
		about->maxchannels = 2;
		about->canimport = 1;
		about->canexport = 1;
		strcpy( about->name, "raw" );
		strcpy( about->description, "RAW (no header)" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int israw( GSTREAM *g )
{
	// The assignment keeps the unused parameter from being reported.
	g = g;
	return 0;
}

int inforaw( SINSTANCE *instance, SINFO **info, int element )
{
	// The assignment keeps the unused parameter from being reported.
	instance = instance;
	*info = NULL;
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	*info = (SINFO *)galloc( sizeof( SINFO ) );
	if ( !*info )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for an SINFO structure." );
		return 0;
	}
	SIMEX_defaultsinfo( *info );
	return 1;
}

int readraw( SINSTANCE *instance, SINFO *info, int element )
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
	sound->numsamples = (int)glen( instance->g ) / sound->channels;
	if ( sound->samplerep == SIMEX_S24L_INT || sound->samplerep == SIMEX_S24B_INT )
		sound->numsamples /= 3;
	else if ( sound->samplerep == SIMEX_S16B_INT || sound->samplerep == SIMEX_S16B_BLK || sound->samplerep == SIMEX_S16L_INT ||
		sound->samplerep == SIMEX_S16L_BLK )
		sound->numsamples /= 2;
	else if ( sound->samplerep == SIMEX_S8_INT || sound->samplerep == SIMEX_S8_BLK || sound->samplerep == SIMEX_U8_INT )
	{
	}
	else
	{
		SIMEXI_setlasterr( "Raw importer doesn't support this sample representation." );
		goto exit;
	}
	if ( SIMEXI_allocatetracks( sound ) < 0 )
		goto exit;
	success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, sound->samplerep, 0, compstate,
		sound->sample, sound );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}

int closeraw( SINSTANCE *instance )
{
	int result = 1;

	if ( instance && !gfree( instance ) )
		result = 0;
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

int wopenraw( SINSTANCE **instance, GSTREAM *g )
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

int writeraw( SINSTANCE *instance, SINFO *info, int element )
{
	SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS] = { 0 };
	int trackoffsets[SIMEX_MAXTSCHANNELS];
	int success = 0;
	SSOUND *sound;

	if ( element )
	{
		SIMEXI_setlasterr( "RAW files can only contain element 0." );
		goto exit;
	}
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	sound = info->sound[0];
	success = SIMEXI_exportsamplesfile( instance, instance->g, 0, sound->numsamples, 0, compstate, trackoffsets, sound );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}

int wcloseraw( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}
