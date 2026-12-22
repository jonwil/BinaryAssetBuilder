#include <stdio.h>
#include <string.h>

#include "simexi.h"

int SIMEXI_readgccodebook( Simex::FileHandle *g, SSOUND *sound, int bigendian, int channel )
{
	short *coefs;
	int i;

	coefs = (short *)Simex::Allocator::Alloc( 33 );
	if ( !coefs )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for code book data." );
		return -1;
	}
	Simex::FileHandle::Read( g, coefs, 33 );
	// SDK bug: the pointer is tested again instead of what Simex::FileHandle::Read returned, so a short read goes unnoticed.
	if ( !coefs )
	{
		SIMEXI_setlasterr( "Couldn't read code book data." );
		return -1;
	}
	for ( i = 0; i < 16; i++ )
	{
		if ( bigendian )
			coefs[i] = Simex::FileHandle::GetM( &coefs[i], 2 );
		else
			coefs[i] = Simex::FileHandle::GetI( &coefs[i], 2 );
	}
	sound->codebook[channel] = coefs;
	sound->codebooksize[channel] = 33;
	return 0;
}

int SIMEXI_readTsSidebandData( Simex::FileHandle *g, SSOUND *sound, int channel, int size )
{
	void *data;

	data = Simex::Allocator::Alloc( size );
	if ( !data )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for ts sideband data." );
		return -1;
	}
	Simex::FileHandle::Read( g, data, size );
	// SDK bug: the pointer is tested again instead of what Simex::FileHandle::Read returned, so a short read goes unnoticed.
	if ( !data )
	{
		SIMEXI_setlasterr( "Couldn't read ts sideband data." );
		return -1;
	}
	sound->tsdata[channel] = data;
	sound->tssize = size;
	return 0;
}

void SIMEXI_aligntag( Simex::FileHandle *g, int size, int alignment )
{
	int tagsize = 2;
	unsigned char pad = 252;
	int target;

	if ( size >= 255 )
		tagsize += 4;
	target = alignment - tagsize % alignment;
	while ( Simex::FileHandle::Tell( g ) % alignment != target )
		Simex::FileHandle::Write( g, &pad, 1 );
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
	else if ( platform == 16 || platform == 17 )
	{
		timbre[128] = 0;
		timbre[130] = 1;
		timbre[132] = 44100;
		timbre[133] = 0;
		timbre[134] = -1;
		timbre[135] = -1;
		timbre[140] = SIMEX_PLAYLOC_DEFAULT;
		timbre[160] = SIMEX_GCADPCM;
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
	sound->Unknown1F3 = timbre[8];
	sound->Unknown1F2 = timbre[9];
	sound->Unknown1F1 = timbre[10];
	sound->Unknown1E8 = timbre[12];
	sound->Unknown1E9 = timbre[13];
	sound->Unknown1EA = timbre[37];
	sound->Unknown1EB = timbre[14];
	sound->Unknown1ED = timbre[15];
	sound->detune = timbre[16];
	sound->Unknown1E6 = timbre[17];
	sound->Unknown1EE = timbre[28];
	sound->Unknown200 = timbre[30];
	sound->Unknown202 = timbre[31];
	sound->Unknown201 = timbre[33];
	sound->Unknown203 = timbre[35];
	sound->Unknown204 = timbre[34];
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
		savedpos = Simex::FileHandle::Tell( instance->g );
		if ( !Simex::FileHandle::Seek( instance->g, envoffset ) )
		{
			SIMEXI_setlasterr( "Couldn't seek to envelope offset." );
			return 0;
		}
		if ( sound->Unknown1F2 > SIMEX_MAXENVELOPE )
		{
			SIMEXI_setlasterr( "Envelope array to small for storage." );
			return 0;
		}
		for ( i = 0; i < sound->Unknown1F2; i++ )
		{
			if ( !Simex::FileHandle::Read( instance->g, &envelope, 8 ) )
			{
				SIMEXI_setlasterr( "Couldn't read envelope." );
				return 0;
			}
			sound->envelope[i].duration = bigendian ? Simex::FileHandle::GetM( &envelope.duration, 4 ) : Simex::FileHandle::GetI( &envelope.duration, 4 );
			sound->envelope[i].volume = bigendian ? Simex::FileHandle::GetM( &envelope.volume, 4 ) : Simex::FileHandle::GetI( &envelope.volume, 4 );
		}
		Simex::FileHandle::Seek( instance->g, savedpos );
	}
	if ( sound->samplerep == SIMEX_LAYER1 || sound->samplerep == SIMEX_LAYER2 || sound->samplerep == SIMEX_LAYER3 )
	{
		savedpos = Simex::FileHandle::Tell( instance->g );
		if ( sound->Unknown040 )
		{
			Simex::FileHandle::Seek( instance->g, sound->Unknown040 );
			Simex::FileHandle::Read( instance->g, framebytes, 4 );
			SIMEXI_mpegparseheader( Simex::FileHandle::GetM( framebytes, 4 ), &mpegheader );
			sound->quality = mpegheader.bitrate * 1000;
		}
		else
		{
			Simex::FileHandle::Seek( instance->g, ( Simex::FileHandle::Tell( instance->g ) + 3 ) & 0x7FFFFFFC );
			for ( i = 0; i < 100000; i++ )
			{
				if ( Simex::FileHandle::Read( instance->g, framebytes, 4 ) == 4 )
				{
					if ( SIMEXI_mpegparseheader( Simex::FileHandle::GetM( framebytes, 4 ), &mpegheader ) )
						break;
				}
				else
					break;
			}
			if ( i < 100000 )
				sound->quality = mpegheader.bitrate * 1000;
		}
		Simex::FileHandle::Seek( instance->g, savedpos );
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
	savedpos = Simex::FileHandle::Tell( instance->g );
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
		instance->fileformat == SIMEX_PS3BANKINT || instance->fileformat == SIMEX_WIIBANKINT ||
		instance->fileformat == SIMEX_PSPBANKINT )
		sound->samplerep = SIMEX_S16B_BLK;
	success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, sound->samplerep, 0, compstate,
		sound->sample, sound );
	sound->samplerep = samplerep;
	if ( !success )
		goto exit;
	Simex::FileHandle::Seek( instance->g, savedpos );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXTSCHANNELS );
	return success;
}

