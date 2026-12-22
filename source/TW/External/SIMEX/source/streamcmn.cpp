#include <string.h>

#include "simexi.h"

__int64 getstreampatchoffset( GSTREAM *g, int bigendian )
{
	__int64 lastpos = 0;
	__int64 filesize = glen( g );
	CHUNKHEADER chunkheader;
	__int64 nextchunk;
	bool keepreading = true;

	while ( keepreading )
	{
		if ( gtell( g ) + 8 > filesize )
			return 0;
		if ( !gread( g, &chunkheader, 8 ) )
			return 0;
		if ( ggetm( &chunkheader.id, 4 ) == 'SCHl' )
			return gtell( g );
		nextchunk = ggeti( &chunkheader.size, 4 );
		nextchunk = gtell( g ) + nextchunk - 8;
		if ( !gseek( g, nextchunk ) )
			return 0;
		if ( gtell( g ) <= lastpos )
			return 0;
		else
			lastpos = gtell( g );
	}
	return 0;
}

int isstream( GSTREAM *g, int platform, int bigendian )
{
	__int64 savedpos;
	__int64 headeroffset;
	PATCHHEADER patchheader;
	unsigned char gstr[8];

	if ( glen( g ) < 50 )
		return 0;
	savedpos = gtell( g );
	headeroffset = getstreampatchoffset( g, bigendian );
	if ( !headeroffset )
	{
		gseek( g, savedpos );
		return 0;
	}
	gseek( g, headeroffset );
	if ( platform != 8 )
	{
		if ( !gread( g, &patchheader, 8 ) )
		{
			gseek( g, savedpos );
			return 0;
		}
		if ( ggetm( &patchheader.id, 2 ) == 'PT' && patchheader.platform == platform )
		{
			gseek( g, savedpos );
			return 100;
		}
	}
	else
	{
		if ( !gread( g, gstr, 8 ) )
		{
			gseek( g, savedpos );
			return 0;
		}
		if ( gstr[0] == 'G' && gstr[1] == 'S' && gstr[2] == 'T' && gstr[3] == 'R' )
		{
			gseek( g, savedpos );
			return 100;
		}
	}
	gseek( g, savedpos );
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
		chunkpos = gtell( instance->g );
		gread( instance->g, &chunkheader, 8 );
		chunksize = ggeti( &chunkheader.size, 4 );
		if ( ggetm( &chunkheader.id, 4 ) == 'SCDl' )
		{
			gread( instance->g, &samples, 4 );
			if ( sound->version >= 1 || platform == 10 || platform == 14 || platform == 15 || platform == 13 )
			{
				for ( i = 0; i < sound->channels; i++ )
				{
					gread( instance->g, rawoffset, 4 );
					if ( bigendian )
						offsets[i] = ggetm( rawoffset, 4 );
					else
						offsets[i] = ggeti( rawoffset, 4 );
				}
			}
			if ( bigendian )
				samples = ggetm( &samples, 4 );
			else
				samples = ggeti( &samples, 4 );
			if ( sound->samplerep == SIMEX_EAXA_BLK )
			{
				if ( !sound->version && platform != 10 )
					gseek( instance->g, gtell( instance->g ) + 8 );
				else
				{
					for ( i = 0; i < sound->channels; i++ )
						offsets[i] += 4;
				}
			}
			else if ( sound->samplerep == SIMEX_MT_BLK || sound->samplerep == SIMEX_MT5_BLK )
				gseek( instance->g, gtell( instance->g ) + 1 );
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
			if ( sound->version >= 1 || platform == 10 || platform == 14 || platform == 15 || platform == 13 )
			{
				for ( i = 0; i < sound->channels; i++ )
					offsets[i] += (int)gtell( instance->g );
			}
			else
				offsets[0] = (int)gtell( instance->g );
			sound->codecversion = PlatformToCodecVer( platform, sound->version, sound->samplerep );
			origsamplerep = sound->samplerep;
			if ( instance->fileformat == SIMEX_PCSTREAMINT || instance->fileformat == SIMEX_XENONSTREAMINT ||
				instance->fileformat == SIMEX_PS3STREAMINT || instance->fileformat == SIMEX_PSPSTREAMINT )
				sound->samplerep = SIMEX_S16B_BLK;
			if ( !SIMEXI_importsamples( instance->g, offsets, 0, totalsamples, samples, sound->channels, sound->samplerep, 0,
				compstate, sound->sample, sound ) )
				goto exit;
			sound->samplerep = origsamplerep;
			totalsamples += samples;
		}
		else if ( ggetm( &chunkheader.id, 4 ) == 'SCEl' )
		{
			retval = 1;
			goto exit;
		}
		gseek( instance->g, chunkpos + chunksize );
	}
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return retval;
}

