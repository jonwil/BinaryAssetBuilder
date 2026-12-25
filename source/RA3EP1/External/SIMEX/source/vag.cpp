#include <string.h>

#include "simexi.h"

struct VAGHEADER
{
	char id[4];
	int version;
	int reserved1;
	int size;
	int samplerate;
	char reserved2[12];
	char name[16];
};

int aboutvag( SABOUT *about )
{
	about->Unknown000[0] = -1;
	about->Unknown008[0] = -1;
	about->importsamplereps[0] = SIMEX_VAG_BLK;
	about->importsamplereps[1] = -1;
	about->Unknown020[0] = -1;
	about->Unknown028[0] = -1;
	about->exportsamplereps[0] = SIMEX_VAG_BLK;
	about->exportsamplereps[1] = -1;
	about->Unknown040 = 1;
	about->Unknown044 = 1;
	about->maxchannels = 1;
	about->canimport = 1;
	about->canexport = 1;
	about->Unknown084_20 = 1;
	strcpy( about->name, "vag" );
	strcpy( about->description, "Sony VAG" );
	return 1;
}

int isvag( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	if ( !g )
		return 0;
	int ret = 0;
	VAGHEADER head;

	if ( Simex::FileHandle::Read( g, &head, sizeof( VAGHEADER ) ) && !strncmp( head.id, "VAGp", 4 ) )
		ret = 100;
	return ret;
}

int infovag( SINSTANCE *instance, SINFO **info, int element )
{
	SCOMPSTATE *decoderstate[SIMEX_MAXTSCHANNELS] = { 0 };
	__int64 dataoffsets[SIMEX_MAXTSCHANNELS] = { 0 };
	SINFO *sinfo = NULL;
	int result = 0;
	int nbytes;
	VAGHEADER head;
	SSOUND *cursound;

	*info = NULL;
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from an element other than 0 was made." );
		goto exit;
	}
	if ( SIMEXI_allocatecompstate( decoderstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	Simex::FileHandle::Seek( instance->g, 0 );
	result = Simex::FileHandle::Read( instance->g, &head, sizeof( VAGHEADER ) );
	if ( !result )
	{
		SIMEXI_setlasterr( "Problem reading VAG header from disk." );
		goto exit;
	}
	result = 0;
	*info = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
	sinfo = *info;
	if ( !sinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for an SINFO structure." );
		goto exit;
	}
	SIMEX_defaultsinfo( sinfo );
	cursound = sinfo->sound[0];
	cursound->samplerate = Simex::FileHandle::GetM( &head.samplerate, 4 );
	cursound->channels = 1;
	cursound->numsamples = Simex::FileHandle::GetM( &head.size, 4 ) * 28 / 16;
	cursound->samplerep = SIMEX_VAG_BLK;
	nbytes = cursound->numsamples * 2;
	if ( SIMEXI_allocatetracks( cursound ) < 0 )
		goto exit;
	dataoffsets[0] = sizeof( VAGHEADER );
	result = SIMEXI_importsamples( instance->g, dataoffsets, 0, 0, cursound->numsamples, cursound->channels, SIMEX_VAG_BLK, 0,
		decoderstate, cursound->sample, cursound );
	cursound->loopstart = decoderstate[0]->loopstart;
	cursound->loopend = decoderstate[0]->loopend;
	SIMEX_filterremovesilentvagblocks( cursound );
exit:
	SIMEXI_freecompstate( decoderstate, SIMEX_MAXTSCHANNELS );
	return result;
}

int readvag( SINSTANCE *instance, SINFO *info, int element )
{
	return 1;
}

int closevag( SINSTANCE *instance )
{
	return 1;
}

int writevag( SINSTANCE *instance, SINFO *info, int element )
{
	SINFO *copy;
	SCOMPSTATE *encoderstate[SIMEX_MAXTSCHANNELS] = { 0 };
	int result = 0;
	VAGHEADER head;
	int frames;
	SSOUND *cursound;
	int trackoffsets[SIMEX_MAXTSCHANNELS];
	int i;

	copy = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
	if ( !copy )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
		goto exit;
	}
	if ( !SIMEX_copysinfo( copy, info ) )
		goto exit;
	if ( element )
	{
		SIMEXI_setlasterr( "VAG files can only contain element 0." );
		goto exit;
	}
	cursound = copy->sound[0];
	if ( cursound->channels != 1 )
	{
		SIMEXI_setlasterr( "VAG files can only be mono." );
		goto exit;
	}
	if ( SIMEXI_allocatecompstate( encoderstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	SIMEX_filtertruncatesustainendsinfo( copy );
	frames = SIMEX_filtercalcpsxnumframes( cursound );
	cursound->samplerep = SIMEX_VAG_BLK;
	strncpy( head.id, "VAGp", 4 );
	Simex::FileHandle::PutM( &head.version, 2, 4 );
	Simex::FileHandle::PutM( &head.size, frames * 16 / 28, 4 );
	Simex::FileHandle::PutM( &head.samplerate, cursound->samplerate, 4 );
	head.reserved1 = 0;
	head.reserved2[0] = 0xc6;
	head.reserved2[1] = 0x76;
	head.reserved2[2] = 0xff;
	head.reserved2[3] = 0xff;
	head.reserved2[4] = 0x58;
	head.reserved2[5] = 0xa2;
	head.reserved2[6] = 0x00;
	head.reserved2[7] = 0x34;
	head.reserved2[8] = 0x99;
	head.reserved2[9] = 0xde;
	head.reserved2[10] = 0x00;
	head.reserved2[11] = 0x11;
	for ( i = 0; i < 16; i++ )
		head.name[i] = 0;
	head.name[0] = 'P';
	head.name[1] = 'S';
	head.name[2] = 'X';
	head.name[3] = '.';
	head.name[4] = 'A';
	head.name[5] = 'I';
	head.name[6] = 'F';
	head.name[7] = 'F';
	Simex::FileHandle::Seek( instance->g, 0 );
	if ( !Simex::FileHandle::Write( instance->g, &head, sizeof( VAGHEADER ) ) )
	{
		SIMEXI_setlasterr( "Error writing VAG header." );
		goto exit;
	}
	encoderstate[0]->loopstart = cursound->loopstart;
	encoderstate[0]->loopend = cursound->loopend;
	result = SIMEXI_exportsamplesfile( instance, instance->g, 0, cursound->numsamples, 0, encoderstate, trackoffsets, cursound );
exit:
	SIMEX_freesinfo( copy );
	SIMEXI_freecompstate( encoderstate, SIMEX_MAXTSCHANNELS );
	return result;
}