int readtable( Simex::FileHandle *g, __int64 offset, SSCALINGTABLE **table )
{
	__int64 savedpos;

	if ( *table )
	{
		SIMEXI_setlasterr( "Scaling table is already allocated." );
		return 0;
	}
	savedpos = Simex::FileHandle::Tell( g );
	if ( !Simex::FileHandle::Seek( g, savedpos + offset - 4 ) )
	{
		SIMEXI_setlasterr( "Couldn't seek to scaling table." );
		return 0;
	}
	*table = (SSCALINGTABLE *)Simex::Allocator::Alloc( sizeof( SSCALINGTABLE ) );
	if ( !*table )
	{
		SIMEXI_setlasterr( "Couldn't allocate scaling table." );
		return 0;
	}
	if ( !Simex::FileHandle::Read( g, *table, sizeof( SSCALINGTABLE ) ) )
	{
		SIMEXI_setlasterr( "Couldn't read scaling table." );
		return 0;
	}
	Simex::FileHandle::Seek( g, savedpos );
	return 1;
}

__int64 getpatchoffset( SINSTANCE *instance, int element, int bigendian )
{
	int headerlength;
	int patchoffset;
	unsigned char rawoffset[4];
	BANKHEADER bankheader;
	int numpatches;

	Simex::FileHandle::Read( instance->g, &bankheader, 20 );
	numpatches = bigendian ? Simex::FileHandle::GetM( &bankheader.numpatches, 2 ) : Simex::FileHandle::GetI( &bankheader.numpatches, 2 );
	if ( element >= numpatches )
		return 0;
	headerlength = 20;
	if ( !Simex::FileHandle::Seek( instance->g, instance->startpos + headerlength + element * 4 ) )
		return 0;
	if ( !Simex::FileHandle::Read( instance->g, rawoffset, 4 ) )
		return 0;
	patchoffset = bigendian ? Simex::FileHandle::GetM( rawoffset, 4 ) : Simex::FileHandle::GetI( rawoffset, 4 );
	if ( patchoffset )
		return Simex::FileHandle::Tell( instance->g ) + patchoffset - 4;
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
	if ( !Simex::FileHandle::Seek( instance->g, offset ) )
		return 0;
	if ( !Simex::FileHandle::Read( instance->g, &patch, 8 ) )
		return 0;
	if ( !( patch.version & 2 ) )
	{
		if ( !Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) - 4 ) )
			return 0;
	}
	if ( !resettimbre( timbre, platform ) )
		goto error;
	*info = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
	newsinfo = *info;
	if ( !newsinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
		goto error;
	}
	SIMEX_defaultsinfo( newsinfo );
	cursound = newsinfo->sound[newsinfo->numsounds - 1];
	if ( !Simex::FileHandle::Read( instance->g, &tag, 1 ) )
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
			if ( !Simex::FileHandle::Read( instance->g, &tag, 1 ) )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto error;
			}
			continue;
		}
		else if ( tag == 252 || tag == 253 )
		{
			if ( !Simex::FileHandle::Read( instance->g, &tag, 1 ) )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto error;
			}
			continue;
		}
		if ( !Simex::FileHandle::Read( instance->g, &shortsize, 1 ) )
		{
			SIMEXI_setlasterr( "Couldn't read from file." );
			goto error;
		}
		tagsize = shortsize;
		if ( tagsize == 255 )
		{
			if ( !Simex::FileHandle::Read( instance->g, tagdata, 4 ) )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto error;
			}
			tagsize = gettagdata( tagdata, 4 );
		}
		if ( tag == 20 )
		{
			userdatabuf = Simex::Allocator::Alloc( tagsize );
			if ( !userdatabuf )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory for user data." );
				return 0;
			}
			Simex::FileHandle::Read( instance->g, userdatabuf, tagsize );
			// SDK bug: the pointer is tested again instead of what Simex::FileHandle::Read returned, so a short read goes unnoticed.
			if ( !userdatabuf )
			{
				SIMEXI_setlasterr( "Couldn't read user data." );
				return 0;
			}
			filterparam.datasize = tagsize;
			filterparam.data = userdatabuf;
			SIMEX_filterssound( cursound, SIMEX_FILTER_EMBEDUSERDATA, &filterparam );
			Simex::Allocator::Free( userdatabuf );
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
			if ( !Simex::FileHandle::Read( instance->g, tagdata, tagsize ) )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto error;
			}
			tagvalue = gettagdata( tagdata, tagsize );
			if ( tag == 18 )
			{
				if ( !readtable( instance->g, tagvalue, &cursound->Unknown1F8 ) )
					goto error;
			}
			else if ( tag == 23 )
			{
				if ( !readtable( instance->g, tagvalue, &cursound->Unknown1FC ) )
					goto error;
			}
			else if ( tag == 29 )
			{
				if ( !readtable( instance->g, tagvalue, &cursound->Unknown208 ) )
					goto error;
			}
			else if ( tag == 32 )
			{
				if ( !readtable( instance->g, tagvalue, &cursound->Unknown20C ) )
					goto error;
			}
			else if ( tag == 25 )
				envelopeoffset = tagvalue + Simex::FileHandle::Tell( instance->g ) - 4;
			else
				timbre[tag] = tagvalue;
		}
		else
			Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) + tagsize );
