#include <stdio.h>
#include <string.h>

#include "simexi.h"

int SIMEXI_readgccodebook( GSTREAM *g, SSOUND *sound, int bigendian, int channel )
{
	short *coefs;
	int i;

	coefs = (short *)galloc( 33 );
	if ( !coefs )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for code book data." );
		return -1;
	}
	gread( g, coefs, 33 );
	// SDK bug: the pointer is tested again instead of what gread returned, so a short read goes unnoticed.
	if ( !coefs )
	{
		SIMEXI_setlasterr( "Couldn't read code book data." );
		return -1;
	}
	for ( i = 0; i < 16; i++ )
	{
		if ( bigendian )
			coefs[i] = ggetm( &coefs[i], 2 );
		else
			coefs[i] = ggeti( &coefs[i], 2 );
	}
	sound->codebook[channel] = coefs;
	sound->codebooksize[channel] = 33;
	return 0;
}

int SIMEXI_readTsSidebandData( GSTREAM *g, SSOUND *sound, int channel, int size )
{
	void *data;

	data = galloc( size );
	if ( !data )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for ts sideband data." );
		return -1;
	}
	gread( g, data, size );
	// SDK bug: the pointer is tested again instead of what gread returned, so a short read goes unnoticed.
	if ( !data )
	{
		SIMEXI_setlasterr( "Couldn't read ts sideband data." );
		return -1;
	}
	sound->tsdata[channel] = data;
	sound->tssize = size;
	return 0;
}

void SIMEXI_aligntag( GSTREAM *g, int size, int alignment )
{
	int tagsize = 2;
	unsigned char pad = 252;
	int target;

	if ( size >= 255 )
		tagsize += 4;
	target = alignment - tagsize % alignment;
	while ( gtell( g ) % alignment != target )
		gwrite( g, &pad, 1 );
}

int gettagdata( void *data, int size )
{
	unsigned char *bytes = (unsigned char *)data;
	int value = 0;
	int nbytes = size;

	while ( size-- )
	{
		value = ( value << 8 ) + *bytes;
		bytes++;
	}
	if ( nbytes == 1 && value > 127 )
		value -= 256;
	else if ( nbytes == 2 && value > 32767 )
		value -= 65536;
	else if ( nbytes == 3 && value > 8388607 )
		value -= 16777216;
	return value;
}

int resettimbre( int timbre[], int platform )
{
	timbre[1] = 0;
	timbre[2] = 127;
	timbre[3] = 0;
	timbre[4] = 127;
	timbre[5] = 50;
	timbre[6] = 0;
	timbre[7] = 60;
	timbre[8] = -1;
	timbre[9] = 1;
	timbre[10] = 0;
	timbre[12] = 64;
	timbre[13] = 0;
	timbre[14] = 127;
	timbre[15] = 0;
	timbre[16] = 0;
	timbre[17] = 0;
	timbre[18] = 0;
	timbre[23] = 0;
	timbre[25] = 0;
	timbre[28] = 127;
	timbre[29] = 0;
	timbre[30] = 0;
	timbre[31] = 0;
	timbre[32] = 0;
	timbre[33] = 0;
	timbre[35] = 0;
	timbre[34] = 0;
	timbre[37] = 1;
	timbre[156] = 0;
	timbre[157] = 0;
	timbre[158] = 0;
	timbre[159] = 0;
	timbre[166] = 0;
	timbre[167] = 0;
	timbre[136] = 0;
	timbre[137] = 0;
	timbre[148] = 0;
	timbre[149] = 0;
	timbre[162] = 0;
	timbre[163] = 0;
	if ( !platform || platform == 11 )
	{
		timbre[128] = 0;
		timbre[130] = 1;
		timbre[132] = 22050;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[140] = SIMEX_PLAYLOC_DEFAULT;
		timbre[160] = SIMEX_EAXA_BLK;
	}
	else if ( platform == 7 )
	{
		timbre[128] = 2;
		timbre[130] = 1;
		timbre[132] = 24000;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[140] = SIMEX_PLAYLOC_DEFAULT;
		timbre[160] = SIMEX_S16L_BLK;
	}
	else if ( platform == 5 )
	{
		timbre[128] = 0;
		timbre[130] = 1;
		timbre[132] = 22050;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[140] = SIMEX_PLAYLOC_SPU;
		timbre[160] = SIMEX_VAG_BLK;
	}
	else if ( platform == 6 )
	{
		timbre[128] = 2;
		timbre[130] = 1;
		timbre[132] = 24000;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[140] = SIMEX_PLAYLOC_DSP;
		timbre[160] = SIMEX_S16B_BLK;
	}
	else if ( platform == 8 )
	{
		timbre[130] = 1;
		timbre[132] = 48000;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[160] = SIMEX_EAXA_BLK;
		timbre[140] = SIMEX_PLAYLOC_DEFAULT;
		timbre[0] = 0x5000000;
	}
	else if ( platform == 9 || platform == 12 )
	{
		timbre[128] = 1;
		timbre[130] = 1;
		timbre[132] = 44100;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[140] = SIMEX_PLAYLOC_DEFAULT;
		timbre[160] = SIMEX_EAXA_BLK;
	}
	else if ( platform == 10 || platform == 13 )
	{
		timbre[128] = 0;
		timbre[130] = 1;
		timbre[132] = 22050;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[140] = SIMEX_PLAYLOC_MAINCPU;
		timbre[160] = SIMEX_EAXA_BLK;
	}
	else if ( platform == 14 || platform == 15 )
	{
		timbre[128] = 0;
		timbre[130] = 1;
		timbre[132] = 44100;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[140] = SIMEX_PLAYLOC_DEFAULT;
		timbre[160] = SIMEX_EAXA_BLK;
	}
	else
	{
		SIMEXI_setlasterr( "Platform not supported in resettimbre." );
		return 0;
	}
	return 1;
}

