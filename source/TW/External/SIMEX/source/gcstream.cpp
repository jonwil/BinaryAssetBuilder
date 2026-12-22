#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutgcstream()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = 2;
		about->Unknown008[1] = -1;
		about->importsamplereps[0] = SIMEX_S16B_BLK;
		about->importsamplereps[1] = SIMEX_MT_BLK;
		about->importsamplereps[2] = SIMEX_EAXA_BLK;
		about->importsamplereps[3] = SIMEX_LAYER3;
		about->importsamplereps[4] = SIMEX_MT5_BLK;
		about->importsamplereps[5] = SIMEX_EALAYER3;
		about->importsamplereps[6] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = 2;
		about->Unknown028[1] = -1;
		about->exportsamplereps[0] = SIMEX_S16B_BLK;
		about->exportsamplereps[1] = SIMEX_MT_BLK;
		about->exportsamplereps[2] = SIMEX_EAXA_BLK;
		about->exportsamplereps[3] = SIMEX_MT5_BLK;
		if ( simexgplcodeavailable )
		{
			about->exportsamplereps[4] = SIMEX_EALAYER3;
			about->exportsamplereps[5] = -1;
		}
		else
		{
			about->exportsamplereps[4] = -1;
		}
		about->Unknown040 = 1;
		about->Unknown044 = 1;
		about->maxchannels = 6;
		about->canimport = 1;
		about->canexport = 1;
		about->Unknown084_22 = 1;
		about->Unknown084_23 = 1;
		about->Unknown088_2 = 1;
		about->Unknown084_21 = 1;
		about->playlocmaincpu = 1;
		about->playlocdsp = 1;
		strcpy( about->name, "gcstream" );
		strcpy( about->description, "SND GC stream" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isgcstream( GSTREAM *g )
{
	return isstream( g, 6, 1 );
}

int infogcstream( SINSTANCE *instance, SINFO **info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	return infostream( instance, info, 6, 1 );
}

int readgcstream( SINSTANCE *instance, SINFO *info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from an element other than 0 was made." );
		return 0;
	}
	return readstream( instance, info, 6, 38, 1 );
}

int writegcstreamtimbre( GSTREAM *g, SINFO *info )
{
	int channeltags[SIMEX_MAXTSCHANNELS] = { 152, 153, 154, 155, 164, 165 };
	int panningtags[SIMEX_MAXTSCHANNELS] = { 156, 157, 158, 159, 166, 167 };
	SSOUND *sound = info->sound[0];
	SSOUND temp;
	int i;

	memcpy( &temp, sound, sizeof( SSOUND ) );
	sdefaultazimuths( &temp );
	puttagmv( g, 128, 2, 3 );
	puttagmv( g, 133, 0, sound->numsamples );
	puttagmv( g, 130, 1, sound->channels );
	puttagmv( g, 132, 24000, sound->samplerate );
	puttagmv( g, 160, SIMEX_S16B_BLK, sound->samplerep );
	puttagmv( g, 140, SIMEX_PLAYLOC_DSP, sound->playloc );
	for ( i = 0; i < sound->channels; i++ )
	{
		puttagdata( g, channeltags[i], sound->tsdata[i], sound->tssize );
		puttagmv( g, panningtags[i], 0, temp.azimuth[i] - schancfg3d[sound->channels - 1][i] );
	}
	return 1;
}

int writegcstream( SINSTANCE *instance, SINFO *info, int element )
{
	SSOUND *sound;

	if ( element )
	{
		SIMEXI_setlasterr( "SND GC stream files can only contain element 0." );
		return 0;
	}
	sound = info->sound[0];
	if ( !( sound->playloc & ( SIMEX_PLAYLOC_DSP | SIMEX_PLAYLOC_MAINCPU ) ) )
	{
		sound->playloc = SIMEX_PLAYLOC_DSP;
		SIMEXI_warningcb( "No playloc was specified for SND GC stream, forcing to DSP." );
	}
	if ( sound->playloc & SIMEX_PLAYLOC_DSP )
	{
		if ( sound->samplerep != SIMEX_S16B_BLK )
		{
			SIMEXI_warningcb( "GC DSP requires 16 bit data format. Forcing to 16 bit." );
			sound->samplerep = SIMEX_S16B_BLK;
		}
	}
	else if ( sound->playloc & SIMEX_PLAYLOC_MAINCPU )
	{
		if ( simexgplcodeavailable )
		{
			if ( sound->samplerep != SIMEX_MT_BLK && sound->samplerep != SIMEX_MT5_BLK && sound->samplerep != SIMEX_EAXA_BLK &&
				sound->samplerep != SIMEX_S16B_BLK && sound->samplerep != SIMEX_EALAYER3 && sound->samplerep != SIMEX_LAYER3 )
			{
				SIMEXI_setlasterr( "SND GC stream files with maincpu play location can only use 16 bit, XA, MicroTalk, MPEG layer3 and EALayer3 samplerep's." );
				goto error;
			}
		}
		else if ( sound->samplerep != SIMEX_MT_BLK && sound->samplerep != SIMEX_MT5_BLK && sound->samplerep != SIMEX_EAXA_BLK &&
			sound->samplerep != SIMEX_S16B_BLK )
		{
			SIMEXI_setlasterr( "SND GC stream files with maincpu play location can only use 16 bit, XA and MicroTalk samplerep's." );
			goto error;
		}
	}
	return writestream( instance, info, 1, 6, 102 );
error:
	return 0;
}

}