nexttag:
		if ( !Simex::FileHandle::Read( instance->g, &tag, 1 ) )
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
	newsinfo->Unknown084 = timbre[36];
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
	Simex::FileHandle::Seek( instance->g, offset );
	Simex::FileHandle::Read( instance->g, &patch, 8 );
	if ( !( patch.version & 2 ) )
		Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) - 4 );
	if ( !Simex::FileHandle::Read( instance->g, &tag, 1 ) )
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
			Simex::FileHandle::Read( instance->g, &tag, 1 );
			continue;
		}
		else if ( tag == 252 || tag == 253 )
		{
			Simex::FileHandle::Read( instance->g, &tag, 1 );
			continue;
		}
		Simex::FileHandle::Read( instance->g, &shortsize, 1 );
		tagsize = shortsize;
		if ( tagsize == 255 )
		{
			Simex::FileHandle::Read( instance->g, tagdata, 4 );
			tagsize = gettagdata( tagdata, 4 );
		}
		if ( !tagsize )
		{
		}
		else if ( tagsize <= 4 )
		{
			Simex::FileHandle::Read( instance->g, tagdata, tagsize );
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
			Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) + tagsize );
		Simex::FileHandle::Read( instance->g, &tag, 1 );
	}
	info->sound[index]->codecversion = PlatformToCodecVer( platform, info->sound[index]->version,
		info->sound[index]->samplerep );
	if ( !SIMEXI_copysample( instance, info->sound[index], offsets, fileformat ) )
		return 0;
	return 1;
}