int SIMEXI_copytimbre( SINSTANCE *instance, SSOUND *sound, int *timbre, __int64 envoffset, int platform, int bigendian )
{
	SENVELOPE envelope;
	int i;
	unsigned char framebytes[4];
	MPEGAUDIOHDR mpegheader = { 0 };
	__int64 savedpos;

	sound->lowvelocity = timbre[1];
	sound->highvelocity = timbre[2];
	sound->lownote = timbre[3];
	sound->highnote = timbre[4];
	sound->priority = timbre[6];
	sound->basenote = timbre[7];
	sound->Unknown1FB = timbre[8];
	sound->Unknown1FA = timbre[9];
	sound->Unknown1F9 = timbre[10];
	sound->Unknown1F0 = timbre[12];
	sound->Unknown1F1 = timbre[13];
	sound->Unknown1F2 = timbre[37];
	sound->Unknown1F3 = timbre[14];
	sound->Unknown1F5 = timbre[15];
	sound->detune = timbre[16];
	sound->Unknown1EE = timbre[17];
	sound->Unknown1F6 = timbre[28];
	sound->Unknown208 = timbre[30];
	sound->Unknown20A = timbre[31];
	sound->Unknown209 = timbre[33];
	sound->Unknown20B = timbre[35];
	sound->Unknown20C = timbre[34];
	sound->version = timbre[128];
	sound->samplerep = timbre[160];
	sound->channels = timbre[130];
	sound->quality = timbre[5];
	sound->samplerate = timbre[132];
	sound->numsamples = timbre[133];
	sound->loopstart = timbre[134];
	sound->loopend = timbre[135];
	sound->loopoffset[0] = timbre[26];
	sound->loopoffset[1] = timbre[38];
	sound->loopoffset[2] = timbre[39];
	sound->loopoffset[3] = timbre[40];
	sound->loopoffset[4] = timbre[41];
	sound->loopoffset[5] = timbre[42];
	sound->Unknown040 = timbre[136];
	sound->playloc = timbre[140] & ( SIMEX_PLAYLOC_MAINCPU | SIMEX_PLAYLOC_SPU | SIMEX_PLAYLOC_DS3DHW | SIMEX_PLAYLOC_IOPCPU |
		SIMEX_PLAYLOC_DSP | SIMEX_PLAYLOC_DS2DHW );
	if ( envoffset )
	{
		savedpos = gtell( instance->g );
		if ( !gseek( instance->g, envoffset ) )
		{
			SIMEXI_setlasterr( "Couldn't seek to envelope offset." );
			return 0;
		}
		if ( sound->Unknown1FA > SIMEX_MAXENVELOPE )
		{
			SIMEXI_setlasterr( "Envelope array to small for storage." );
			return 0;
		}
		for ( i = 0; i < sound->Unknown1FA; i++ )
		{
			if ( !gread( instance->g, &envelope, 8 ) )
			{
				SIMEXI_setlasterr( "Couldn't read envelope." );
				return 0;
			}
			sound->envelope[i].duration = bigendian ? ggetm( &envelope.duration, 4 ) : ggeti( &envelope.duration, 4 );
			sound->envelope[i].volume = bigendian ? ggetm( &envelope.volume, 4 ) : ggeti( &envelope.volume, 4 );
		}
		gseek( instance->g, savedpos );
	}
	if ( sound->samplerep == SIMEX_LAYER1 || sound->samplerep == SIMEX_LAYER2 || sound->samplerep == SIMEX_LAYER3 )
	{
		savedpos = gtell( instance->g );
		if ( sound->Unknown040 )
		{
			gseek( instance->g, sound->Unknown040 );
			gread( instance->g, framebytes, 4 );
			SIMEXI_mpegparseheader( ggetm( framebytes, 4 ), &mpegheader );
			sound->quality = mpegheader.bitrate * 1000;
		}
		else
		{
			gseek( instance->g, ( gtell( instance->g ) + 3 ) & 0x7FFFFFFC );
			for ( i = 0; i < 100000; i++ )
			{
				if ( gread( instance->g, framebytes, 4 ) == 4 )
				{
					if ( SIMEXI_mpegparseheader( ggetm( framebytes, 4 ), &mpegheader ) )
						break;
				}
				else
					break;
			}
			if ( i < 100000 )
				sound->quality = mpegheader.bitrate * 1000;
		}
		gseek( instance->g, savedpos );
	}
	if ( ( instance->fileformat == SIMEX_PS2BANK || instance->fileformat == SIMEX_PSPBANK ) && sound->samplerep == SIMEX_VAG_BLK )
	{
		if ( sound->loopend > 0 )
			sound->numsamples -= 28;
		else
			sound->numsamples -= 56;
	}
	if ( timbre[156] || timbre[157] || timbre[158] || timbre[159] || timbre[166] || timbre[167] )
	{
		sound->azimuth[0] = schancfg3d[sound->channels - 1][0] + timbre[156];
		sound->azimuth[1] = schancfg3d[sound->channels - 1][1] + timbre[157];
		sound->azimuth[2] = schancfg3d[sound->channels - 1][2] + timbre[158];
		sound->azimuth[3] = schancfg3d[sound->channels - 1][3] + timbre[159];
		sound->azimuth[4] = schancfg3d[sound->channels - 1][4] + timbre[166];
		sound->azimuth[5] = schancfg3d[sound->channels - 1][5] + timbre[167];
	}
	return 1;
}

int SIMEXI_copysample( SINSTANCE *instance, SSOUND *sound, __int64 offsets[], int fileformat )
{
	__int64 savedpos;
	int samplerep;
	int success;
	SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS] = { 0 };
	int i;

	success = 0;
	// The assignment keeps the unused parameter from being reported.
	fileformat = fileformat;
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	savedpos = gtell( instance->g );
	if ( SIMEXI_allocatetracks( sound ) < 0 )
		goto exit;
	if ( ( instance->fileformat == SIMEX_PS2BANK || instance->fileformat == SIMEX_PSPBANK ) && sound->samplerep == SIMEX_VAG_BLK )
	{
		for ( i = 0; i < sound->channels; i++ )
			offsets[i] += 16;
	}
	if ( sound->loopend > 0 )
	{
		for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
		{
			compstate[i]->loopstart = sound->loopstart;
			compstate[i]->loopend = sound->loopend;
			compstate[i]->loopoffset = sound->loopoffset[i];
		}
	}
	compstate[0]->version = sound->version;
	samplerep = sound->samplerep;
	if ( instance->fileformat == SIMEX_PCBANKINT || instance->fileformat == SIMEX_XENONBANKINT ||
		instance->fileformat == SIMEX_PS3BANKINT || instance->fileformat == SIMEX_PSPBANKINT )
		sound->samplerep = SIMEX_S16B_BLK;
	success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, sound->samplerep, 0, compstate,
		sound->sample, sound );
	sound->samplerep = samplerep;
	if ( !success )
		goto exit;
	gseek( instance->g, savedpos );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}

int readtable( GSTREAM *g, __int64 offset, SSCALINGTABLE **table )
{
	__int64 savedpos;

	if ( *table )
	{
		SIMEXI_setlasterr( "Scaling table is already allocated." );
		return 0;
	}
	savedpos = gtell( g );
	if ( !gseek( g, savedpos + offset - 4 ) )
	{
		SIMEXI_setlasterr( "Couldn't seek to scaling table." );
		return 0;
	}
	*table = (SSCALINGTABLE *)galloc( sizeof( SSCALINGTABLE ) );
	if ( !*table )
	{
		SIMEXI_setlasterr( "Couldn't allocate scaling table." );
		return 0;
	}
	if ( !gread( g, *table, sizeof( SSCALINGTABLE ) ) )
	{
		SIMEXI_setlasterr( "Couldn't read scaling table." );
		return 0;
	}
	gseek( g, savedpos );
	return 1;
}

