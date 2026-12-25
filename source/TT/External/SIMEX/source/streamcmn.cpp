#include <string.h>

#include "simexi.h"

__int64 getstreampatchoffset( Simex::FileHandle *g, int bigendian )
{
	__int64 lastpos = 0;
	__int64 filesize = Simex::FileHandle::Len( g );
	CHUNKHEADER chunkheader;
	__int64 nextchunk;
	bool keepreading = true;

	while ( keepreading )
	{
		if ( Simex::FileHandle::Tell( g ) + 8 > filesize )
			return 0;
		if ( !Simex::FileHandle::Read( g, &chunkheader, 8 ) )
			return 0;
		if ( Simex::FileHandle::GetM( &chunkheader.id, 4 ) == 'SCHl' )
			return Simex::FileHandle::Tell( g );
		nextchunk = Simex::FileHandle::GetI( &chunkheader.size, 4 );
		nextchunk = Simex::FileHandle::Tell( g ) + nextchunk - 8;
		if ( !Simex::FileHandle::Seek( g, nextchunk ) )
			return 0;
		if ( Simex::FileHandle::Tell( g ) <= lastpos )
			return 0;
		else
			lastpos = Simex::FileHandle::Tell( g );
	}
	return 0;
}

int isstream( Simex::FileHandle *g, int platform, int bigendian )
{
	__int64 headeroffset;
	PATCHHEADER patchheader;
	unsigned char gstr[8];

	if ( !g )
		return 0;
	if ( Simex::FileHandle::Len( g ) < 50 )
		return 0;
	headeroffset = getstreampatchoffset( g, bigendian );
	if ( !headeroffset )
	{
		return 0;
	}
	Simex::FileHandle::Seek( g, headeroffset );
	if ( platform != 8 )
	{
		if ( !Simex::FileHandle::Read( g, &patchheader, 8 ) )
		{
			return 0;
		}
		if ( Simex::FileHandle::GetM( &patchheader.id, 2 ) == 'PT' && patchheader.platform == platform )
		{
			return 100;
		}
	}
	else
	{
		if ( !Simex::FileHandle::Read( g, gstr, 8 ) )
		{
			return 0;
		}
		if ( gstr[0] == 'G' && gstr[1] == 'S' && gstr[2] == 'T' && gstr[3] == 'R' )
		{
			return 100;
		}
	}
	return 0;
}

int infostream( SINSTANCE *instance, SINFO **info, int platform, int bigendian )
{
	__int64 offset;

	*info = NULL;
	offset = getstreampatchoffset( instance->g, bigendian );
	if ( !offset )
		return 1;
	return iinfopatch( instance, info, platform, bigendian, (int)offset );
}