int isbank( Simex::FileHandle *g, int bigendian, int platform )
{
	int numpatches;
	unsigned char rawoffset[4];
	BANKHEADER bankheader;
	PATCHHEADER patch;
	int i;
	__int64 savepos;
	int patchoffset;

	if ( !g )
		return 0;
	i = 0;
	savepos = Simex::FileHandle::Tell( g );
	if ( !Simex::FileHandle::Read( g, &bankheader, 20 ) )
		return 0;
	if ( bigendian )
	{
		if ( Simex::FileHandle::GetM( &bankheader.id, 4 ) != 'BNKb' )
			return 0;
	}
	else if ( Simex::FileHandle::GetM( &bankheader.id, 4 ) != 'BNKl' )
		return 0;
	if ( bankheader.version != 4 && bankheader.version != 5 )
		return 0;
	if ( !Simex::FileHandle::Seek( g, savepos + 20 ) )
		return 0;
	numpatches = bigendian ? Simex::FileHandle::GetM( &bankheader.numpatches, 2 ) : Simex::FileHandle::GetI( &bankheader.numpatches, 2 );
	// SDK bug: i is never incremented, so a bank whose offsets are all zero is read past its table.
	while ( i < numpatches )
	{
		if ( !Simex::FileHandle::Read( g, rawoffset, 4 ) )
			return 0;
		patchoffset = bigendian ? Simex::FileHandle::GetM( rawoffset, 4 ) : Simex::FileHandle::GetI( rawoffset, 4 );
		if ( patchoffset )
		{
			if ( !Simex::FileHandle::Seek( g, Simex::FileHandle::Tell( g ) + patchoffset - 4 ) )
				return 0;
			if ( !Simex::FileHandle::Read( g, &patch, 8 ) )
				return 0;
			if ( Simex::FileHandle::GetM( &patch.id, 2 ) == 'PT' && patch.platform == platform )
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

	Simex::FileHandle::Read( instance->g, &header, 20 );
	instance->numelements = bigendian ? Simex::FileHandle::GetM( &header.numpatches, 2 ) : Simex::FileHandle::GetI( &header.numpatches, 2 );
	instance->version = header.version;
	id = SIMEX_id( instance->filename, instance->startpos );
	Simex::FileHandle::Read( instance->g, &header, sizeof( BANKHEADER ) );
	if ( id == SIMEX_PS2BANK && header.version == 5 && header.Unknown10 )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown428 = header.Unknown10 + 64;
		else
			instance->Unknown428 = Simex::FileHandle::GetI( &header.Unknown10, 4 ) + 64;
	}
	if ( id == SIMEX_PS2BANK && header.Unknown0C )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown424 = header.Unknown0C + 48;
		else
			instance->Unknown424 = Simex::FileHandle::GetI( &header.Unknown0C, 4 ) + 48;
	}
	else if ( id == SIMEX_GCBANK && header.Unknown0C )
	{
		if ( header.id == 'BNKb' )
			instance->Unknown42C = header.Unknown0C;
		else
			instance->Unknown42C = Simex::FileHandle::GetM( &header.Unknown0C, 4 );
	}
	else if ( id == SIMEX_XBOXBANK && header.Unknown0C )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown430 = header.Unknown0C;
		else
			instance->Unknown430 = Simex::FileHandle::GetI( &header.Unknown0C, 4 );
	}
	else if ( id == SIMEX_PCBANK && header.version == 4 && header.Unknown0C )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown434 = header.Unknown0C;
		else
			instance->Unknown434 = Simex::FileHandle::GetI( &header.Unknown0C, 4 );
	}
	else if ( id == SIMEX_PCBANK && header.Unknown0C )
	{
		if ( header.id != 'BNKl' )
			instance->Unknown430 = header.Unknown0C;
		else
			instance->Unknown430 = Simex::FileHandle::GetI( &header.Unknown0C, 4 );
	}
	if ( header.id == 'BNKb' )
		instance->Unknown434 += header.Unknown08;
	else if ( header.id == 'BNKl' )
		instance->Unknown434 += Simex::FileHandle::GetI( &header.Unknown08, 4 );
	else if ( Simex::FileHandle::GetM( &header.id, 4 ) == 'BNKl' )
		instance->Unknown434 += header.Unknown08;
	else
		instance->Unknown434 += Simex::FileHandle::GetM( &header.Unknown08, 4 );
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
		if ( instance->env && !Simex::Allocator::Free( instance->env ) )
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
		instance->fileformat == SIMEX_PS3BANKINT || instance->fileformat == SIMEX_WIIBANKINT ||
		instance->fileformat == SIMEX_PSPBANKINT ||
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
					Simex::Allocator::Free( sound->sample[j] );
			}
			sound->sample[0] = (short *)i;
			for ( j = 1; j < SIMEX_MAXTSCHANNELS; j++ )
				sound->sample[j] = NULL;
			Simex::Allocator::Free( trackdata );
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
			Simex::Allocator::Free( sound->sample[i] );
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
		temptable = (SSCALINGTABLE *)Simex::Allocator::Alloc( sizeof( SSCALINGTABLE ) );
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
				Simex::Allocator::Free( *table );
				*table = (SSCALINGTABLE *)( i + 1 );
				Simex::Allocator::Free( temptable );
				found = 1;
				break;
			}
		}
		if ( !found )
		{
			env->table[env->numtables] = temptable;
			Simex::Allocator::Free( *table );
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
	if ( !addtable( env, &sound->Unknown1F8 ) )
		return 0;
	if ( !addtable( env, &sound->Unknown1FC ) )
		return 0;
	if ( !addtable( env, &sound->Unknown208 ) )
		return 0;
	if ( !addtable( env, &sound->Unknown20C ) )
		return 0;
	return 1;
}

