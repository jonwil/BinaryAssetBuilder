#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutxboxbank()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = 5;
		about->Unknown000[1] = -1;
		about->Unknown008[0] = 2;
		about->Unknown008[2] = -1;
		about->importsamplereps[0] = SIMEX_S16L_BLK;
		about->exportsamplereps[1] = SIMEX_XBOXADPCM;
		about->importsamplereps[2] = SIMEX_EAXA_BLK;
		about->importsamplereps[3] = SIMEX_MT_BLK;
		about->importsamplereps[4] = SIMEX_LAYER3;
		about->importsamplereps[5] = SIMEX_MT5_BLK;
		about->importsamplereps[6] = SIMEX_EALAYER3;
		about->importsamplereps[7] = -1;
		about->Unknown020[0] = 5;
		about->Unknown020[1] = -1;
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
		about->Unknown040 = 0xFFFF;
		about->Unknown044 = 32;
		about->maxchannels = 6;
		about->canimport = 1;
		about->canexport = 1;
		about->Unknown084_22 = 1;
		about->Unknown084_23 = 1;
		about->Unknown088_2 = 1;
		about->Unknown084_3 = 1;
		about->Unknown084_4 = 1;
		about->Unknown084_5 = 1;
		about->Unknown084_6 = 1;
		about->Unknown084_7 = 1;
		about->Unknown084_8 = 1;
		about->Unknown084_9 = 1;
		about->Unknown084_10 = 1;
		about->Unknown084_11 = 1;
		about->Unknown084_12 = 1;
		about->Unknown084_13 = 1;
		about->Unknown084_14 = 1;
		about->Unknown084_15 = 1;
		about->Unknown084_16 = 1;
		about->Unknown084_17 = 1;
		about->Unknown084_18 = 1;
		about->Unknown084_19 = 1;
		about->Unknown084_20 = 1;
		about->playlocmaincpu = 1;
		about->playlocds2dhw = 1;
		strcpy( about->name, "xboxbank" );
		strcpy( about->description, "SND XBOX bank" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isxboxbank( GSTREAM *g )
{
	return isbank( g, 0, 7 );
}

int OpenXboxBank( SINSTANCE *instance )
{
	return OpenBank( instance, 0 );
}

int infoxboxbank( SINSTANCE *instance, SINFO **info, int element )
{
	return infobank( instance, info, element, 7, 0 );
}

int readxboxbank( SINSTANCE *instance, SINFO *info, int element )
{
	return readbank( instance, info, element, 7, 37, 0 );
}

int writexboxtimbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset )
{
	int offsettags[SIMEX_MAXTSCHANNELS] = { 136, 137, 148, 149, 162, 163 };
	int chansidebandtags[SIMEX_MAXTSCHANNELS] = { 152, 153, 154, 155, 164, 165 };
	int pantags[SIMEX_MAXTSCHANNELS] = { 156, 157, 158, 159, 166, 167 };
	SSOUND *cursound;
	SSOUND copy;
	int i;

	cursound = env->info[element]->sound[track];
	memcpy( &copy, cursound, sizeof( SSOUND ) );
	sdefaultazimuths( &copy );
	puttagmv( g, 128, 2, 3 );
	puttagmv( g, 133, 0, cursound->numsamples );
	puttagmv( g, 130, 1, cursound->channels );
	puttagmv( g, 160, SIMEX_S16L_BLK, cursound->samplerep );
	puttagmv( g, 132, 24000, cursound->samplerate );
	puttagmv( g, 134, -1, cursound->loopstart );
	puttagmv( g, 135, -1, cursound->loopend );
	puttagmv( g, 140, SIMEX_PLAYLOC_DEFAULT, cursound->playloc );
	for ( i = 0; i < cursound->channels; i++ )
	{
		puttagm( g, offsettags[i], 1, sampleoffsets[(int)cursound->sample[0]] + env->trackoffsets[(int)cursound->sample[0]][i] + dataoffset, 4 );
		puttagdata( g, chansidebandtags[i], cursound->tsdata[i], cursound->tssize );
		puttagmv( g, pantags[i], 0, copy.azimuth[i] - schancfg3d[cursound->channels - 1][i] );
	}
	if ( pass == 1 )
	{
		for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
			cursound->sample[i] = NULL;
	}
	return 1;
}

int writexboxbank( SINSTANCE *instance, SINFO *info, int element )
{
	SINFO *copy = NULL;
	int result = 0;
	SSOUND *sound;
	int i;

	copy = (SINFO *)galloc( sizeof( SINFO ) );
	if ( !copy )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
		goto error;
	}
	if ( !SIMEX_copysinfo( copy, info ) )
		goto error;
	for ( i = 0; i < copy->numsounds; i++ )
	{
		sound = copy->sound[i];
		if ( !( sound->playloc & ( SIMEX_PLAYLOC_MAINCPU | SIMEX_PLAYLOC_DS3DHW | SIMEX_PLAYLOC_DS2DHW ) ) )
		{
			sound->playloc = SIMEX_PLAYLOC_DS2DHW;
			SIMEXI_warningcb( "No playloc was specified for SND XBOX bank generate (patch %i), forcing to DS2DHW.", element );
		}
		if ( sound->playloc & SIMEX_PLAYLOC_MAINCPU )
		{
			if ( simexgplcodeavailable )
			{
				if ( sound->samplerep != SIMEX_EAXA_BLK && sound->samplerep != SIMEX_MT_BLK &&
					sound->samplerep != SIMEX_MT5_BLK && sound->samplerep != SIMEX_S16L_BLK &&
					sound->samplerep != SIMEX_EALAYER3 )
				{
					SIMEXI_setlasterr( "SND XBOX bank files with maincpu play location can only use XA, MicroTalk, EALayer3 and 16-bit samplereps." );
					goto error;
				}
			}
			else if ( sound->samplerep != SIMEX_EAXA_BLK && sound->samplerep != SIMEX_MT_BLK &&
				sound->samplerep != SIMEX_MT5_BLK && sound->samplerep != SIMEX_S16L_BLK )
			{
				SIMEXI_setlasterr( "SND XBOX bank files with maincpu play location can only use XA, MicroTalk and 16-bit samplereps." );
				goto error;
			}
		}
		if ( sound->playloc & ( SIMEX_PLAYLOC_DS3DHW | SIMEX_PLAYLOC_DS2DHW ) && sound->samplerep != SIMEX_S16L_BLK &&
			sound->samplerep != SIMEX_XBOXADPCM )
		{
			SIMEXI_setlasterr( "SND XBOX bank files with DS2DHW or DS3DHW play location can only use 16-bit and XBOX ADPCM samplereps." );
			goto error;
		}
	}
	result = SIMEXI_envaddsinfo( instance, instance->env, copy, element );
error:
	if ( copy )
		SIMEX_freesinfo( copy );
	return result;
}

int wclosexboxbank( SINSTANCE *instance )
{
	return wclosebank( instance, 0, 7 );
}

}