int readstream( SINSTANCE *instance, SINFO *info, int platform, int fileformat, int bigendian )
{
	SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS] = { 0 };
	int chunksize;
	int i;
	unsigned char rawoffset[4];
	int retval;
	__int64 offsets[SIMEX_MAXTSCHANNELS] = { 0 };
	__int64 chunkpos;
	int samples;
	int totalsamples;
	SSOUND *sound;
	int origsamplerep;
	bool parsing;
	CHUNKHEADER chunkheader;

	totalsamples = 0;
	retval = 0;
	sound = info->sound[0];
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	if ( SIMEXI_allocatetracks( sound ) < 0 )
		goto exit;
	for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
		compstate[i]->streamed = 1;
	parsing = true;
	while ( parsing )
	{
		chunkpos = Simex::FileHandle::Tell( instance->g );
		Simex::FileHandle::Read( instance->g, &chunkheader, 8 );
		chunksize = Simex::FileHandle::GetI( &chunkheader.size, 4 );
		if ( Simex::FileHandle::GetM( &chunkheader.id, 4 ) == 'SCDl' )
		{
			Simex::FileHandle::Read( instance->g, &samples, 4 );
			if ( sound->version >= 1 || platform == 10 || platform == 14 || platform == 15 || platform == 16 || platform == 17 || platform == 13 )
			{
				for ( i = 0; i < sound->channels; i++ )
				{
					Simex::FileHandle::Read( instance->g, rawoffset, 4 );
					if ( bigendian )
						offsets[i] = Simex::FileHandle::GetM( rawoffset, 4 );
					else
						offsets[i] = Simex::FileHandle::GetI( rawoffset, 4 );
				}
			}
			if ( bigendian )
				samples = Simex::FileHandle::GetM( &samples, 4 );
			else
				samples = Simex::FileHandle::GetI( &samples, 4 );
			if ( sound->samplerep == SIMEX_EAXA_BLK )
			{
				if ( !sound->version && platform != 10 )
					Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) + 8 );
				else
				{
					for ( i = 0; i < sound->channels; i++ )
						offsets[i] += 4;
				}
			}
			else if ( sound->samplerep == SIMEX_MT_BLK || sound->samplerep == SIMEX_MT5_BLK )
				Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) + 1 );
			if ( sound->samplerep == SIMEX_LAYER2 )
			{
				compstate[0]->mpegchunksize = chunksize;
				if ( !totalsamples && !( samples % 1152 ) )
					samples -= 481;
			}
			if ( sound->samplerep == SIMEX_LAYER3 )
				compstate[0]->mpegchunksize = chunksize;
			if ( sound->samplerep == SIMEX_EALAYER3 )
				compstate[0]->ealayer3chunksize = chunksize;
			if ( sound->version >= 1 || platform == 10 || platform == 14 || platform == 15 || platform == 16 || platform == 17 || platform == 13 )
			{
				for ( i = 0; i < sound->channels; i++ )
					offsets[i] += (int)Simex::FileHandle::Tell( instance->g );
			}
			else
				offsets[0] = (int)Simex::FileHandle::Tell( instance->g );
			sound->codecversion = PlatformToCodecVer( platform, sound->version, sound->samplerep );
			origsamplerep = sound->samplerep;
			if ( instance->fileformat == SIMEX_PCSTREAMINT || instance->fileformat == SIMEX_XENONSTREAMINT ||
				instance->fileformat == SIMEX_PS3STREAMINT || instance->fileformat == SIMEX_PSPSTREAMINT ||
				instance->fileformat == SIMEX_WIISTREAMINT )
				sound->samplerep = SIMEX_S16B_BLK;
			if ( !SIMEXI_importsamples( instance->g, offsets, 0, totalsamples, samples, sound->channels, sound->samplerep, 0,
				compstate, sound->sample, sound ) )
				goto exit;
			sound->samplerep = origsamplerep;
			totalsamples += samples;
		}
		else if ( Simex::FileHandle::GetM( &chunkheader.id, 4 ) == 'SCEl' )
		{
			retval = 1;
			goto exit;
		}
		Simex::FileHandle::Seek( instance->g, chunkpos + chunksize );
	}
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return retval;
}

namespace Simex
{

int CloseStreamCmn( SINSTANCE *instance )
{
	return 1;
}

}