int envaddenvelope( NEWENV *env, SSOUND *sound )
{
	int i;
	int found = 0;
	SENVELOPE *envelope;

	if ( sound->Unknown1F2 == 1 && sound->envelope[0].duration == 0x7FFFFFFF && sound->envelope[0].volume == 127 )
	{
		sound->envelope[0].duration = 0;
		return 1;
	}
	envelope = (SENVELOPE *)Simex::Allocator::Alloc( sound->Unknown1F2 * sizeof( SENVELOPE ) );
	if ( !envelope )
	{
		SIMEXI_setlasterr( "Not enough memory available to store envelope." );
		return 0;
	}
	memcpy( envelope, sound->envelope, sound->Unknown1F2 * sizeof( SENVELOPE ) );
	for ( i = 0; i < env->numenvelopes; i++ )
	{
		if ( sound->Unknown1F2 == env->envelopesize[i] &&
			!memcmp( env->envelope[i], envelope, sound->Unknown1F2 * sizeof( SENVELOPE ) ) )
		{
			sound->envelope[0].duration = i + 1;
			Simex::Allocator::Free( envelope );
			return 1;
		}
	}
	env->envelope[env->numenvelopes] = envelope;
	env->envelopesize[env->numenvelopes] = sound->Unknown1F2;
	sound->envelope[0].duration = env->numenvelopes + 1;
	env->numenvelopes++;
	return 1;
}

NEWENV *envinit()
{
	int i;
	NEWENV *env;

	env = (NEWENV *)Simex::Allocator::Alloc( sizeof( NEWENV ) );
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
			Simex::Allocator::Free( env->table[i] );
	}
	for ( i = 0; i < 4096; i++ )
	{
		if ( env->envelope[i] )
			Simex::Allocator::Free( env->envelope[i] );
		if ( env->trackdata[i] )
			Simex::Allocator::Free( env->trackdata[i] );
	}
	Simex::Allocator::Free( env );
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
	env->info[element] = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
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

int WOpenBankCmn( SINSTANCE *instance )
{
	instance->g = Simex::FileHandle::WOpen( instance->filename );
	if ( !instance->g )
	{
		SIMEXI_setlasterr( "Error opening file in SIMEX_create()." );
	}
	else
	{
		NEWENV *env = envinit();
		if ( !env )
		{
			SIMEXI_setlasterr( "Error allocating memory in SIMEX_create()." );
		}
		else
		{
			instance->env = env;
			return 1;
		}
	}
	if ( instance->g )
		Simex::FileHandle::Close( instance->g );
	instance->g = NULL;
	return 0;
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
	tracksizes = (int *)Simex::Allocator::Alloc( 4096 * sizeof( int ) );
	trackbuffers = (int *)Simex::Allocator::Alloc( 4096 * sizeof( int ) );
	trackoffsets = (int *)Simex::Allocator::Alloc( 4096 * SIMEX_MAXTSCHANNELS * sizeof( int ) );
	trackplaylocs = (int *)Simex::Allocator::Alloc( 4096 * sizeof( int ) );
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
		Simex::Allocator::Free( tracksizes );
	if ( trackbuffers )
		Simex::Allocator::Free( trackbuffers );
	if ( trackoffsets )
		Simex::Allocator::Free( trackoffsets );
	if ( trackplaylocs )
		Simex::Allocator::Free( trackplaylocs );
	return ret;
}

