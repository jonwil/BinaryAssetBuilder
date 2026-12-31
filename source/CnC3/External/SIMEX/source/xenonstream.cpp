#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutxenonstream()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = 1;
		about->Unknown008[1] = -1;
		about->importsamplereps[0] = SIMEX_S16B_BLK;
		about->importsamplereps[1] = SIMEX_EAXA_BLK;
		about->importsamplereps[2] = SIMEX_MT_BLK;
		about->importsamplereps[3] = SIMEX_MT5_BLK;
		about->importsamplereps[4] = SIMEX_EALAYER3;
		about->importsamplereps[5] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = 1;
		about->Unknown028[1] = -1;
		about->exportsamplereps[0] = SIMEX_S16B_BLK;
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
		strcpy( about->name, "xenonstream" );
		strcpy( about->description, "SND Xenon stream" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isxenonstream( GSTREAM *g )
{
	return isstream( g, 9, 1 );
}

int infoxenonstream( SINSTANCE *instance, SINFO **info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	return infostream( instance, info, 9, 1 );
}

int readxenonstream( SINSTANCE *instance, SINFO *info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from an element other than 0 was made." );
		return 0;
	}
	return readstream( instance, info, 9, 38, 1 );
}

int writexenonstreamtimbre( GSTREAM *g, SINFO *info )
{
	int channeltags[SIMEX_MAXTSCHANNELS] = { 152, 153, 154, 155, 164, 165 };
	int panningtags[SIMEX_MAXTSCHANNELS] = { 156, 157, 158, 159, 166, 167 };
	SSOUND *sound = info->sound[0];
	SSOUND temp;
	int i;

	memcpy( &temp, sound, sizeof( SSOUND ) );
	sdefaultazimuths( &temp );
	puttagmv( g, 128, 1, 1 );
	puttagmv( g, 133, 0, sound->numsamples );
	puttagmv( g, 130, 1, sound->channels );
	puttagmv( g, 132, 44100, sound->samplerate );
	puttagmv( g, 160, SIMEX_EAXA_BLK, sound->samplerep );
	puttagmv( g, 140, SIMEX_PLAYLOC_DEFAULT, SIMEX_PLAYLOC_MAINCPU );
	for ( i = 0; i < sound->channels; i++ )
	{
		puttagdata( g, channeltags[i], sound->tsdata[i], sound->tssize );
		puttagmv( g, panningtags[i], 0, temp.azimuth[i] - schancfg3d[sound->channels - 1][i] );
	}
	return 1;
}

int writexenonstream( SINSTANCE *instance, SINFO *info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "SND XENON stream files can only contain element 0." );
		return 0;
	}
	return writestream( instance, info, 1, 9, 102 );
}

}