__int64 getpatchoffset( SINSTANCE *instance, int element, int bigendian )
{
	int headerlength;
	int patchoffset;
	unsigned char rawoffset[4];
	BANKHEADER bankheader;
	int numpatches;

	gread( instance->g, &bankheader, 20 );
	numpatches = bigendian ? ggetm( &bankheader.numpatches, 2 ) : ggeti( &bankheader.numpatches, 2 );
	if ( element >= numpatches )
		return 0;
	headerlength = 20;
	if ( !gseek( instance->g, instance->startpos + headerlength + element * 4 ) )
		return 0;
	if ( !gread( instance->g, rawoffset, 4 ) )
		return 0;
	patchoffset = bigendian ? ggetm( rawoffset, 4 ) : ggeti( rawoffset, 4 );
	if ( patchoffset )
		return gtell( instance->g ) + patchoffset - 4;
	return 0;
}

int iinfopatch( SINSTANCE *instance, SINFO **info, int platform, int bigendian, __int64 offset )
{
	SIMEXFILTERPARAM filterparam;
	__int64 envelopeoffset;
	unsigned int tagvalue;
	SINFO *newsinfo;
	unsigned char tagdata[4];
	int timbre[256];
	unsigned int tagsize;
	SSOUND *cursound;
	PATCHHEADER patch;
	unsigned char tag;
	unsigned char shortsize;
	void *userdatabuf;

	newsinfo = NULL;
	cursound = NULL;
	envelopeoffset = 0;
	*info = NULL;
	timbre[0] = 0xF000000;
	timbre[36] = 0;
	if ( !gseek( instance->g, offset ) )
		return 0;
	if ( !gread( instance->g, &patch, 8 ) )
		return 0;
	if ( !( patch.version & 2 ) )
	{
		if ( !gseek( instance->g, gtell( instance->g ) - 4 ) )
			return 0;
	}
	if ( !resettimbre( timbre, platform ) )
		goto error;
	*info = (SINFO *)galloc( sizeof( SINFO ) );
	newsinfo = *info;
	if ( !newsinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
		goto error;
	}
	SIMEX_defaultsinfo( newsinfo );
	cursound = newsinfo->sound[newsinfo->numsounds - 1];
	if ( !gread( instance->g, &tag, 1 ) )
	{
		SIMEXI_setlasterr( "Couldn't read from file." );
		goto error;
	}
	while ( tag != 255 )
	{
		if ( tag == 254 )
		{
			if ( !SIMEXI_copytimbre( instance, cursound, timbre, envelopeoffset, platform, bigendian ) )
				goto error;
			SIMEXI_addssound( newsinfo, newsinfo->numsounds );
			cursound = newsinfo->sound[newsinfo->numsounds++];
			if ( !resettimbre( timbre, platform ) )
				goto error;
			if ( !gread( instance->g, &tag, 1 ) )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto error;
			}
			continue;
		}
		else if ( tag == 252 || tag == 253 )
		{
			if ( !gread( instance->g, &tag, 1 ) )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto error;
			}
			continue;
		}
		if ( !gread( instance->g, &shortsize, 1 ) )
		{
			SIMEXI_setlasterr( "Couldn't read from file." );
			goto error;
		}
		tagsize = shortsize;
		if ( tagsize == 255 )
		{
			if ( !gread( instance->g, tagdata, 4 ) )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto error;
			}
			tagsize = gettagdata( tagdata, 4 );
		}
		if ( tag == 20 )
		{
			userdatabuf = galloc( tagsize );
			if ( !userdatabuf )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory for user data." );
				return 0;
			}
			gread( instance->g, userdatabuf, tagsize );
			// SDK bug: the pointer is tested again instead of what gread returned, so a short read goes unnoticed.
			if ( !userdatabuf )
			{
				SIMEXI_setlasterr( "Couldn't read user data." );
				return 0;
			}
			filterparam.datasize = tagsize;
			filterparam.data = userdatabuf;
			SIMEX_filterssound( cursound, SIMEX_FILTER_EMBEDUSERDATA, &filterparam );
			gfree( userdatabuf );
			goto nexttag;
		}
		if ( tag == 143 )
		{
			if ( SIMEXI_readgccodebook( instance->g, cursound, bigendian, 0 ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 144 )
		{
			if ( SIMEXI_readgccodebook( instance->g, cursound, bigendian, 1 ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 145 )
		{
			if ( SIMEXI_readgccodebook( instance->g, cursound, bigendian, 2 ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 171 )
		{
			if ( SIMEXI_readgccodebook( instance->g, cursound, bigendian, 3 ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 172 )
		{
			if ( SIMEXI_readgccodebook( instance->g, cursound, bigendian, 4 ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 173 )
		{
			if ( SIMEXI_readgccodebook( instance->g, cursound, bigendian, 5 ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 152 )
		{
			if ( SIMEXI_readTsSidebandData( instance->g, cursound, 0, tagsize ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 153 )
		{
			if ( SIMEXI_readTsSidebandData( instance->g, cursound, 1, tagsize ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 154 )
		{
			if ( SIMEXI_readTsSidebandData( instance->g, cursound, 2, tagsize ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 155 )
		{
			if ( SIMEXI_readTsSidebandData( instance->g, cursound, 3, tagsize ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 164 )
		{
			if ( SIMEXI_readTsSidebandData( instance->g, cursound, 4, tagsize ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( tag == 165 )
		{
			if ( SIMEXI_readTsSidebandData( instance->g, cursound, 5, tagsize ) < 0 )
				return 0;
			goto nexttag;
		}
		if ( !tagsize )
			timbre[tag] = 0;
		else if ( tagsize <= 4 )
		{
			if ( !gread( instance->g, tagdata, tagsize ) )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto error;
			}
			tagvalue = gettagdata( tagdata, tagsize );
			if ( tag == 18 )
			{
				if ( !readtable( instance->g, tagvalue, &cursound->Unknown200 ) )
					goto error;
			}
			else if ( tag == 23 )
			{
				if ( !readtable( instance->g, tagvalue, &cursound->Unknown204 ) )
					goto error;
			}
			else if ( tag == 29 )
			{
				if ( !readtable( instance->g, tagvalue, &cursound->Unknown210 ) )
					goto error;
			}
			else if ( tag == 32 )
			{
				if ( !readtable( instance->g, tagvalue, &cursound->Unknown214 ) )
					goto error;
			}
			else if ( tag == 25 )
				envelopeoffset = tagvalue + gtell( instance->g ) - 4;
			else
				timbre[tag] = tagvalue;
		}
		else
			gseek( instance->g, gtell( instance->g ) + tagsize );
nexttag:
		if ( !gread( instance->g, &tag, 1 ) )
		{
			SIMEXI_setlasterr( "Couldn't read from file." );
			goto error;
		}
	}
	cursound = newsinfo->sound[newsinfo->numsounds - 1];
	if ( !SIMEXI_copytimbre( instance, cursound, timbre, envelopeoffset, platform, bigendian ) )
		goto error;
	newsinfo->fps = timbre[0] / 16777216.0f;
	newsinfo->defaultfps = 0;
	newsinfo->Unknown088 = timbre[36];
	return 1;
error:
	SIMEX_freesinfo( *info );
	*info = NULL;
	return 0;
}

int ireadpatch( SINSTANCE *instance, SINFO *info, int platform, int fileformat, __int64 offset )
{
	__int64 offsets[SIMEX_MAXTSCHANNELS] = { 0 };
	unsigned int tagvalue;
	unsigned char tagdata[4];
	unsigned int tagsize;
	int index;
	PATCHHEADER patch;
	unsigned char tag;
	unsigned char shortsize;

	index = 0;
	gseek( instance->g, offset );
	gread( instance->g, &patch, 8 );
	if ( !( patch.version & 2 ) )
		gseek( instance->g, gtell( instance->g ) - 4 );
	if ( !gread( instance->g, &tag, 1 ) )
	{
		SIMEXI_setlasterr( "Couldn't read from file." );
		return 0;
	}
	while ( tag != 255 )
	{
		if ( tag == 254 )
		{
			if ( !SIMEXI_copysample( instance, info->sound[index], offsets, fileformat ) )
				return 0;
			index++;
			gread( instance->g, &tag, 1 );
			continue;
		}
		else if ( tag == 252 || tag == 253 )
		{
			gread( instance->g, &tag, 1 );
			continue;
		}
		gread( instance->g, &shortsize, 1 );
		tagsize = shortsize;
		if ( tagsize == 255 )
		{
			gread( instance->g, tagdata, 4 );
			tagsize = gettagdata( tagdata, 4 );
		}
		if ( !tagsize )
		{
		}
		else if ( tagsize <= 4 )
		{
			gread( instance->g, tagdata, tagsize );
			tagvalue = gettagdata( tagdata, tagsize );
			if ( tag == 136 )
				offsets[0] = tagvalue + instance->startpos;
			else if ( tag == 137 )
				offsets[1] = tagvalue + instance->startpos;
			else if ( tag == 148 )
				offsets[2] = tagvalue + instance->startpos;
			else if ( tag == 149 )
				offsets[3] = tagvalue + instance->startpos;
			else if ( tag == 162 )
				offsets[4] = tagvalue + instance->startpos;
			else if ( tag == 163 )
				offsets[5] = tagvalue + instance->startpos;
		}
		else
			gseek( instance->g, gtell( instance->g ) + tagsize );
		gread( instance->g, &tag, 1 );
	}
	info->sound[index]->codecversion = PlatformToCodecVer( platform, info->sound[index]->version,
		info->sound[index]->samplerep );
	if ( !SIMEXI_copysample( instance, info->sound[index], offsets, fileformat ) )
		return 0;
	return 1;
}

int isbank( GSTREAM *g, int bigendian, int platform )
{
	int numpatches;
	unsigned char rawoffset[4];
	BANKHEADER bankheader;
	PATCHHEADER patch;
	int i;
	__int64 savepos;
	int patchoffset;

	i = 0;
	savepos = gtell( g );
	if ( !gread( g, &bankheader, 20 ) )
		return 0;
	if ( bigendian )
	{
		if ( ggetm( &bankheader.id, 4 ) != 'BNKb' )
			return 0;
	}
	else if ( ggetm( &bankheader.id, 4 ) != 'BNKl' )
		return 0;
	if ( bankheader.version != 4 && bankheader.version != 5 )
		return 0;
	if ( !gseek( g, savepos + 20 ) )
		return 0;
	numpatches = bigendian ? ggetm( &bankheader.numpatches, 2 ) : ggeti( &bankheader.numpatches, 2 );
	// SDK bug: i is never incremented, so a bank whose offsets are all zero is read past its table.
	while ( i < numpatches )
	{
		if ( !gread( g, rawoffset, 4 ) )
			return 0;
		patchoffset = bigendian ? ggetm( rawoffset, 4 ) : ggeti( rawoffset, 4 );
		if ( patchoffset )
		{
			if ( !gseek( g, gtell( g ) + patchoffset - 4 ) )
				return 0;
			if ( !gread( g, &patch, 8 ) )
				return 0;
			if ( ggetm( &patch.id, 2 ) == 'PT' && patch.platform == platform )
				return 100;
			return 0;
		}
	}
	return 0;
}

int OpenBank( SINSTANCE *instance, int bigendian )
{
	BANKHEADER header;
	int id;

	gread( instance->g, &header, 20 );
	instance->numelements = bigendian ? ggetm( &header.numpatches, 2 ) : ggeti( &header.numpatches, 2 );
	instance->version = header.version;
	gseek( instance->g, instance->startpos );
	id = SIMEX_id( instance->g );
	gread( instance->g, &header, sizeof( BANKHEADER ) );
	if ( id == SIMEX_PS2BANK && header.version == 5 && header.Unknown10 )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown02C = header.Unknown10 + 64;
		else
			instance->Unknown02C = ggeti( &header.Unknown10, 4 ) + 64;
	}
	if ( id == SIMEX_PS2BANK && header.Unknown0C )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown028 = header.Unknown0C + 48;
		else
			instance->Unknown028 = ggeti( &header.Unknown0C, 4 ) + 48;
	}
	else if ( id == SIMEX_GCBANK && header.Unknown0C )
	{
		if ( header.id == 'BNKb' )
			instance->Unknown030 = header.Unknown0C;
		else
			instance->Unknown030 = ggetm( &header.Unknown0C, 4 );
	}
	else if ( id == SIMEX_XBOXBANK && header.Unknown0C )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown034 = header.Unknown0C;
		else
			instance->Unknown034 = ggeti( &header.Unknown0C, 4 );
	}
	else if ( id == SIMEX_PCBANK && header.version == 4 && header.Unknown0C )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown038 = header.Unknown0C;
		else
			instance->Unknown038 = ggeti( &header.Unknown0C, 4 );
	}
	else if ( id == SIMEX_PCBANK && header.Unknown0C )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown034 = header.Unknown0C;
		else
			instance->Unknown034 = ggeti( &header.Unknown0C, 4 );
	}
	if ( header.id == 'BNKb' )
		instance->Unknown038 += header.Unknown08;
	else if ( header.id == 'BNKl' )
		instance->Unknown038 += ggeti( &header.Unknown08, 4 );
	else if ( ggetm( &header.id, 4 ) == 'BNKl' )
		instance->Unknown038 += header.Unknown08;
	else
		instance->Unknown038 += ggetm( &header.Unknown08, 4 );
	return instance->numelements;
}

int infobank( SINSTANCE *instance, SINFO **info, int element, int platform, int bigendian )
{
	int offset;

	*info = NULL;
	offset = getpatchoffset( instance, element, bigendian );
	if ( offset )
		return iinfopatch( instance, info, platform, bigendian, offset );
	return 1;
}

int readbank( SINSTANCE *instance, SINFO *info, int element, int platform, int fileformat, int bigendian )
{
	__int64 offset;

	// The assignment keeps the unused parameter from being reported.
	platform = platform;
	offset = getpatchoffset( instance, element, bigendian );
	if ( !offset )
	{
		SIMEXI_setlasterr( "Can't read empty bank element." );
		return 0;
	}
	return ireadpatch( instance, info, platform, fileformat, offset );
}

namespace Simex
{

int CloseBankCmn( SINSTANCE *instance )
{
	int result = 1;

	if ( instance )
	{
		if ( instance->env && !gfree( instance->env ) )
			result = 0;
		if ( !gfree( instance ) )
			result = 0;
	}
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

}

int SIMEXI_envaddtrack( SINSTANCE *instance, NEWENV *env, SSOUND *sound )
{
	int j;
	SIMEXFILTERPARAM param;
	int result;
	int storednumsamples;
	int offsets[SIMEX_MAXTSCHANNELS] = { 0 };
	int i;
	SCOMPSTATE *compstate[SIMEX_MAXTSCHANNELS];
	void *trackdata;
	unsigned int length;

	length = 0;
	result = 0;
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXTSCHANNELS ) < 0 )
		goto exit;
	if ( sound->samplerep == SIMEX_VAG_BLK )
		param.value = 28;
	else if ( sound->samplerep == SIMEX_XBOXADPCM )
		param.value = 64;
	else
		param.value = 0;
	if ( param.value && SIMEX_filterssound( sound, SIMEX_FILTER_ALIGNLOOP, &param ) < 0 )
		goto exit;
	if ( !SIMEX_filtertruncatesustainendsound( sound ) )
		goto exit;
	if ( sound->samplerep != SIMEX_VAG_BLK || instance->fileformat == SIMEX_XENONBANKINT ||
		instance->fileformat == SIMEX_PS3BANKINT || instance->fileformat == SIMEX_PSPBANKINT ||
		instance->fileformat == SIMEX_PCBANKINT )
		storednumsamples = sound->numsamples;
	else
		storednumsamples = SIMEX_filtercalcpsxnumframes( sound );
	for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
	{
		compstate[i]->loopstart = sound->loopstart;
		compstate[i]->loopend = sound->loopend;
	}
	length = SIMEXI_exportsamplesmem( instance, &trackdata, sound->numsamples, 0, compstate, offsets, sound );
	sound->numsamples = storednumsamples;
	for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
		sound->loopoffset[i] = compstate[i]->loopoffset;
	if ( !length )
		goto exit;
	for ( i = 0; i < env->numtracks; i++ )
	{
		if ( env->tracksize[i] == length && env->trackplayloc[i] == sound->playloc && !memcmp( trackdata, env->trackdata[i], length ) )
		{
			for ( j = 0; j < sound->channels; j++ )
			{
				if ( sound->sample[j] )
					gfree( sound->sample[j] );
			}
			sound->sample[0] = (short *)i;
			for ( j = 1; j < SIMEX_MAXTSCHANNELS; j++ )
				sound->sample[j] = NULL;
			gfree( trackdata );
			result = 1;
			goto exit;
		}
	}
	env->tracksize[env->numtracks] = length;
	env->trackdata[env->numtracks] = trackdata;
	env->trackplayloc[env->numtracks] = sound->playloc;
	for ( i = 0; i < sound->channels; i++ )
	{
		env->trackoffsets[env->numtracks][i] = offsets[i];
		if ( sound->sample[i] )
			gfree( sound->sample[i] );
	}
	sound->sample[0] = (short *)env->numtracks;
	for ( i = 1; i < SIMEX_MAXTSCHANNELS; i++ )
		sound->sample[i] = NULL;
	env->numtracks++;
	result = 1;
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return result;
}

int addtable( NEWENV *env, SSCALINGTABLE **table )
{
	int i;
	int found;
	SSCALINGTABLE *temptable;

	found = 0;
	if ( *table )
	{
		temptable = (SSCALINGTABLE *)galloc( sizeof( SSCALINGTABLE ) );
		if ( !temptable )
		{
			SIMEXI_setlasterr( "Not enough memory available to store scaling table." );
			return 0;
		}
		*temptable = **table;
		for ( i = 0; i < env->numtables; i++ )
		{
			if ( !memcmp( env->table[i], temptable, sizeof( SSCALINGTABLE ) ) )
			{
				gfree( *table );
				*table = (SSCALINGTABLE *)( i + 1 );
				gfree( temptable );
				found = 1;
				break;
			}
		}
		if ( !found )
		{
			env->table[env->numtables] = temptable;
			gfree( *table );
			*table = (SSCALINGTABLE *)( env->numtables + 1 );
			env->numtables++;
			if ( env->numtables >= 512 )
			{
				SIMEXI_setlasterr( "Out of table pointer space in addtable." );
				return 0;
			}
		}
	}
	return 1;
}

int envaddtables( NEWENV *env, SSOUND *sound )
{
	if ( !addtable( env, &sound->Unknown200 ) )
		return 0;
	if ( !addtable( env, &sound->Unknown204 ) )
		return 0;
	if ( !addtable( env, &sound->Unknown210 ) )
		return 0;
	if ( !addtable( env, &sound->Unknown214 ) )
		return 0;
	return 1;
}

int envaddenvelope( NEWENV *env, SSOUND *sound )
{
	int i;
	int found = 0;
	SENVELOPE *envelope;

	if ( sound->Unknown1FA == 1 && sound->envelope[0].duration == 0x7FFFFFFF && sound->envelope[0].volume == 127 )
	{
		sound->envelope[0].duration = 0;
		return 1;
	}
	envelope = (SENVELOPE *)galloc( sound->Unknown1FA * sizeof( SENVELOPE ) );
	if ( !envelope )
	{
		SIMEXI_setlasterr( "Not enough memory available to store envelope." );
		return 0;
	}
	memcpy( envelope, sound->envelope, sound->Unknown1FA * sizeof( SENVELOPE ) );
	for ( i = 0; i < env->numenvelopes; i++ )
	{
		if ( sound->Unknown1FA == env->envelopesize[i] &&
			!memcmp( env->envelope[i], envelope, sound->Unknown1FA * sizeof( SENVELOPE ) ) )
		{
			sound->envelope[0].duration = i + 1;
			gfree( envelope );
			return 1;
		}
	}
	env->envelope[env->numenvelopes] = envelope;
	env->envelopesize[env->numenvelopes] = sound->Unknown1FA;
	sound->envelope[0].duration = env->numenvelopes + 1;
	env->numenvelopes++;
	return 1;
}

NEWENV *envinit()
{
	int i;
	NEWENV *env;

	env = (NEWENV *)galloc( sizeof( NEWENV ) );
	if ( !env )
	{
		SIMEXI_setlasterr( "Couldn't allocate internal memory needed for bank/patch/stream writer." );
		return NULL;
	}
	env->numtables = 0;
	env->numenvelopes = 0;
	env->numtracks = 0;
	for ( i = 0; i < 512; i++ )
	{
		env->info[i] = NULL;
		env->table[i] = NULL;
	}
	for ( i = 0; i < 4096; i++ )
	{
		env->envelopesize[i] = 0;
		env->tracksize[i] = 0;
		env->envelope[i] = NULL;
		env->trackdata[i] = NULL;
	}
	return env;
}

int envfree( NEWENV *env )
{
	int i;

	for ( i = 0; i < 512; i++ )
	{
		SIMEX_freesinfo( env->info[i] );
		if ( env->table[i] )
			gfree( env->table[i] );
	}
	for ( i = 0; i < 4096; i++ )
	{
		if ( env->envelope[i] )
			gfree( env->envelope[i] );
		if ( env->trackdata[i] )
			gfree( env->trackdata[i] );
	}
	gfree( env );
	return 1;
}

int SIMEXI_envaddsinfo( SINSTANCE *instance, NEWENV *env, SINFO *info, int element )
{
	char errbuf[128];
	int i;

	if ( element < 0 || element >= 512 )
	{
		sprintf( errbuf, "SND bank valid elements are 0..%i. %i is invalid.", 512, element );
		SIMEXI_setlasterr( errbuf );
		return 0;
	}
	if ( env->info[element] )
	{
		SIMEXI_setlasterr( "An attempt to write to the same sinfo index was made." );
		return 0;
	}
	env->info[element] = (SINFO *)galloc( sizeof( SINFO ) );
	if ( !env->info[element] )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory needed for SIMEXI_envaddsinfo." );
		return 0;
	}
	if ( !SIMEX_copysinfo( env->info[element], info ) )
		return 0;
	for ( i = 0; i < env->info[element]->numsounds; i++ )
	{
		if ( !envaddtables( env, env->info[element]->sound[i] ) )
			return 0;
		if ( !envaddenvelope( env, env->info[element]->sound[i] ) )
			return 0;
		if ( !SIMEXI_envaddtrack( instance, env, env->info[element]->sound[i] ) )
			return 0;
	}
	return 1;
}

namespace Simex
{

int WOpenBankCmn( SINSTANCE **instance, GSTREAM *g )
{
	SINSTANCE *newinstance;
	int result;
	NEWENV *env;

	result = 0;
	newinstance = (SINSTANCE *)galloc( sizeof( SINSTANCE ) );
	if ( newinstance )
	{
		memset( newinstance, 0, sizeof( SINSTANCE ) );
		newinstance->g = g;
		*instance = newinstance;
		result = 1;
		env = envinit();
		if ( !env )
		{
			// SDK bug: *instance is left pointing at the freed structure.
			gfree( newinstance );
			newinstance = NULL;
			SIMEXI_setlasterr( "Couldn't allocate internal memory needed for bank writer." );
			return 0;
		}
		newinstance->env = env;
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory needed for SINSTANCE structure." );
	return result;
}

}

int SIMEXI_envordertracks( NEWENV *env )
{
	int m;
	int searchorder[7];
	unsigned int j;
	int k;
	int ret;
	int *trackbuffers;
	int *tracksizes;
	int trackindex;
	SSOUND *sound;
	int *trackoffsets;
	int i;
	int *trackplaylocs;

	trackindex = 0;
	ret = -1;
	searchorder[0] = SIMEX_PLAYLOC_MAINCPU;
	searchorder[1] = SIMEX_PLAYLOC_DEFAULT;
	searchorder[2] = SIMEX_PLAYLOC_IOPCPU;
	searchorder[3] = SIMEX_PLAYLOC_SPU;
	searchorder[4] = SIMEX_PLAYLOC_DSP;
	searchorder[5] = SIMEX_PLAYLOC_DS2DHW;
	searchorder[6] = SIMEX_PLAYLOC_DS3DHW;
	tracksizes = (int *)galloc( 4096 * sizeof( int ) );
	trackbuffers = (int *)galloc( 4096 * sizeof( int ) );
	trackoffsets = (int *)galloc( 4096 * SIMEX_MAXTSCHANNELS * sizeof( int ) );
	trackplaylocs = (int *)galloc( 4096 * sizeof( int ) );
	if ( !tracksizes || !trackbuffers || !trackoffsets || !trackplaylocs )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory internal to SIMEXI_envordertracks." );
		goto exit;
	}
	for ( j = 0; j < 7; j++ )
	{
		for ( i = 0; i < 512; i++ )
		{
			if ( env->info[i] )
			{
				for ( m = 0; m < env->info[i]->numsounds; m++ )
				{
					sound = env->info[i]->sound[m];
					if ( ( searchorder[j] & sound->playloc ) || sound->playloc == searchorder[j] )
					{
						for ( k = 0; k < env->numtracks; k++ )
						{
							if ( (int)env->trackdata[(int)sound->sample[0]] == trackbuffers[k] )
							{
								sound->sample[0] = (short *)k;
								break;
							}
						}
						if ( k == env->numtracks )
						{
							tracksizes[trackindex] = env->tracksize[(int)sound->sample[0]];
							trackbuffers[trackindex] = (int)env->trackdata[(int)sound->sample[0]];
							trackplaylocs[trackindex] = env->trackplayloc[(int)sound->sample[0]];
							for ( k = 0; k < SIMEX_MAXTSCHANNELS; k++ )
								trackoffsets[trackindex * SIMEX_MAXTSCHANNELS + k] = env->trackoffsets[(int)sound->sample[0]][k];
							sound->sample[0] = (short *)trackindex;
							trackindex++;
						}
					}
				}
			}
		}
	}
	for ( i = 0; i < env->numtracks; i++ )
	{
		env->tracksize[i] = tracksizes[i];
		env->trackdata[i] = (void *)trackbuffers[i];
		env->trackplayloc[i] = trackplaylocs[i];
		for ( k = 0; k < SIMEX_MAXTSCHANNELS; k++ )
			env->trackoffsets[i][k] = trackoffsets[i * SIMEX_MAXTSCHANNELS + k];
	}
	ret = 0;
exit:
	if ( tracksizes )
		gfree( tracksizes );
	if ( trackbuffers )
		gfree( trackbuffers );
	if ( trackoffsets )
		gfree( trackoffsets );
	if ( trackplaylocs )
		gfree( trackplaylocs );
	return ret;
}

int wclosebank( SINSTANCE *instance, int bigendian, int platform )
{
	int filler = 0;
	int padding[4] = { 0 };
	int maxPatch = -1;
	int sampleDataPosition = 0;
	int totalRAMSize;
	int endOfData = 0;
	__int64 sampleOffset;
	int i;
	int *pPatchOffsets = NULL;
	__int64 patchStart;
	int *scalingOffsets = NULL;
	int *samplePositions = NULL;
	int *envPositions = NULL;
	int iopMemory;
	int ret;
	SENVELOPE volEnv;
	NEWENV *environment;
	__int64 offset;
	GSTREAM *pOut;
	BANKHEADER bankhdr;
	PATCHHEADER patchHead;
	int headeralign;
	int samplealign;
	int pass;
	int sndnum;
	int slot;
	SSOUND *currentSound;
	int ok;

	sampleOffset = 0;
	totalRAMSize = 0;
	iopMemory = 0;
	ret = 0;
	environment = instance->env;
	pOut = instance->g;
	samplePositions = (int *)galloc( 4096 * sizeof( int ) );
	envPositions = (int *)galloc( 4096 * sizeof( int ) );
	pPatchOffsets = (int *)galloc( 512 * sizeof( int ) );
	scalingOffsets = (int *)galloc( 512 * sizeof( int ) );
	if ( !samplePositions || !pPatchOffsets || !scalingOffsets || !envPositions )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory internal to wclosebank." );
		goto exit;
	}
	if ( platform == 6 )
	{
		headeralign = 32;
		samplealign = 32;
	}
	else
	{
		headeralign = 16;
		samplealign = 16;
	}
	if ( ( platform == 5 || platform == 6 || platform == 7 ) && SIMEXI_envordertracks( environment ) < 0 )
		goto exit;
	for ( i = 0; i < 512; i++ )
	{
		if ( environment->info[i] )
			maxPatch = i;
		pPatchOffsets[i] = 0;
	}
	if ( maxPatch < 0 )
	{
		SIMEXI_setlasterr( "No patches in bank to write." );
		goto exit;
	}
	if ( bigendian )
		gputm( &bankhdr.id, 'BNKb', 4 );
	else
		gputm( &bankhdr.id, 'BNKl', 4 );
	bigendian ? gputm( &bankhdr.numpatches, maxPatch + 1, 2 ) : gputi( &bankhdr.numpatches, maxPatch + 1, 2 );
	bankhdr.version = 5;
	bankhdr.Unknown05 = 0;
	for ( i = 0; i <= maxPatch; i++ )
		bankhdr.patchoffset[i] = 0;
	if ( gwrite( pOut, &bankhdr, maxPatch * 4 + 24 ) != maxPatch * 4 + 24 )
	{
		SIMEXI_setlasterr( "File error writing to bank." );
		goto exit;
	}
	for ( i = 0; i < environment->numtracks; i++ )
	{
		samplePositions[i] = (int)sampleOffset;
		sampleOffset += environment->tracksize[i];
		offset = sampleOffset % samplealign;
		if ( offset )
			sampleOffset += samplealign - offset;
	}
	patchStart = gtell( pOut );
	for ( pass = 0; pass < 2; pass++ )
	{
		gseek( pOut, patchStart );
		for ( i = 0; i <= maxPatch; i++ )
		{
			if ( environment->info[i] )
			{
				offset = gtell( pOut ) % 4;
				if ( offset && gwrite( pOut, &filler, (int)( 4 - offset ) ) != 4 - offset )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				pPatchOffsets[i] = (int)gtell( pOut );
				gputm( &patchHead.id, 'PT', 2 );
				patchHead.platform = platform;
				patchHead.version = 0;
				if ( gwrite( pOut, &patchHead, 4 ) != 4 )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				puttagmv( pOut, 36, 0, environment->info[i]->Unknown088 );
				for ( sndnum = 0; sndnum < environment->info[i]->numsounds; sndnum++ )
				{
					currentSound = environment->info[i]->sound[sndnum];
					for ( slot = 0; slot < SIMEX_MAXUSERDATA; slot++ )
					{
						if ( currentSound->userdata[slot] )
						{
							SIMEXI_aligntag( pOut, currentSound->userdatasize[slot], 4 );
							puttagdata( pOut, 20, currentSound->userdata[slot], currentSound->userdatasize[slot] );
						}
					}
					puttagmv( pOut, 1, 0, currentSound->lowvelocity );
					puttagmv( pOut, 2, 127, currentSound->highvelocity );
					puttagmv( pOut, 3, 0, currentSound->lownote );
					puttagmv( pOut, 4, 127, currentSound->highnote );
					puttagmv( pOut, 5, 50, currentSound->quality );
					puttagmv( pOut, 6, 0, currentSound->priority );
					puttagmv( pOut, 7, 60, currentSound->basenote );
					puttagmv( pOut, 8, -1, currentSound->Unknown1FB );
					puttagmv( pOut, 9, 1, currentSound->Unknown1FA );
					puttagmv( pOut, 28, 127, currentSound->Unknown1F6 );
					puttagmv( pOut, 10, 0, currentSound->Unknown1F9 );
					puttagmv( pOut, 12, 64, currentSound->Unknown1F0 );
					puttagmv( pOut, 13, 0, currentSound->Unknown1F1 );
					puttagmv( pOut, 37, 1, currentSound->Unknown1F2 );
					puttagmv( pOut, 14, 127, currentSound->Unknown1F3 );
					puttagmv( pOut, 15, 0, currentSound->Unknown1F5 );
					puttagmv( pOut, 16, 0, currentSound->detune );
					puttagmv( pOut, 17, 0, currentSound->Unknown1EE );
					puttagmv( pOut, 26, -1, currentSound->loopoffset[0] );
					puttagmv( pOut, 38, -1, currentSound->loopoffset[1] );
					puttagmv( pOut, 39, -1, currentSound->loopoffset[2] );
					puttagmv( pOut, 40, -1, currentSound->loopoffset[3] );
					puttagmv( pOut, 41, -1, currentSound->loopoffset[4] );
					puttagmv( pOut, 42, -1, currentSound->loopoffset[5] );
					if ( currentSound->Unknown200 )
					{
						if ( !pass )
							puttagm( pOut, 18, 0, (int)currentSound->Unknown200, 4 );
						else
						{
							puttagm( pOut, 18, 0, scalingOffsets[(int)currentSound->Unknown200 - 1] - ( (int)gtell( pOut ) + 2 ), 4 );
							currentSound->Unknown200 = NULL;
						}
					}
					if ( currentSound->Unknown204 )
					{
						if ( !pass )
							puttagm( pOut, 23, 0, (int)currentSound->Unknown204, 4 );
						else
						{
							puttagm( pOut, 23, 0, scalingOffsets[(int)currentSound->Unknown204 - 1] - ( (int)gtell( pOut ) + 2 ), 4 );
							currentSound->Unknown204 = NULL;
						}
					}
					if ( currentSound->envelope[0].duration )
					{
						if ( !pass )
							puttagm( pOut, 25, 0, currentSound->envelope[0].duration, 4 );
						else
							puttagm( pOut, 25, 0, envPositions[currentSound->envelope[0].duration - 1] - ( (int)gtell( pOut ) + 2 ), 4 );
					}
					if ( currentSound->Unknown210 )
					{
						if ( !pass )
							puttagm( pOut, 29, 0, (int)currentSound->Unknown210, 4 );
						else
						{
							puttagm( pOut, 29, 0, scalingOffsets[(int)currentSound->Unknown210 - 1] - ( (int)gtell( pOut ) + 2 ), 4 );
							currentSound->Unknown210 = NULL;
						}
					}
					puttagmv( pOut, 30, 0, currentSound->Unknown208 );
					puttagmv( pOut, 31, 0, currentSound->Unknown20A );
					if ( currentSound->Unknown214 )
					{
						if ( !pass )
							puttagm( pOut, 32, 0, (int)currentSound->Unknown214, 4 );
						else
						{
							puttagm( pOut, 32, 0, scalingOffsets[(int)currentSound->Unknown214 - 1] - ( (int)gtell( pOut ) + 2 ), 4 );
							currentSound->Unknown214 = NULL;
						}
					}
					puttagmv( pOut, 33, 0, currentSound->Unknown209 );
					puttagmv( pOut, 34, 0, currentSound->Unknown20C );
					puttagmv( pOut, 35, 0, currentSound->Unknown20B );
					putmarker( pOut, 253 );
					if ( !platform )
						ok = Simex::writepctimbre( pOut, environment, i, sndnum, pass, samplePositions, sampleDataPosition );
					else if ( platform == 7 )
						ok = Simex::writexboxtimbre( pOut, environment, i, sndnum, pass, samplePositions, sampleDataPosition );
					else if ( platform == 5 )
						ok = Simex::writeps2timbre( pOut, environment, i, sndnum, pass, samplePositions, sampleDataPosition );
					else if ( platform == 6 )
						ok = Simex::writegctimbre( pOut, environment, i, sndnum, pass, samplePositions, sampleDataPosition );
					else if ( platform == 9 )
						ok = Simex::writexenontimbre( pOut, environment, i, sndnum, pass, samplePositions, sampleDataPosition );
					else if ( platform == 10 )
						ok = Simex::writepsptimbre( pOut, environment, i, sndnum, pass, samplePositions, sampleDataPosition );
					else if ( platform == 14 )
						ok = Simex::WritePs3Timbre( pOut, environment, i, sndnum, pass, samplePositions, sampleDataPosition );
					else
					{
						SIMEXI_setlasterr( "Unsupported bank platform in wclosebank." );
						ok = 0;
					}
					if ( !ok )
						goto exit;
					if ( sndnum + 1 == environment->info[i]->numsounds )
						putmarker( pOut, 255 );
					else
						putmarker( pOut, 254 );
				}
			}
		}
		if ( !pass )
		{
			for ( i = 0; i < environment->numtables; i++ )
			{
				scalingOffsets[i] = (int)gtell( pOut );
				if ( gwrite( pOut, environment->table[i], sizeof( SSCALINGTABLE ) ) != sizeof( SSCALINGTABLE ) )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
			}
			for ( i = 0; i < environment->numenvelopes; i++ )
			{
				offset = gtell( pOut ) % 4;
				if ( offset && gwrite( pOut, &filler, (int)( 4 - offset ) ) != 4 - offset )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				envPositions[i] = (int)gtell( pOut );
				for ( sndnum = 0; sndnum < environment->envelopesize[i]; sndnum++ )
				{
					bigendian ? gputm( &volEnv.duration, environment->envelope[i][sndnum].duration, 4 ) : gputi( &volEnv.duration, environment->envelope[i][sndnum].duration, 4 );
					bigendian ? gputm( &volEnv.volume, environment->envelope[i][sndnum].volume, 4 ) : gputi( &volEnv.volume, environment->envelope[i][sndnum].volume, 4 );
					if ( gwrite( pOut, &volEnv, 8 ) != 8 )
					{
						SIMEXI_setlasterr( "File error writing to bank." );
						goto exit;
					}
				}
			}
			offset = gtell( pOut ) % headeralign;
			// SDK bug: padding holds 16 bytes, but GameCube banks align to 32, so up to 15 bytes past it are written.
			if ( offset && gwrite( pOut, padding, (int)( headeralign - offset ) ) != headeralign - offset )
			{
				SIMEXI_setlasterr( "File error writing to bank." );
				goto exit;
			}
			sampleDataPosition = (int)gtell( pOut );
			for ( i = 0; i < environment->numtracks; i++ )
			{
				if ( gwrite( pOut, environment->trackdata[i], environment->tracksize[i] ) != environment->tracksize[i] )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				offset = gtell( pOut ) % samplealign;
				if ( offset && gwrite( pOut, &filler, (int)( samplealign - offset ) ) != samplealign - offset )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				if ( environment->trackplayloc[i] & SIMEX_PLAYLOC_MAINCPU || !environment->trackplayloc[i] )
					totalRAMSize = (int)( gtell( pOut ) - sampleDataPosition );
				if ( platform == 5 && environment->trackplayloc[i] & SIMEX_PLAYLOC_IOPCPU )
					iopMemory = (int)( gtell( pOut ) - ( sampleDataPosition + totalRAMSize ) );
			}
			endOfData = (int)gtell( pOut );
			bigendian ? gputm( &bankhdr.Unknown08, sampleDataPosition + totalRAMSize, 4 ) : gputi( &bankhdr.Unknown08, sampleDataPosition + totalRAMSize, 4 );
			bigendian ? gputm( &bankhdr.Unknown10, iopMemory, 4 ) : gputi( &bankhdr.Unknown10, iopMemory, 4 );
			bigendian ? gputm( &bankhdr.Unknown0C, endOfData - ( sampleDataPosition + totalRAMSize + iopMemory ), 4 ) : gputi( &bankhdr.Unknown0C, endOfData - ( sampleDataPosition + totalRAMSize + iopMemory ), 4 );
			for ( i = 0; i <= maxPatch; i++ )
			{
				if ( pPatchOffsets[i] )
					bigendian ? gputm( &bankhdr.patchoffset[i], pPatchOffsets[i] - ( i * 4 + 20 ), 4 ) : gputi( &bankhdr.patchoffset[i], pPatchOffsets[i] - ( i * 4 + 20 ), 4 );
			}
			gseek( pOut, 0 );
			if ( gwrite( pOut, &bankhdr, maxPatch * 4 + 24 ) != maxPatch * 4 + 24 )
			{
				SIMEXI_setlasterr( "File error writing to bank." );
				goto exit;
			}
		}
	}
	ret = 1;
exit:
	if ( environment )
		envfree( environment );
	if ( instance )
		gfree( instance );
	if ( samplePositions )
		gfree( samplePositions );
	if ( pPatchOffsets )
		gfree( pPatchOffsets );
	if ( scalingOffsets )
		gfree( scalingOffsets );
	if ( envPositions )
		gfree( envPositions );
	return ret;
}