namespace Simex
{

int CloseStreamCmn( SINSTANCE *instance )
{
	int result = 1;

	if ( instance && !gfree( instance ) )
		result = 0;
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

}

int writeheaderchunk( GSTREAM *g, SINFO *info, int bigendian, int platform, int version )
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
	chunkstart = gtell( g );
	gputm( &chunkheader.id, 'SCHl', 4 );
	gputi( &chunkheader.size, size, 4 );
	gwrite( g, &chunkheader, 8 );
	if ( platform != 8 )
	{
		gputm( &patch.id, 'PT', 2 );
		patch.platform = platform;
		patch.version = 0;
		gwrite( g, &patch, 4 );
	}
	else
	{
		gputm( header, 'GSTR', 4 );
		header[4] = 1;
		header[5] = 0;
		header[6] = 0;
		gwrite( g, header, 8 );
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
	else if ( platform == 10 )
		Simex::writepspstreamtimbre( g, info );
	else
	{
		SIMEXI_setlasterr( "Unsupported stream platform in writeheaderchunk." );
		return 0;
	}
	putmarker( g, 255 );
	remainder = gtell( g ) % 4;
	if ( remainder )
		gwrite( g, &paddata, (int)( 4 - remainder ) );
	chunkend = gtell( g );
	gseek( g, chunkstart );
	gputm( &chunkheader.id, 'SCHl', 4 );
	gputi( &chunkheader.size, (unsigned int)( chunkend - chunkstart ), 4 );
	gwrite( g, &chunkheader, 8 );
	gseek( g, chunkend );
	return 1;
}

__int64 writenumchunkschunk( GSTREAM *g, int bigendian )
{
	CHUNKHEADER chunkheader;
	__int64 numchunkspos;
	int numchunks;

	gputm( &chunkheader.id, 'SCCl', 4 );
	gputi( &chunkheader.size, 12, 4 );
	gwrite( g, &chunkheader, 8 );
	numchunkspos = gtell( g );
	numchunks = 0;
	gwrite( g, &numchunks, 4 );
	return numchunkspos;
}

int SIMEXI_writedatachunk( SINSTANCE *instance, GSTREAM *g, SINFO *info, int startsample, int numsamples,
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
	chunkpos = gtell( g );
	gputm( &chunkheader.id, 'SCDl', 4 );
	chunkheader.size = 0;
	gwrite( g, &chunkheader, 8 );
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
		gputm( buffer, samples, 4 );
	else
		gputi( buffer, samples, 4 );
	gwrite( g, buffer, 4 );
	channeloffsetposition = gtell( g );
	for ( i = 0; i < sound->channels; i++ )
		gwrite( g, &offsets[i], 4 );
	if ( !SIMEXI_exportsamplesfile( instance, g, startsample, numsamples, version, compstate, offsets, sound ) )
		return 0;
	sampleendpos = gtell( g );
	while ( sampleendpos % 4 )
	{
		zerobyte = 0;
		gwrite( g, &zerobyte, 1 );
		sampleendpos++;
	}
	gseek( g, chunkpos );
	gputm( &chunkheader.id, 'SCDl', 4 );
	gputi( &chunkheader.size, (unsigned int)( sampleendpos - chunkpos ), 4 );
	gwrite( g, &chunkheader, 8 );
	gseek( g, channeloffsetposition );
	for ( i = 0; i < sound->channels; i++ )
	{
		if ( bigendian )
			gputm( &offsets[i], offsets[i], 4 );
		else
			gputi( &offsets[i], offsets[i], 4 );
		gwrite( g, &offsets[i], 4 );
	}
	gseek( g, sampleendpos );
	return 1;
}

int writeendchunk( GSTREAM *g, int bigendian )
{
	__int64 chunkstart;
	CHUNKHEADER chunkheader;
	__int64 chunkend;

	chunkstart = gtell( g );
	gputm( &chunkheader.id, 'SCEl', 4 );
	gputi( &chunkheader.size, 8, 4 );
	gwrite( g, &chunkheader, 8 );
	chunkend = gtell( g );
	return 1;
}

namespace Simex
{

int WOpenStreamCmn( SINSTANCE **instance, GSTREAM *g )
{
	int result = 0;
	SINSTANCE *newinstance;

	newinstance = (SINSTANCE *)galloc( sizeof( SINSTANCE ) );
	if ( newinstance )
	{
		memset( newinstance, 0, sizeof( SINSTANCE ) );
		newinstance->g = g;
		*instance = newinstance;
		result = 1;
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for a SINSTANCE structure." );
	return result;
}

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
		chunksamples = (int)( (double)( nchunks + 1 ) * sound->samplerate / info->fps ) - nwritten;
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
	gseek( instance->g, numchunkspos );
	if ( bigendian )
		gputm( numchunksbytes, nchunks, 4 );
	else
		gputi( numchunksbytes, nchunks, 4 );
	gwrite( instance->g, numchunksbytes, 4 );
	success = 1;
exit:
	SIMEXI_freecompstate( encoderstate, SIMEX_MAXTSCHANNELS );
	return success;
}

namespace Simex
{

int WCloseStreamCmn( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

}