int writeheaderchunk( Simex::FileHandle *g, SINFO *info, int bigendian, int platform, int version )
{
	__int64 remainder;
	PATCHHEADER patch;
	unsigned int fpsscaled;
	SSOUND *sound;
	int paddata;
	__int64 chunkstart;
	int size;
	CHUNKHEADER chunkheader;
	unsigned char header[8];
	__int64 chunkend;
	int i;

	paddata = 0;
	size = 0;
	sound = info->sound[0];
	chunkstart = Simex::FileHandle::Tell( g );
	Simex::FileHandle::PutM( &chunkheader.id, 'SCHl', 4 );
	Simex::FileHandle::PutI( &chunkheader.size, size, 4 );
	Simex::FileHandle::Write( g, &chunkheader, 8 );
	if ( platform != 8 )
	{
		Simex::FileHandle::PutM( &patch.id, 'PT', 2 );
		patch.platform = platform;
		patch.version = 0;
		Simex::FileHandle::Write( g, &patch, 4 );
	}
	else
	{
		Simex::FileHandle::PutM( header, 'GSTR', 4 );
		header[4] = 1;
		header[5] = 0;
		header[6] = 0;
		Simex::FileHandle::Write( g, header, 8 );
	}
	fpsscaled = (unsigned int)( info->fps * 16777216.0f );
	if ( platform != 8 )
		puttagmv( g, 0, 0xF000000, fpsscaled );
	else
		puttagmv( g, 0, 0x5000000, fpsscaled );
	for ( i = 0; i < SIMEX_MAXUSERDATA; i++ )
	{
		if ( sound->userdata[i] )
		{
			SIMEXI_aligntag( g, sound->userdatasize[i], 4 );
			puttagdata( g, 20, sound->userdata[i], sound->userdatasize[i] );
		}
	}
	puttagmv( g, 5, 50, sound->quality );
	puttagmv( g, 6, 0, 101 );
	putmarker( g, 253 );
	if ( !platform )
		Simex::writepcstreamtimbre( g, info );
	else if ( platform == 7 )
		Simex::writexboxstreamtimbre( g, info );
	else if ( platform == 5 )
		Simex::writeps2streamtimbre( g, info );
	else if ( platform == 6 )
		Simex::writegcstreamtimbre( g, info );
	else if ( platform == 8 )
		Simex::writesndstreamtimbre( g, info );
	else if ( platform == 9 )
		Simex::writexenonstreamtimbre( g, info );
	else if ( platform == 14 )
		Simex::WritePs3StreamTimbre( g, info );
	else if ( platform == 16 )
		Simex::WriteWiiStreamTimbre( g, info );
	else if ( platform == 10 )
		Simex::writepspstreamtimbre( g, info );
	else
	{
		SIMEXI_setlasterr( "Unsupported stream platform in writeheaderchunk." );
		return 0;
	}
	putmarker( g, 255 );
	remainder = Simex::FileHandle::Tell( g ) % 4;
	if ( remainder )
		Simex::FileHandle::Write( g, &paddata, (int)( 4 - remainder ) );
	chunkend = Simex::FileHandle::Tell( g );
	Simex::FileHandle::Seek( g, chunkstart );
	Simex::FileHandle::PutM( &chunkheader.id, 'SCHl', 4 );
	Simex::FileHandle::PutI( &chunkheader.size, (unsigned int)( chunkend - chunkstart ), 4 );
	Simex::FileHandle::Write( g, &chunkheader, 8 );
	Simex::FileHandle::Seek( g, chunkend );
	return 1;
}

__int64 writenumchunkschunk( Simex::FileHandle *g, int bigendian )
{
	CHUNKHEADER chunkheader;
	__int64 numchunkspos;
	int numchunks;

	Simex::FileHandle::PutM( &chunkheader.id, 'SCCl', 4 );
	Simex::FileHandle::PutI( &chunkheader.size, 12, 4 );
	Simex::FileHandle::Write( g, &chunkheader, 8 );
	numchunkspos = Simex::FileHandle::Tell( g );
	numchunks = 0;
	Simex::FileHandle::Write( g, &numchunks, 4 );
	return numchunkspos;
}

int SIMEXI_writedatachunk( SINSTANCE *instance, Simex::FileHandle *g, SINFO *info, int startsample, int numsamples,
	SCOMPSTATE *compstate[], int bigendian, int version )
{
	__int64 sampleendpos;
	int zerobyte;
	int samples;
	__int64 chunkpos;
	int offsets[SIMEX_MAXTSCHANNELS];
	SSOUND *sound;
	__int64 channeloffsetposition;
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
	if ( samples > 0 )
	{
		if ( !startsample )
		{
			if ( sound->samplerep == SIMEX_LAYER2 )
				samples -= 481;
			if ( sound->samplerep == SIMEX_LAYER3 || sound->samplerep == SIMEX_EALAYER3 )
				samples -= 1105;
		}
		if ( startsample + numsamples >= sound->numsamples )
		{
			if ( sound->samplerep == SIMEX_LAYER2 )
				samples += 481;
			if ( sound->samplerep == SIMEX_LAYER3 || sound->samplerep == SIMEX_EALAYER3 )
				samples += 1105;
		}
	}
	if ( bigendian )
		Simex::FileHandle::PutM( buffer, samples, 4 );
	else
		Simex::FileHandle::PutI( buffer, samples, 4 );
	Simex::FileHandle::Write( g, buffer, 4 );
	channeloffsetposition = Simex::FileHandle::Tell( g );
	for ( i = 0; i < sound->channels; i++ )
		Simex::FileHandle::Write( g, &offsets[i], 4 );
	if ( !SIMEXI_exportsamplesfile( instance, g, startsample, numsamples, version, compstate, offsets, sound ) )
		return 0;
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
	Simex::FileHandle::Seek( g, channeloffsetposition );
	for ( i = 0; i < sound->channels; i++ )
	{
		if ( bigendian )
			Simex::FileHandle::PutM( &offsets[i], offsets[i], 4 );
		else
			Simex::FileHandle::PutI( &offsets[i], offsets[i], 4 );
		Simex::FileHandle::Write( g, &offsets[i], 4 );
	}
	Simex::FileHandle::Seek( g, sampleendpos );
	return 1;
}

