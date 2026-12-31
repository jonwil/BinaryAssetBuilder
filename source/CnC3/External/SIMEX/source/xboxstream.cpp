#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutxboxstream()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = 2;
		about->Unknown008[1] = -1;
		about->importsamplereps[0] = SIMEX_S16L_BLK;
		about->importsamplereps[1] = SIMEX_XBOXADPCM;
		about->importsamplereps[2] = SIMEX_EAXA_BLK;
		about->importsamplereps[3] = SIMEX_MT_BLK;
		about->importsamplereps[4] = SIMEX_LAYER3;
		about->importsamplereps[5] = SIMEX_MT5_BLK;
		about->importsamplereps[6] = SIMEX_EALAYER3;
		about->importsamplereps[7] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = 2;
		about->Unknown028[1] = -1;
		about->exportsamplereps[0] = SIMEX_S16L_BLK;
		about->exportsamplereps[1] = SIMEX_XBOXADPCM;
		about->exportsamplereps[2] = SIMEX_EAXA_BLK;
		about->exportsamplereps[3] = SIMEX_MT_BLK;
		about->exportsamplereps[4] = SIMEX_MT5_BLK;
		if ( simexgplcodeavailable )
		{
			about->exportsamplereps[5] = SIMEX_EALAYER3;
			about->exportsamplereps[6] = -1;
		}
		else
		{
			about->exportsamplereps[5] = -1;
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
		about->playlocds2dhw = 1;
		strcpy( about->name, "xboxstream" );
		strcpy( about->description, "SND XBOX stream" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isxboxstream( GSTREAM *g )
{
	return isstream( g, 7, 0 );
}

int infoxboxstream( SINSTANCE *instance, SINFO **info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	return infostream( instance, info, 7, 0 );
}

int readxboxstream( SINSTANCE *instance, SINFO *info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from an element other than 0 was made." );
		return 0;
	}
	return readstream( instance, info, 7, 37, 0 );
}

int writexboxstreamtimbre( GSTREAM *g, SINFO *info )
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
	puttagmv( g, 160, SIMEX_S16L_BLK, sound->samplerep );
	puttagmv( g, 140, SIMEX_PLAYLOC_DEFAULT, sound->playloc );
	for ( i = 0; i < sound->channels; i++ )
	{
		puttagdata( g, channeltags[i], sound->tsdata[i], sound->tssize );
		puttagmv( g, panningtags[i], 0, temp.azimuth[i] - schancfg3d[sound->channels - 1][i] );
	}
	return 1;
}

int writexboxstream( SINSTANCE *instance, SINFO *info, int element )
{
	SINFO *sinfo = NULL;
	int result = 0;
	SSOUND *sound;

	if ( element )
	{
		SIMEXI_setlasterr( "SND XBOX stream files can only contain element 0." );
		return 0;
	}
	sinfo = (SINFO *)galloc( sizeof( SINFO ) );
	if ( !sinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
		goto exit;
	}
	if ( !SIMEX_copysinfo( sinfo, info ) )
		goto exit;
	sound = sinfo->sound[0];
	if ( !( sound->playloc & ( SIMEX_PLAYLOC_DS2DHW | SIMEX_PLAYLOC_DS3DHW | SIMEX_PLAYLOC_MAINCPU ) ) )
	{
		sound->playloc = SIMEX_PLAYLOC_DS2DHW;
		SIMEXI_warningcb( "No playloc was specified for SND XBOX stream generate, forcing to DS2DHW.", element );
	}
	if ( sound->playloc & SIMEX_PLAYLOC_MAINCPU )
	{
		if ( simexgplcodeavailable )
		{
			if ( sound->samplerep != SIMEX_EAXA_BLK && sound->samplerep != SIMEX_MT_BLK && sound->samplerep != SIMEX_MT5_BLK &&
				sound->samplerep != SIMEX_S16L_BLK && sound->samplerep != SIMEX_EALAYER3 )
			{
				SIMEXI_setlasterr( "SND XBOX stream files with maincpu play location can only use XA, MicroTalk, EALayer3 and 16-bit samplereps." );
				goto exit;
			}
		}
		else if ( sound->samplerep != SIMEX_EAXA_BLK && sound->samplerep != SIMEX_MT_BLK && sound->samplerep != SIMEX_MT5_BLK &&
			sound->samplerep != SIMEX_S16L_BLK )
		{
			SIMEXI_setlasterr( "SND XBOX stream files with maincpu play location can only use XA, MicroTalk and 16-bit samplereps." );
			goto exit;
		}
	}
	if ( sound->playloc & ( SIMEX_PLAYLOC_DS2DHW | SIMEX_PLAYLOC_DS3DHW ) && sound->samplerep != SIMEX_S16L_BLK &&
		sound->samplerep != SIMEX_XBOXADPCM )
	{
		SIMEXI_setlasterr( "SND XBOX stream files with DS2DHW or DS3DHW play location can only use 16-bit and XBOX ADPCM samplereps." );
		goto exit;
	}
	result = writestream( instance, sinfo, 0, 7, 101 );
exit:
	if ( sinfo )
		SIMEX_freesinfo( sinfo );
	return result;
}

}
