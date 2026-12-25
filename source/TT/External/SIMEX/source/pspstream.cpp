#include <stdio.h>
#include <string.h>

#include "simexi.h"

namespace Simex
{

int aboutpspstream( SABOUT *about )
{
	about->Unknown000[0] = -1;
	about->Unknown008[0] = 0;
	about->Unknown008[1] = -1;
	about->importsamplereps[0] = SIMEX_S16L_BLK;
	about->importsamplereps[1] = SIMEX_EAXA_BLK;
	about->importsamplereps[2] = SIMEX_MT_BLK;
	about->importsamplereps[3] = SIMEX_MT5_BLK;
	about->importsamplereps[4] = SIMEX_EALAYER3;
	about->importsamplereps[5] = SIMEX_S8_BLK;
	about->importsamplereps[6] = -1;
	about->Unknown020[0] = -1;
	about->Unknown028[0] = 0;
	about->Unknown028[1] = -1;
	about->exportsamplereps[0] = SIMEX_S16L_BLK;
	about->exportsamplereps[1] = SIMEX_EAXA_BLK;
	about->exportsamplereps[2] = SIMEX_MT_BLK;
	about->exportsamplereps[3] = SIMEX_MT5_BLK;
	about->exportsamplereps[4] = SIMEX_ATRAC3_INT;
	about->exportsamplereps[5] = SIMEX_ATRAC3PLUS_INT;
	if ( simexgplcodeavailable )
	{
		about->exportsamplereps[6] = SIMEX_EALAYER3;
		about->exportsamplereps[7] = -1;
	}
	else
	{
		about->exportsamplereps[6] = -1;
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
	about->playlocdsp = 0;
	strcpy( about->name, "pspstream" );
	strcpy( about->description, "SND PSP stream" );
	return 1;
}

int ispspstream( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	return isstream( g, 10, 0 );
}

int infopspstream( SINSTANCE *instance, SINFO **info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	return infostream( instance, info, 10, 0 );
}

int readpspstream( SINSTANCE *instance, SINFO *info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from an element other than 0 was made." );
		return 0;
	}
	return readstream( instance, info, 10, 37, 0 );
}

int writepspstreamtimbre( Simex::FileHandle *g, SINFO *info )
{
	int channeltags[SIMEX_MAXTSCHANNELS] = { 152, 153 };
	int panningtags[SIMEX_MAXTSCHANNELS] = { 156, 157 };
	SSOUND *sound = info->sound[0];
	SSOUND temp;
	int nframes;
	int i;

	memcpy( &temp, sound, sizeof( SSOUND ) );
	sdefaultazimuths( &temp );
	if ( sound->samplerep == SIMEX_VAG_BLK )
		nframes = ( sound->numsamples + 27 ) / 28 * 28;
	else
		nframes = sound->numsamples;
	puttagmv( g, 128, 0, 0 );
	puttagmv( g, 133, 0, nframes );
	puttagmv( g, 130, 1, sound->channels );
	puttagmv( g, 132, 22050, sound->samplerate );
	puttagmv( g, 160, SIMEX_EAXA_BLK, sound->samplerep );
	puttagmv( g, 140, SIMEX_PLAYLOC_MAINCPU, sound->playloc );
	for ( i = 0; i < sound->channels; i++ )
	{
		puttagdata( g, channeltags[i], sound->tsdata[i], sound->tssize );
		puttagmv( g, panningtags[i], 0, temp.azimuth[i] - schancfg3d[sound->channels - 1][i] );
	}
	return 1;
}

int SIMEXI_writeatracchunk( SINSTANCE *instance, Simex::FileHandle *g, SINFO *info, int startsample, int numsamples,
	SCOMPSTATE *compstate[], int bigendian, int version, Simex::FileHandle *atracg, int atracsize, unsigned int atracheader )
{
	__int64 sampleendpos;
	int zerobyte;
	int samples;
	__int64 chunkpos;
	int offsets[SIMEX_MAXTSCHANNELS];
	SSOUND *sound;
	void *atracdata;
	unsigned char buffer[4];
	CHUNKHEADER chunkheader;
	int i;

	zerobyte = 0;
	chunkpos = Simex::FileHandle::Tell( g );
	Simex::FileHandle::PutM( &chunkheader.id, 'SCDl', 4 );
	chunkheader.size = 0;
	Simex::FileHandle::Write( g, &chunkheader, 8 );
	sound = info->sound[0];
	if ( startsample + numsamples > sound->numsamples )
		numsamples = sound->numsamples - startsample;
	samples = numsamples;
	if ( bigendian )
		Simex::FileHandle::PutM( buffer, samples, 4 );
	else
		Simex::FileHandle::PutI( buffer, samples, 4 );
	Simex::FileHandle::Write( g, buffer, 4 );
	for ( i = 0; i < sound->channels; i++ )
	{
		offsets[i] = 0;
		Simex::FileHandle::Write( g, &offsets[i], 4 );
	}
	Simex::FileHandle::Write( g, &atracheader, 4 );
	atracdata = Simex::Allocator::Alloc( atracsize );
	if ( !atracdata )
		return 0;
	Simex::FileHandle::Read( atracg, atracdata, atracsize );
	Simex::FileHandle::Write( g, atracdata, atracsize );
	Simex::Allocator::Free( atracdata );
	sampleendpos = Simex::FileHandle::Tell( g );
	while ( sampleendpos % 4 )
	{
		zerobyte = 0;
		Simex::FileHandle::Write( g, &zerobyte, 1 );
		sampleendpos++;
	}
	Simex::FileHandle::Seek( g, chunkpos );
	Simex::FileHandle::PutM( &chunkheader.id, 'SCDl', 4 );
	Simex::FileHandle::PutI( &chunkheader.size, (unsigned int)( sampleendpos - chunkpos ), 4 );
	Simex::FileHandle::Write( g, &chunkheader, 8 );
	Simex::FileHandle::Seek( g, sampleendpos );
	return 1;
}

int writepspstream( SINSTANCE *instance, SINFO *info, int element )
{
	SINFO *tempinfo = NULL;
	SSOUND *insound = info->sound[0];

	if ( element )
	{
		SIMEXI_setlasterr( "SND PSP stream files can only contain element 0." );
		return 0;
	}
	if ( insound->samplerep != SIMEX_ATRAC3_INT && insound->samplerep != SIMEX_ATRAC3PLUS_INT )
		return writestream( instance, info, 0, 10, 101 );
	else
	{
		SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS] = { 0 };
		int nchunks = 0;
		unsigned int consumed = 0;
		int nwritten = 0;
		int samplesthischunk;
		int expectedchunks;
		int trackoffsets[SIMEX_MAXTSCHANNELS] = { 0 };
		int i;
		int success = 0;
		Simex::FileHandle *atracg;
		SSOUND *sound;
		int versionnum;
		__int64 numchunkspos;
		unsigned int totalbytes;
		int chunksamples;
		int maxbytes;
		int blocksize;
		unsigned int blockheader;
		int firstsample;

		tempinfo = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
		if ( !tempinfo )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
			goto exit;
		}
		if ( !SIMEX_copysinfo( tempinfo, info ) )
			goto exit;
		sound = tempinfo->sound[0];
		versionnum = 101;
		if ( !( sound->playloc & SIMEX_PLAYLOC_MAINCPU ) )
		{
			sound->playloc = SIMEX_PLAYLOC_MAINCPU;
			SIMEXI_warningcb( "No playloc or invalid playloc was specified for PSP stream generate (patch %i), forcing to Maincpu.", element );
		}
		if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
			goto exit;
		if ( sound->loopend > 0 )
		{
			SIMEXI_setlasterr( "SND streams cannot contain loop points." );
			goto exit;
		}
		for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
			compstate[i]->streamed = 1;
		firstsample = 0;
		remove( "tmpatracstrm5464.at3" );
		atracg = Simex::FileHandle::WOpen( "tmpatracstrm5464.at3" );
		if ( !SIMEXI_exportsamplesfile( NULL, atracg, 0, sound->numsamples, versionnum, compstate, trackoffsets, sound ) )
		{
			SIMEXI_setlasterr( "Failed to encode data to ATRAC." );
			goto closefile;
		}
		Simex::FileHandle::Close( atracg );
		atracg = Simex::FileHandle::Open( "tmpatracstrm5464.at3" );
		totalbytes = (unsigned int)Simex::FileHandle::Len( atracg );
		maxbytes = 2036 - sound->channels * 4 - 4;
		// SDK bug: the length is added to the rounding term, not divided by the chunk size, so the count is far too high.
		expectedchunks = totalbytes + ( maxbytes - 1 ) / maxbytes;
		chunksamples = sound->numsamples / expectedchunks;
		tempinfo->fps = (float)sound->samplerate / chunksamples;
		tempinfo->defaultfps = 1;
		if ( !writeheaderchunk( instance->g, tempinfo, 0, 10, versionnum ) )
			goto closefile;
		numchunkspos = writenumchunkschunk( instance->g, 0 );
		while ( consumed < totalbytes )
		{
			blocksize = maxbytes;
			if ( blocksize >= (int)( totalbytes - consumed ) )
			{
				blocksize = totalbytes - consumed;
				samplesthischunk = sound->numsamples - nwritten;
			}
			else
			{
				samplesthischunk = (int)( (float)( consumed + blocksize ) / (float)totalbytes * sound->numsamples );
				samplesthischunk -= nwritten;
			}
			nwritten += samplesthischunk;
			blockheader = blocksize;
			blockheader &= 0xFFFF;
			if ( !SIMEXI_writeatracchunk( instance, instance->g, tempinfo, firstsample, samplesthischunk, compstate, 0, versionnum, atracg,
				blocksize, blockheader ) )
				goto closefile;
			nchunks++;
			consumed += blocksize;
			firstsample += samplesthischunk;
		}
		writeendchunk( instance->g, 0 );
		Simex::FileHandle::Seek( instance->g, numchunkspos );
		Simex::FileHandle::PutI( &expectedchunks, nchunks, 4 );
		Simex::FileHandle::Write( instance->g, &expectedchunks, 4 );
		success = 1;
closefile:
		Simex::FileHandle::Close( atracg );
exit:
		remove( "tmpatracstrm5464.at3" );
		if ( tempinfo )
			SIMEX_freesinfo( tempinfo );
		SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
		return success;
	}
}

}