int wclosebank( SINSTANCE *instance, int bigendian, int platform )
{
	int zero = 0;
	int padding[4] = { 0 };
	int maxelement = -1;
	int dataoffset = 0;
	int dataend = 0;
	int *patchoffsets = NULL;
	int *tableoffsets = NULL;
	int *sampleoffsets = NULL;
	int *envelopeoffsets = NULL;
	__int64 sampleoffset = 0;
	int ramsize = 0;
	int iopsize = 0;
	int result = 0;
	NEWENV *env;
	Simex::FileHandle *g;
	int headeralign;
	int dataalign;
	int i;
	int pass;
	int k;
	int m;
	__int64 remainder;
	__int64 patchstart;
	BANKHEADER header;
	PATCHHEADER patchheader;
	SENVELOPE envelope;
	SSOUND *sound;
	int success;

	env = instance->env;
	g = instance->g;
	sampleoffsets = (int *)Simex::Allocator::Alloc( 4096 * sizeof( int ) );
	envelopeoffsets = (int *)Simex::Allocator::Alloc( 4096 * sizeof( int ) );
	patchoffsets = (int *)Simex::Allocator::Alloc( 512 * sizeof( int ) );
	tableoffsets = (int *)Simex::Allocator::Alloc( 512 * sizeof( int ) );
	if ( !sampleoffsets || !patchoffsets || !tableoffsets || !envelopeoffsets )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory internal to wclosebank." );
		goto exit;
	}
	if ( platform == 6 )
	{
		headeralign = 32;
		dataalign = 32;
	}
	else
	{
		headeralign = 16;
		dataalign = 16;
	}
	if ( ( platform == 5 || platform == 6 || platform == 7 ) && SIMEXI_envordertracks( env ) < 0 )
		goto exit;
	for ( i = 0; i < 512; i++ )
	{
		if ( env->info[i] )
			maxelement = i;
		patchoffsets[i] = 0;
	}
	if ( maxelement < 0 )
	{
		SIMEXI_setlasterr( "No patches in bank to write." );
		goto exit;
	}
	if ( bigendian )
		Simex::FileHandle::PutM( &header.id, 'BNKb', 4 );
	else
		Simex::FileHandle::PutM( &header.id, 'BNKl', 4 );
	bigendian ? Simex::FileHandle::PutM( &header.numpatches, maxelement + 1, 2 ) : Simex::FileHandle::PutI( &header.numpatches, maxelement + 1, 2 );
	header.version = 5;
	header.Unknown05 = 0;
	for ( i = 0; i <= maxelement; i++ )
		header.patchoffset[i] = 0;
	if ( Simex::FileHandle::Write( g, &header, maxelement * 4 + 24 ) != maxelement * 4 + 24 )
	{
		SIMEXI_setlasterr( "File error writing to bank." );
		goto exit;
	}
	for ( i = 0; i < env->numtracks; i++ )
	{
		sampleoffsets[i] = (int)sampleoffset;
		sampleoffset += env->tracksize[i];
		remainder = sampleoffset % dataalign;
		if ( remainder )
			sampleoffset += dataalign - remainder;
	}
	patchstart = Simex::FileHandle::Tell( g );
	for ( pass = 0; pass < 2; pass++ )
	{
		Simex::FileHandle::Seek( g, patchstart );
		for ( i = 0; i <= maxelement; i++ )
		{
			if ( env->info[i] )
			{
				remainder = Simex::FileHandle::Tell( g ) % 4;
				if ( remainder && Simex::FileHandle::Write( g, &zero, (int)( 4 - remainder ) ) != 4 - remainder )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				patchoffsets[i] = (int)Simex::FileHandle::Tell( g );
				Simex::FileHandle::PutM( &patchheader.id, 'PT', 2 );
				patchheader.platform = platform;
				patchheader.version = 0;
				if ( Simex::FileHandle::Write( g, &patchheader, 4 ) != 4 )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				puttagmv( g, 36, 0, env->info[i]->Unknown084 );
				for ( k = 0; k < env->info[i]->numsounds; k++ )
				{
					sound = env->info[i]->sound[k];
					for ( m = 0; m < SIMEX_MAXUSERDATA; m++ )
					{
						if ( sound->userdata[m] )
						{
							SIMEXI_aligntag( g, sound->userdatasize[m], 4 );
							puttagdata( g, 20, sound->userdata[m], sound->userdatasize[m] );
						}
					}
					puttagmv( g, 1, 0, sound->lowvelocity );
					puttagmv( g, 2, 127, sound->highvelocity );
					puttagmv( g, 3, 0, sound->lownote );
					puttagmv( g, 4, 127, sound->highnote );
					puttagmv( g, 5, 50, sound->quality );
					puttagmv( g, 6, 0, sound->priority );
					puttagmv( g, 7, 60, sound->basenote );
					puttagmv( g, 8, -1, sound->Unknown1F3 );
					puttagmv( g, 9, 1, sound->Unknown1F2 );
					puttagmv( g, 28, 127, sound->Unknown1EE );
					puttagmv( g, 10, 0, sound->Unknown1F1 );
					puttagmv( g, 12, 64, sound->Unknown1E8 );
					puttagmv( g, 13, 0, sound->Unknown1E9 );
					puttagmv( g, 37, 1, sound->Unknown1EA );
					puttagmv( g, 14, 127, sound->Unknown1EB );
					puttagmv( g, 15, 0, sound->Unknown1ED );
					puttagmv( g, 16, 0, sound->detune );
					puttagmv( g, 17, 0, sound->Unknown1E6 );
					puttagmv( g, 26, -1, sound->loopoffset[0] );
					puttagmv( g, 38, -1, sound->loopoffset[1] );
					puttagmv( g, 39, -1, sound->loopoffset[2] );
					puttagmv( g, 40, -1, sound->loopoffset[3] );
					puttagmv( g, 41, -1, sound->loopoffset[4] );
					puttagmv( g, 42, -1, sound->loopoffset[5] );
					if ( sound->Unknown1F8 )
					{
						if ( !pass )
							puttagm( g, 18, 0, (int)sound->Unknown1F8, 4 );
						else
						{
							puttagm( g, 18, 0, tableoffsets[(int)sound->Unknown1F8 - 1] - ( (int)Simex::FileHandle::Tell( g ) + 2 ), 4 );
							sound->Unknown1F8 = NULL;
						}
					}
					if ( sound->Unknown1FC )
					{
						if ( !pass )
							puttagm( g, 23, 0, (int)sound->Unknown1FC, 4 );
						else
						{
							puttagm( g, 23, 0, tableoffsets[(int)sound->Unknown1FC - 1] - ( (int)Simex::FileHandle::Tell( g ) + 2 ), 4 );
							sound->Unknown1FC = NULL;
						}
					}
					if ( sound->envelope[0].duration )
					{
						if ( !pass )
							puttagm( g, 25, 0, sound->envelope[0].duration, 4 );
						else
							puttagm( g, 25, 0, envelopeoffsets[sound->envelope[0].duration - 1] - ( (int)Simex::FileHandle::Tell( g ) + 2 ), 4 );
					}
					if ( sound->Unknown208 )
					{
						if ( !pass )
							puttagm( g, 29, 0, (int)sound->Unknown208, 4 );
						else
						{
							puttagm( g, 29, 0, tableoffsets[(int)sound->Unknown208 - 1] - ( (int)Simex::FileHandle::Tell( g ) + 2 ), 4 );
							sound->Unknown208 = NULL;
						}
					}
					puttagmv( g, 30, 0, sound->Unknown200 );
					puttagmv( g, 31, 0, sound->Unknown202 );
					if ( sound->Unknown20C )
					{
						if ( !pass )
							puttagm( g, 32, 0, (int)sound->Unknown20C, 4 );
						else
						{
							puttagm( g, 32, 0, tableoffsets[(int)sound->Unknown20C - 1] - ( (int)Simex::FileHandle::Tell( g ) + 2 ), 4 );
							sound->Unknown20C = NULL;
						}
					}
					puttagmv( g, 33, 0, sound->Unknown201 );
					puttagmv( g, 34, 0, sound->Unknown204 );
					puttagmv( g, 35, 0, sound->Unknown203 );
					putmarker( g, 253 );
					if ( !platform )
						success = Simex::writepctimbre( g, env, i, k, pass, sampleoffsets, dataoffset );
					else if ( platform == 7 )
						success = Simex::writexboxtimbre( g, env, i, k, pass, sampleoffsets, dataoffset );
					else if ( platform == 5 )
						success = Simex::writeps2timbre( g, env, i, k, pass, sampleoffsets, dataoffset );
					else if ( platform == 6 )
						success = Simex::writegctimbre( g, env, i, k, pass, sampleoffsets, dataoffset );
					else if ( platform == 9 )
						success = Simex::writexenontimbre( g, env, i, k, pass, sampleoffsets, dataoffset );
					else if ( platform == 10 )
						success = Simex::writepsptimbre( g, env, i, k, pass, sampleoffsets, dataoffset );
					else if ( platform == 14 )
						success = Simex::WritePs3Timbre( g, env, i, k, pass, sampleoffsets, dataoffset );
					else if ( platform == 16 )
						success = Simex::WriteWiiTimbre( g, env, i, k, pass, sampleoffsets, dataoffset );
					else
					{
						SIMEXI_setlasterr( "Unsupported bank platform in wclosebank." );
						success = 0;
					}
					if ( !success )
						goto exit;
					if ( k + 1 == env->info[i]->numsounds )
						putmarker( g, 255 );
					else
						putmarker( g, 254 );
				}
			}
		}
		if ( !pass )
		{
			for ( i = 0; i < env->numtables; i++ )
			{
				tableoffsets[i] = (int)Simex::FileHandle::Tell( g );
				if ( Simex::FileHandle::Write( g, env->table[i], sizeof( SSCALINGTABLE ) ) != sizeof( SSCALINGTABLE ) )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
			}
			for ( i = 0; i < env->numenvelopes; i++ )
			{
				remainder = Simex::FileHandle::Tell( g ) % 4;
				if ( remainder && Simex::FileHandle::Write( g, &zero, (int)( 4 - remainder ) ) != 4 - remainder )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				envelopeoffsets[i] = (int)Simex::FileHandle::Tell( g );
				for ( k = 0; k < env->envelopesize[i]; k++ )
				{
					bigendian ? Simex::FileHandle::PutM( &envelope.duration, env->envelope[i][k].duration, 4 ) : Simex::FileHandle::PutI( &envelope.duration, env->envelope[i][k].duration, 4 );
					bigendian ? Simex::FileHandle::PutM( &envelope.volume, env->envelope[i][k].volume, 4 ) : Simex::FileHandle::PutI( &envelope.volume, env->envelope[i][k].volume, 4 );
					if ( Simex::FileHandle::Write( g, &envelope, 8 ) != 8 )
					{
						SIMEXI_setlasterr( "File error writing to bank." );
						goto exit;
					}
				}
			}
			remainder = Simex::FileHandle::Tell( g ) % headeralign;
			// SDK bug: padding holds 16 bytes, but GameCube banks align to 32, so up to 15 bytes past it are written.
			if ( remainder && Simex::FileHandle::Write( g, padding, (int)( headeralign - remainder ) ) != headeralign - remainder )
			{
				SIMEXI_setlasterr( "File error writing to bank." );
				goto exit;
			}
			dataoffset = (int)Simex::FileHandle::Tell( g );
			for ( i = 0; i < env->numtracks; i++ )
			{
				if ( Simex::FileHandle::Write( g, env->trackdata[i], env->tracksize[i] ) != env->tracksize[i] )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				remainder = Simex::FileHandle::Tell( g ) % dataalign;
				if ( remainder && Simex::FileHandle::Write( g, &zero, (int)( dataalign - remainder ) ) != dataalign - remainder )
				{
					SIMEXI_setlasterr( "File error writing to bank." );
					goto exit;
				}
				if ( env->trackplayloc[i] & SIMEX_PLAYLOC_MAINCPU || !env->trackplayloc[i] )
					ramsize = (int)( Simex::FileHandle::Tell( g ) - dataoffset );
				if ( platform == 5 && env->trackplayloc[i] & SIMEX_PLAYLOC_IOPCPU )
					iopsize = (int)( Simex::FileHandle::Tell( g ) - ( dataoffset + ramsize ) );
			}
			dataend = (int)Simex::FileHandle::Tell( g );
			bigendian ? Simex::FileHandle::PutM( &header.Unknown08, dataoffset + ramsize, 4 ) : Simex::FileHandle::PutI( &header.Unknown08, dataoffset + ramsize, 4 );
			bigendian ? Simex::FileHandle::PutM( &header.Unknown10, iopsize, 4 ) : Simex::FileHandle::PutI( &header.Unknown10, iopsize, 4 );
			bigendian ? Simex::FileHandle::PutM( &header.Unknown0C, dataend - ( dataoffset + ramsize + iopsize ), 4 ) : Simex::FileHandle::PutI( &header.Unknown0C, dataend - ( dataoffset + ramsize + iopsize ), 4 );
			for ( i = 0; i <= maxelement; i++ )
			{
				if ( patchoffsets[i] )
					bigendian ? Simex::FileHandle::PutM( &header.patchoffset[i], patchoffsets[i] - ( i * 4 + 20 ), 4 ) : Simex::FileHandle::PutI( &header.patchoffset[i], patchoffsets[i] - ( i * 4 + 20 ), 4 );
			}
			Simex::FileHandle::Seek( g, 0 );
			if ( Simex::FileHandle::Write( g, &header, maxelement * 4 + 24 ) != maxelement * 4 + 24 )
			{
				SIMEXI_setlasterr( "File error writing to bank." );
				goto exit;
			}
		}
	}
	result = 1;
exit:
	if ( env )
		envfree( env );
	if ( sampleoffsets )
		Simex::Allocator::Free( sampleoffsets );
	if ( patchoffsets )
		Simex::Allocator::Free( patchoffsets );
	if ( tableoffsets )
		Simex::Allocator::Free( tableoffsets );
	if ( envelopeoffsets )
		Simex::Allocator::Free( envelopeoffsets );
	if ( instance->g )
	{
		if ( !Simex::FileHandle::Close( instance->g ) )
		{
			if ( result == 1 )
				SIMEXI_setlasterr( "Error closing file in SIMEX_wclose()." );
			result = 0;
		}
		instance->g = NULL;
	}
	return result;
}
