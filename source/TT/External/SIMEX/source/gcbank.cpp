#include <string.h>

#include "simexi.h"

namespace Simex
{

int aboutgcbank( SABOUT *about )
{
	about->Unknown000[0] = 5;
	about->Unknown000[1] = -1;
	about->Unknown008[0] = 2;
	about->Unknown008[1] = -1;
	about->importsamplereps[0] = SIMEX_S16B_BLK;
	about->importsamplereps[1] = SIMEX_GCADPCM;
	about->importsamplereps[2] = SIMEX_MT_BLK;
	about->importsamplereps[3] = SIMEX_EAXA_BLK;
	about->importsamplereps[4] = SIMEX_LAYER3;
	about->importsamplereps[5] = SIMEX_MT5_BLK;
	about->importsamplereps[6] = SIMEX_EALAYER3;
	about->importsamplereps[7] = -1;
	about->Unknown020[0] = 5;
	about->Unknown020[1] = -1;
	about->Unknown028[0] = 2;
	about->Unknown028[1] = -1;
	about->exportsamplereps[0] = SIMEX_S16B_BLK;
	about->exportsamplereps[1] = SIMEX_GCADPCM;
	about->exportsamplereps[2] = SIMEX_MT_BLK;
	about->exportsamplereps[3] = SIMEX_EAXA_BLK;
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
	about->playlocdsp = 1;
	about->playlocmaincpu = 1;
	strcpy( about->name, "gcbank" );
	strcpy( about->description, "SND GC bank" );
	return 1;
}

int isgcbank( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	return isbank( g, 1, 6 );
}

int OpenGcBank( SINSTANCE *instance )
{
	return OpenBank( instance, 1 );
}

int infogcbank( SINSTANCE *instance, SINFO **info, int element )
{
	return infobank( instance, info, element, 6, 1 );
}

int readgcbank( SINSTANCE *instance, SINFO *info, int element )
{
	return readbank( instance, info, element, 6, 38, 1 );
}

int writegctimbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset )
{
	unsigned char tagsize;
	int offsettags[SIMEX_MAXTSCHANNELS] = { 136, 137, 148, 149, 162, 163 };
	int chansidebandtags[SIMEX_MAXTSCHANNELS] = { 152, 153, 154, 155, 164, 165 };
	int pantags[SIMEX_MAXTSCHANNELS] = { 156, 157, 158, 159, 166, 167 };
	int codebooktags[SIMEX_MAXTSCHANNELS] = { 143, 144, 145, 171, 172, 173 };
	int loopstatetags[SIMEX_MAXTSCHANNELS] = { 141, 142, 139, 168, 169, 170 };
	short codebook[16];
	SSOUND copy;
	SSOUND *cursound;
	short shortval;
	unsigned char *ctx;
	unsigned char *data;
	unsigned char tag;
	int i;
	int j;

	cursound = env->info[element]->sound[track];
	memcpy( &copy, cursound, sizeof( SSOUND ) );
	sdefaultazimuths( &copy );
	puttagmv( g, 128, 2, 3 );
	puttagmv( g, 133, 0, cursound->numsamples );
	puttagmv( g, 130, 1, cursound->channels );
	puttagmv( g, 160, SIMEX_S16B_BLK, cursound->samplerep );
	puttagmv( g, 132, 24000, cursound->samplerate );
	puttagmv( g, 134, -1, cursound->loopstart );
	puttagmv( g, 135, -1, cursound->loopend );
	puttagmv( g, 140, SIMEX_PLAYLOC_DSP, cursound->playloc );
	for ( i = 0; i < cursound->channels; i++ )
	{
		puttagm( g, offsettags[i], 1, sampleoffsets[(int)cursound->sample[0]] + env->trackoffsets[(int)cursound->sample[0]][i] + dataoffset, 4 );
		puttagdata( g, chansidebandtags[i], cursound->tsdata[i], cursound->tssize );
		puttagmv( g, pantags[i], 0, copy.azimuth[i] - schancfg3d[cursound->channels - 1][i] );
		if ( cursound->samplerep == SIMEX_GCADPCM )
		{
			tag = codebooktags[i];
			Simex::FileHandle::Write( g, &tag, 1 );
			tagsize = 33;
			Simex::FileHandle::Write( g, &tagsize, 1 );
			data = (unsigned char *)cursound->codebook[i];
			for ( j = 0; j < 16; j++ )
				codebook[j] = Simex::FileHandle::GetM( data + j * 2, 2 );
			Simex::FileHandle::Write( g, codebook, 32 );
			Simex::FileHandle::Write( g, (unsigned char *)cursound->codebook[i] + 32, 1 );
			if ( cursound->loopend > 0 )
			{
				tag = 252;
				while ( Simex::FileHandle::Tell( g ) % 2 )
					Simex::FileHandle::Write( g, &tag, 1 );
				tag = loopstatetags[i];
				Simex::FileHandle::Write( g, &tag, 1 );
				tagsize = 5;
				Simex::FileHandle::Write( g, &tagsize, 1 );
				data = (unsigned char *)cursound->loopstate[i];
				ctx = data;
				shortval = Simex::FileHandle::GetM( data, 2 );
				Simex::FileHandle::Write( g, &shortval, 2 );
				shortval = Simex::FileHandle::GetM( data + 2, 2 );
				Simex::FileHandle::Write( g, &shortval, 2 );
				Simex::FileHandle::Write( g, ctx + 4, 1 );
			}
		}
	}
	if ( pass == 1 )
	{
		cursound->sample[0] = NULL;
		cursound->sample[1] = NULL;
	}
	tag = 252;
	while ( Simex::FileHandle::Tell( g ) % 4 != 2 )
		Simex::FileHandle::Write( g, &tag, 1 );
	puttagm( g, 138, 1, 0, 4 );
	return 1;
}