int writeendchunk( Simex::FileHandle *g, int bigendian )
{
	__int64 chunkstart;
	CHUNKHEADER chunkheader;
	__int64 chunkend;

	chunkstart = Simex::FileHandle::Tell( g );
	Simex::FileHandle::PutM( &chunkheader.id, 'SCEl', 4 );
	Simex::FileHandle::PutI( &chunkheader.size, 8, 4 );
	Simex::FileHandle::Write( g, &chunkheader, 8 );
	chunkend = Simex::FileHandle::Tell( g );
	return 1;
}

int writestream( SINSTANCE *instance, SINFO *info, int bigendian, int platform, int version )
{
	unsigned int nchunks;
	int nwritten;
	SCOMPSTATE *encoderstate[SIMEX_MAXTSCHANNELS] = { 0 };
	int nsamples;
	unsigned char numchunksbytes[4];
	int granule;
	int i;
	__int64 numchunkspos;
	int success;
	SSOUND *sound;
	int chunksamples;
	SIMEXFILTERPARAM cropparams[2];
	int firstsample;

	nchunks = 0;
	nwritten = 0;
	granule = 1;
	success = 0;
	if ( SIMEXI_allocatecompstate( encoderstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	sound = info->sound[0];
	if ( sound->loopend > 0 )
	{
		SIMEXI_setlasterr( "SND streams cannot contain loop points." );
		goto exit;
	}
	if ( sound->samplerep == SIMEX_EAXA_BLK )
		granule = 28;
	else if ( sound->samplerep == SIMEX_XBOXADPCM )
		granule = 64;
	else if ( sound->samplerep == SIMEX_MT_BLK || sound->samplerep == SIMEX_MT5_BLK )
		granule = 432;
	else if ( sound->samplerep == SIMEX_LAYER1 )
		granule = 384;
	else if ( sound->samplerep == SIMEX_LAYER2 )
		granule = 1152;
	else if ( sound->samplerep == SIMEX_LAYER3 || sound->samplerep == SIMEX_EALAYER3 )
	{
		if ( sound->samplerate >= 32000 )
			granule = 1152;
		else
			granule = 576;
	}
	if ( platform == 6 && sound->samplerep == SIMEX_S16B_BLK )
		granule = 16;
	if ( sound->samplerep == SIMEX_XBOXADPCM )
	{
		cropparams[0].value = 0;
		cropparams[1].value = ( sound->numsamples + granule - 1 ) / granule * granule;
		SIMEX_filterssound( sound, SIMEX_FILTER_CROP, cropparams );
	}
	if ( info->fps <= 0.0 )
		info->fps = 15.0f;
	chunksamples = (int)( sound->samplerate / info->fps );
	if ( chunksamples % granule )
		chunksamples += granule - chunksamples % granule;
	for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
		encoderstate[i]->streamed = 1;
	firstsample = 0;
	if ( !writeheaderchunk( instance->g, info, bigendian, platform, version ) )
		goto exit;
	numchunkspos = writenumchunkschunk( instance->g, bigendian );
	while ( firstsample < sound->numsamples )
	{
		chunksamples = (int)( ( (float)( nchunks + 1 ) * sound->samplerate ) / info->fps ) - nwritten;
		nsamples = chunksamples;
		if ( nsamples % granule )
			nsamples += granule - nsamples % granule;
		nwritten += nsamples;
		if ( !SIMEXI_writedatachunk( instance, instance->g, info, firstsample, nsamples, encoderstate, bigendian, version ) )
			goto exit;
		nchunks++;
		firstsample += nsamples;
	}
	writeendchunk( instance->g, bigendian );
	Simex::FileHandle::Seek( instance->g, numchunkspos );
	if ( bigendian )
		Simex::FileHandle::PutM( numchunksbytes, nchunks, 4 );
	else
		Simex::FileHandle::PutI( numchunksbytes, nchunks, 4 );
	Simex::FileHandle::Write( instance->g, numchunksbytes, 4 );
	success = 1;
exit:
	SIMEXI_freecompstate( encoderstate, SIMEX_MAXTSCHANNELS );
	return success;
}
