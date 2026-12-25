#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutxenonbank()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = 5;
		about->Unknown000[1] = -1;
		about->Unknown008[0] = 1;
		about->Unknown008[1] = -1;
		about->importsamplereps[0] = SIMEX_S16B_BLK;
		about->importsamplereps[1] = SIMEX_EAXA_BLK;
		about->importsamplereps[2] = SIMEX_MT_BLK;
		about->importsamplereps[3] = SIMEX_MT5_BLK;
		about->importsamplereps[4] = SIMEX_EALAYER3;
		about->importsamplereps[5] = -1;
		about->Unknown020[0] = 5;
		about->Unknown020[1] = -1;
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
		strcpy( about->name, "xenonbank" );
		strcpy( about->description, "SND Xenon bank" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isxenonbank( GSTREAM *g )
{
	return isbank( g, 1, 9 );
}

int OpenXenonBank( SINSTANCE *instance )
{
	return OpenBank( instance, 1 );
}

int infoxenonbank( SINSTANCE *instance, SINFO **info, int element )
{
	return infobank( instance, info, element, 9, 1 );
}

int readxenonbank( SINSTANCE *instance, SINFO *info, int element )
{
	return readbank( instance, info, element, 9, 38, 1 );
}

int writexenontimbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset )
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
	puttagmv( g, 128, 1, 1 );
	puttagmv( g, 133, 0, cursound->numsamples );
	puttagmv( g, 130, 1, cursound->channels );
	puttagmv( g, 160, SIMEX_EAXA_BLK, cursound->samplerep );
	puttagmv( g, 132, 44100, cursound->samplerate );
	puttagmv( g, 134, -1, cursound->loopstart );
	puttagmv( g, 135, -1, cursound->loopend );
	puttagmv( g, 140, SIMEX_PLAYLOC_DEFAULT, SIMEX_PLAYLOC_MAINCPU );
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

int writexenonbank( SINSTANCE *instance, SINFO *info, int element )
{
	return SIMEXI_envaddsinfo( instance, instance->env, info, element );
}

int wclosexenonbank( SINSTANCE *instance )
{
	return wclosebank( instance, 1, 9 );
}

}
