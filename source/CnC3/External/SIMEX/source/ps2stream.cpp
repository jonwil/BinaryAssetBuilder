#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutps2stream()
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
		about->importsamplereps[2] = SIMEX_S16L_BLK;
		about->importsamplereps[3] = SIMEX_LAYER2;
		about->importsamplereps[4] = SIMEX_LAYER3;
		about->importsamplereps[5] = SIMEX_MT5_BLK;
		about->importsamplereps[6] = SIMEX_EALAYER3;
		about->importsamplereps[7] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = 2;
		about->Unknown028[1] = -1;
		about->exportsamplereps[0] = SIMEX_S16L_BLK;
		about->exportsamplereps[1] = SIMEX_EAXA_BLK;
		about->exportsamplereps[2] = SIMEX_MT_BLK;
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
		strcpy( about->name, "ps2stream" );
		strcpy( about->description, "SND PS2 stream" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isps2stream( GSTREAM *g )
{
	return isstream( g, 5, 0 );
}

int infops2stream( SINSTANCE *instance, SINFO **info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	return infostream( instance, info, 5, 0 );
}

int readps2stream( SINSTANCE *instance, SINFO *info, int element )
{
	// The assignment keeps the unused parameter from being reported.
	element = element;
	return readstream( instance, info, 5, 37, 0 );
}

int writeps2streamtimbre( GSTREAM *g, SINFO *info )
{
	int channeltags[SIMEX_MAXTSCHANNELS] = { 152, 153, 154, 155, 164, 165 };
	int panningtags[SIMEX_MAXTSCHANNELS] = { 156, 157, 158, 159, 166, 167 };
	SSOUND *insound = info->sound[0];
	SSOUND temp;
	int nframes;
	int i;

	memcpy( &temp, insound, sizeof( SSOUND ) );
	sdefaultazimuths( &temp );
	if ( insound->samplerep == SIMEX_VAG_BLK )
		nframes = ( insound->numsamples + 27 ) / 28 * 28;
	else
		nframes = insound->numsamples;
	puttagmv( g, 128, 0, 3 );
	puttagmv( g, 133, 0, nframes );
	puttagmv( g, 130, 1, insound->channels );
	puttagmv( g, 132, 22050, insound->samplerate );
	puttagmv( g, 160, SIMEX_VAG_BLK, insound->samplerep );
	puttagmv( g, 140, SIMEX_PLAYLOC_SPU, SIMEX_PLAYLOC_MAINCPU );
	for ( i = 0; i < insound->channels; i++ )
	{
		puttagdata( g, channeltags[i], insound->tsdata[i], insound->tssize );
		puttagmv( g, panningtags[i], 0, temp.azimuth[i] - schancfg3d[insound->channels - 1][i] );
	}
	return 1;
}

int writeps2stream( SINSTANCE *instance, SINFO *info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "SND PS2 stream files can only contain element 0." );
		return 0;
	}
	return writestream( instance, info, 0, 5, 101 );
}

}
