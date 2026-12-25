#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutsndstream()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = 1;
		about->Unknown008[1] = 2;
		about->Unknown008[2] = -1;
		about->importsamplereps[0] = SIMEX_EAXA_BLK;
		about->importsamplereps[1] = SIMEX_MT_BLK;
		about->importsamplereps[2] = SIMEX_EALAYER3;
		about->importsamplereps[3] = SIMEX_MT5_BLK;
		about->importsamplereps[4] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = 2;
		about->Unknown028[1] = -1;
		about->exportsamplereps[0] = SIMEX_EAXA_BLK;
		about->exportsamplereps[1] = SIMEX_MT_BLK;
		about->exportsamplereps[2] = SIMEX_MT5_BLK;
		if ( simexgplcodeavailable )
		{
			about->exportsamplereps[3] = SIMEX_EALAYER3;
			about->exportsamplereps[4] = -1;
		}
		else
		{
			about->exportsamplereps[3] = -1;
		}
		about->Unknown040 = 1;
		about->Unknown044 = 1;
		about->maxchannels = 6;
		about->canimport = 1;
		about->canexport = 1;
		about->Unknown084_22 = 1;
		about->Unknown084_23 = 1;
		about->Unknown084_21 = 1;
		strcpy( about->name, "sndstream" );
		strcpy( about->description, "SND Generic stream" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int issndstream( GSTREAM *g )
{
	return isstream( g, 8, 0 );
}

int infosndstream( SINSTANCE *instance, SINFO **info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	return infostream( instance, info, 8, 0 );
}

int readsndstream( SINSTANCE *instance, SINFO *info, int element )
{
	// The assignment keeps the unused parameter from being reported.
	element = element;
	return readstream( instance, info, 8, 38, 1 );
}

int writesndstreamtimbre( GSTREAM *g, SINFO *info )
{
	SSOUND *sound = info->sound[0];
	int numframes = sound->numsamples;

	puttagmv( g, 128, 2, 3 );
	puttagmv( g, 133, 0, numframes );
	puttagmv( g, 130, 1, sound->channels );
	puttagmv( g, 160, SIMEX_EAXA_BLK, sound->samplerep );
	puttagmv( g, 132, 48000, sound->samplerate );
	return 1;
}

int writesndstream( SINSTANCE *instance, SINFO *info, int element )
{
	SSOUND *sound;

	if ( element )
	{
		SIMEXI_setlasterr( "SND stream files can only contain element 0." );
		return 0;
	}
	sound = info->sound[0];
	sound->playloc = SIMEX_PLAYLOC_MAINCPU;
	if ( simexgplcodeavailable )
	{
		if ( sound->samplerep != SIMEX_MT_BLK && sound->samplerep != SIMEX_MT5_BLK && sound->samplerep != SIMEX_EAXA_BLK &&
			sound->samplerep != SIMEX_EALAYER3 )
		{
			SIMEXI_setlasterr( "Cross-platform SND stream files can only use EAXA, MicroTalk or MPEG EALAYER3 samplerep's." );
			return 0;
		}
	}
	else if ( sound->samplerep != SIMEX_MT_BLK && sound->samplerep != SIMEX_MT5_BLK && sound->samplerep != SIMEX_EAXA_BLK )
	{
		SIMEXI_setlasterr( "Cross-platform SND stream files can only use EAXA or MicroTalk samplerep's." );
		return 0;
	}
	return writestream( instance, info, 1, 8, 102 );
}

}