int writegcbank( SINSTANCE *instance, SINFO *info, int element )
{
	SINFO *copy = NULL;
	int result = 0;
	SSOUND *sound;
	int i;

	copy = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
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
		if ( !( sound->playloc & ( SIMEX_PLAYLOC_MAINCPU | SIMEX_PLAYLOC_DSP ) ) )
		{
			sound->playloc = SIMEX_PLAYLOC_DSP;
			SIMEXI_warningcb( "No playloc was specified for GC bank generate (patch %i), forcing to DSP.", element );
		}
		if ( sound->playloc & SIMEX_PLAYLOC_MAINCPU )
		{
			if ( simexgplcodeavailable )
			{
				if ( sound->samplerep != SIMEX_EAXA_BLK && sound->samplerep != SIMEX_MT_BLK &&
					sound->samplerep != SIMEX_S16B_BLK && sound->samplerep != SIMEX_LAYER3 &&
					sound->samplerep != SIMEX_EALAYER3 && sound->samplerep != SIMEX_MT5_BLK )
				{
					SIMEXI_setlasterr( "SND GC bank files with maincpu play location can only use XA, MicroTalk, 16-bit, MPEG layer3 and EALayer3 samplerep's." );
					goto error;
				}
			}
			else if ( sound->samplerep != SIMEX_EAXA_BLK && sound->samplerep != SIMEX_MT_BLK &&
				sound->samplerep != SIMEX_S16B_BLK && sound->samplerep != SIMEX_MT5_BLK )
			{
				SIMEXI_setlasterr( "SND GC bank files with maincpu play location can only use XA, MicroTalk and 16-bit samplerep's." );
				goto error;
			}
		}
		if ( sound->playloc & SIMEX_PLAYLOC_DSP && sound->samplerep != SIMEX_S16B_BLK && sound->samplerep != SIMEX_GCADPCM )
		{
			SIMEXI_setlasterr( "SND GC bank files with DSP play location can only use 16-bit, and GCADPCM samplerep's." );
			goto error;
		}
	}
	result = SIMEXI_envaddsinfo( instance, instance->env, copy, element );
error:
	if ( copy )
		SIMEX_freesinfo( copy );
	return result;
}

int wclosegcbank( SINSTANCE *instance )
{
	return wclosebank( instance, 1, 6 );
}

}
