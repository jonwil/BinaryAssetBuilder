#include <string.h>

#include "simexi.h"

static int readchunktype( Simex::FileHandle *g, unsigned char *chunk );
static unsigned int extendedtoint( unsigned char *p );
static void inttoextended( unsigned char *p, unsigned int value );
static char findchunk( Simex::FileHandle *g, const char *id );

int siinfoaiff( SINSTANCE *instance, SINFO **info, int element, int seekstart );
int sireadaiff( SINSTANCE *instance, SINFO *info, int element, int seekstart );

int aboutaiff( SABOUT *about )
{
	about->Unknown000[0] = -1;
	about->Unknown008[0] = -1;
	about->importsamplereps[0] = SIMEX_S16B_INT;
	about->importsamplereps[1] = SIMEX_S8_INT;
	about->importsamplereps[2] = SIMEX_DVI_INT;
	about->importsamplereps[3] = SIMEX_S24B_INT;
	about->importsamplereps[4] = -1;
	about->Unknown020[0] = -1;
	about->Unknown028[0] = -1;
	about->exportsamplereps[0] = SIMEX_S16B_INT;
	about->exportsamplereps[1] = SIMEX_S8_INT;
	about->exportsamplereps[2] = SIMEX_DVI_INT;
	about->exportsamplereps[3] = SIMEX_S24B_INT;
	about->exportsamplereps[4] = -1;
	about->Unknown040 = 1;
	about->Unknown044 = 1;
	about->maxchannels = 64;
	about->canimport = 1;
	about->canexport = 1;
	about->Unknown084_13 = 1;
	about->Unknown084_17 = 1;
	about->Unknown084_20 = 1;
	strcpy( about->name, "aiff" );
	strcpy( about->description, "Apple AIFF/AIFC" );
	return 1;
}

int isaiff( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	if ( !g )
		return 0;
	int bytesread = 0;
	int formsize;
	unsigned char comm[280];
	int datalen;
	unsigned char chunk[8];
	unsigned char formtype[4];

	if ( Simex::FileHandle::Len( g ) < 50 )
		return 0;
	datalen = readchunktype( g, chunk );
	if ( !strncmp( (const char *)chunk, "FORM", 4 ) )
	{
		Simex::FileHandle::Read( g, formtype, 4 );
		if ( !strncmp( (const char *)formtype, "AIFF", 4 ) )
		{
			return 100;
		}
		else if ( !strncmp( (const char *)formtype, "AIFC", 4 ) )
		{
			formsize = datalen;
			bytesread += 4;
			do
			{
				datalen = readchunktype( g, chunk );
				if ( datalen < 0 || datalen > formsize - bytesread - 8 )
					break;
				if ( !strncmp( (const char *)chunk, "COMM", 4 ) )
				{
					if ( datalen < 22 || datalen > (int)sizeof( comm ) || Simex::FileHandle::Read( g, comm, datalen ) != datalen )
					{
						return 0;
					}
					if ( !strncmp( (const char *)&comm[18], "ADP4", 4 ) )
					{
						return 100;
					}
					else if ( !strncmp( (const char *)&comm[18], "NONE", 4 ) )
					{
						return 100;
					}
					else
					{
						return 0;
					}
				}
				else
				{
					Simex::FileHandle::Seek( g, Simex::FileHandle::Tell( g ) + datalen );
				}
				bytesread += datalen + 8;
			}
			while ( bytesread < formsize );
		}
	}
	return 0;
}

static int readchunktype( Simex::FileHandle *g, unsigned char *chunk )
{
	int size;
	if ( Simex::FileHandle::Read( g, chunk, 8 ) != 8 )
		return -1;
	size = Simex::FileHandle::GetM( &chunk[4], 4 );
	if ( size < 0 || size == 0x7fffffff )
		return -1;
	if ( size & 1 )
		++size;
	return size;
}

int siinfoaiff( SINSTANCE *instance, SINFO **info, int element, int seekstart )
{
	unsigned char *pmarker;
	int j;
	__int64 startpos;
	SMARKERLIST *markerlist;
	unsigned char *markerblocks[SIMEX_MAXMARKERLISTS] = { 0 };
	int markerSizes[SIMEX_MAXMARKERLISTS];
	bool haveCommon = false;
	unsigned char aiffid[4];
	int datalen;
	SIMEXFILTERPARAM applparam;
	unsigned char chunk[8];
	unsigned char *markptr = NULL;
	unsigned char comm[280];
	SSOUND *soundout;
	int i;
	int formsize;
	unsigned char *appldata = NULL;
	int bytesread = 0;
	bool aifc = false;
	unsigned int soundDataSize;
	unsigned int bytesPerSample;
	int startmark = -1;
	unsigned char instchunk[20] = { 0 };
	int lastmark = -1;

	*info = NULL;
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from a patch element other than 0 was made." );
		return 0;
	}
	*info = SIMEXI_allocatesinfo();
	if ( !*info )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for an SINFO structure." );
		return 0;
	}
	soundout = ( *info )->sound[0];
	if ( seekstart )
		Simex::FileHandle::Seek( instance->g, 0 );
	startpos = Simex::FileHandle::Tell( instance->g );
	if ( findchunk( instance->g, "SSND" ) )
		soundout->Unknown040 = (int)Simex::FileHandle::Tell( instance->g ) + 16;
	Simex::FileHandle::Seek( instance->g, startpos );

	datalen = readchunktype( instance->g, chunk );
	if ( datalen < 4 )
	{
		SIMEXI_setlasterr( "Couldn't read the FORM chunk." );
		goto fail;
	}
	formsize = datalen;
	bytesread += 4;
	Simex::FileHandle::Read( instance->g, aiffid, 4 );
	if ( !strncmp( (const char *)aiffid, "AIFC", 4 ) )
		aifc = true;
	soundout->nummarkerlists = 0;
	soundDataSize = 0;
	do
	{
		datalen = readchunktype( instance->g, chunk );
		if ( datalen < 0 || datalen > formsize - bytesread - 8 )
		{
			SIMEXI_setlasterr( "Invalid chunk size or unexpected end of file." );
			goto fail;
		}
		if ( !strncmp( (const char *)chunk, "COMM", 4 ) )
		{
			if ( datalen < ( aifc ? 22 : 18 ) || datalen > (int)sizeof( comm ) ||
				 Simex::FileHandle::Read( instance->g, comm, datalen ) != datalen )
			{
				SIMEXI_setlasterr( "Invalid COMM chunk." );
				goto fail;
			}
			haveCommon = true;
			soundout->samplerate = extendedtoint( &comm[8] );
			soundout->channels = Simex::FileHandle::GetM( comm, 2 );
			soundout->numsamples = Simex::FileHandle::GetM( &comm[2], 4 );
			if ( Simex::FileHandle::GetM( &comm[6], 2 ) == 8 )
				soundout->samplerep = SIMEX_S8_INT;
			else if ( Simex::FileHandle::GetM( &comm[6], 2 ) == 16 )
				soundout->samplerep = SIMEX_S16B_INT;
			else if ( Simex::FileHandle::GetM( &comm[6], 2 ) == 24 )
				soundout->samplerep = SIMEX_S24B_INT;
			else
			{
				SIMEXI_setlasterr( "Unsupported bits per sample in AIFF importer." );
				goto fail;
			}
			if ( aifc && !strncmp( (const char *)&comm[18], "ADP4", 4 ) )
				soundout->samplerep = SIMEX_DVI_INT;
		}
		else if ( !strncmp( (const char *)chunk, "INST", 4 ) )
		{
			if ( datalen != sizeof( instchunk ) || Simex::FileHandle::Read( instance->g, instchunk, datalen ) != datalen )
			{
				SIMEXI_setlasterr( "Invalid INST chunk." );
				goto fail;
			}
			startmark = Simex::FileHandle::GetM( &instchunk[10], 2 );
			lastmark = Simex::FileHandle::GetM( &instchunk[12], 2 );
			soundout->sustainloopmode = Simex::FileHandle::GetM( &instchunk[8], 2 );
			soundout->sustainloopstartid = startmark;
			soundout->sustainloopendid = lastmark;
		}
		else if ( !strncmp( (const char *)chunk, "MARK", 4 ) )
		{
			if ( datalen < 2 || soundout->nummarkerlists >= SIMEX_MAXMARKERLISTS )
			{
				SIMEXI_setlasterr( "Invalid MARK chunk." );
				goto fail;
			}
			markerSizes[soundout->nummarkerlists] = datalen;
			markptr = (unsigned char *)Simex::Allocator::Alloc( datalen );
			if ( !markptr )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory for a marker chunk." );
				goto fail;
			}
			markerblocks[soundout->nummarkerlists++] = markptr;
			if ( Simex::FileHandle::Read( instance->g, markptr, datalen ) != datalen )
			{
				SIMEXI_setlasterr( "Invalid MARK chunk." );
				goto fail;
			}
		}
		else if ( !strncmp( (const char *)chunk, "APPL", 4 ) )
		{
			if ( datalen < 4 )
			{
				SIMEXI_setlasterr( "Invalid APPL chunk." );
				goto fail;
			}
			appldata = (unsigned char *)Simex::Allocator::Alloc( datalen );
			if ( !appldata )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory for an application (user) chunk." );
				goto fail;
			}
			if ( Simex::FileHandle::Read( instance->g, appldata, datalen ) != datalen )
			{
				SIMEXI_setlasterr( "Invalid APPL chunk." );
				goto fail;
			}
			if ( !strncmp( (const char *)appldata, "User", 4 ) )
			{
				applparam.datasize = Simex::FileHandle::GetM( &chunk[4], 4 ) - 4;
				applparam.data = appldata + 4;
				SIMEX_filterssound( soundout, SIMEX_FILTER_EMBEDUSERDATA, &applparam );
			}
			Simex::Allocator::Free( appldata );
			appldata = NULL;
		}
		else
		{
			if ( !strncmp( (const char *)chunk, "SSND", 4 ) )
			{
				unsigned char header[8];
				soundDataSize = Simex::FileHandle::GetM( &chunk[4], 4 );
				if ( soundDataSize < 8 || Simex::FileHandle::Read( instance->g, header, 8 ) != 8 )
				{
					SIMEXI_setlasterr( "Invalid SSND chunk." );
					goto fail;
				}
				unsigned int offset = Simex::FileHandle::GetM( header, 4 );
				if ( offset > soundDataSize - 8 )
				{
					SIMEXI_setlasterr( "Invalid SSND chunk." );
					goto fail;
				}
				soundDataSize -= offset;
				Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) + datalen - 8 );
			}
			else
				Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) + datalen );
		}
		bytesread += datalen + 8;
	}
	while ( bytesread < formsize );
	if ( !haveCommon || !soundout->samplerate || soundout->channels <= 0 || soundout->channels > SIMEX_MAXCHANNELS )
	{
		SIMEXI_setlasterr( "Missing COMM chunk, or invalid channel count or sample rate." );
		goto fail;
	}
	for ( i = 0; i < soundout->nummarkerlists; ++i )
	{
		markptr = markerblocks[i];
		soundout->markerlist[i] = (SMARKERLIST *)Simex::Allocator::Alloc( sizeof( SMARKERLIST ) );
		if ( !soundout->markerlist[i] )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory for siinfoaiff.\n" );
			goto fail;
		}
		memset( soundout->markerlist[i], 0, sizeof( SMARKERLIST ) );
		markerlist = soundout->markerlist[i];
		if ( markptr )
		{
			int count = Simex::FileHandle::GetM( markptr, 2 );
			if ( count > SIMEX_MAXMARKERS )
			{
				SIMEXI_setlasterr( "Invalid MARK chunk." );
				goto fail;
			}
			pmarker = markptr + 2;
			for ( j = 0; j < count; ++j )
			{
				int remaining = markerSizes[i] - ( pmarker - markptr );
				if ( remaining < 7 || 7 + pmarker[6] + ( ( pmarker[6] + 1 ) & 1 ) > remaining )
				{
					SIMEXI_setlasterr( "Invalid MARK chunk." );
					goto fail;
				}
				if ( (int)Simex::FileHandle::GetM( &pmarker[2], 4 ) <= soundout->numsamples && (int)Simex::FileHandle::GetM( &pmarker[2], 4 ) >= 0 )
				{
					if ( Simex::FileHandle::GetM( &instchunk[8], 2 ) == 1 )
					{
						if ( Simex::FileHandle::GetM( pmarker, 2 ) == startmark )
						{
							soundout->loopstart = Simex::FileHandle::GetM( &pmarker[2], 4 );
						}
						if ( Simex::FileHandle::GetM( pmarker, 2 ) == lastmark )
						{
							soundout->loopend = Simex::FileHandle::GetM( &pmarker[2], 4 ) - 1;
						}
					}
					if ( soundout->sustainloopmode != 1 || ( Simex::FileHandle::GetM( pmarker, 2 ) != startmark && Simex::FileHandle::GetM( pmarker, 2 ) != lastmark ) )
					{
						int index = markerlist->nummarkers++;
						markerlist->marker[index] = (SMARKER *)Simex::Allocator::Alloc( sizeof( SMARKER ) );
						if ( !markerlist->marker[index] )
						{
							SIMEXI_setlasterr( "Couldn't allocate memory for siinfoaiff.\n" );
							goto fail;
						}
						markerlist->marker[index]->data = NULL;
						markerlist->marker[index]->id = Simex::FileHandle::GetM( pmarker, 2 );
						markerlist->marker[index]->position = Simex::FileHandle::GetM( &pmarker[2], 4 );
						markerlist->marker[index]->datasize = Simex::FileHandle::GetM( &pmarker[6], 1 );
						if ( markerlist->marker[index]->datasize > 0 )
						{
							markerlist->marker[index]->data = Simex::Allocator::Alloc( pmarker[6] + 1 );
							if ( !markerlist->marker[index]->data )
							{
								SIMEXI_setlasterr( "Couldn't allocate memory for siinfoaiff.\n" );
								goto fail;
							}
							memset( markerlist->marker[index]->data, 0, pmarker[6] + 1 );
							memcpy( markerlist->marker[index]->data, &pmarker[7], pmarker[6] );
						}
					}
				}
				pmarker = pmarker + 7 + pmarker[6] + ( ( pmarker[6] + 1 ) & 1 );
			}
			Simex::Allocator::Free( markptr );
			markerblocks[i] = NULL;
		}
	}
	bytesPerSample = Simex::FileHandle::GetM( &comm[6], 2 ) >> 3;
	if ( soundDataSize < 8 || !bytesPerSample )
	{
		SIMEXI_setlasterr( "Invalid or missing SSND chunk." );
		goto fail;
	}
	if ( (unsigned __int64)soundout->numsamples * soundout->channels * bytesPerSample + 8 != soundDataSize )
	{
		SIMEXI_warningcb( "Mismatched CommonChunk::numSampleFrames and SoundDataChunk::ckSize; altering numFrames to match." );
		soundout->numsamples = ( soundDataSize - 8 ) / ( soundout->channels * bytesPerSample );
	}
	return 1;

fail:
	if ( appldata )
		Simex::Allocator::Free( appldata );
	for ( i = 0; i < SIMEX_MAXMARKERLISTS; ++i )
		if ( markerblocks[i] )
			Simex::Allocator::Free( markerblocks[i] );
	SIMEX_freesinfo( *info );
	*info = NULL;
	return 0;
}

static unsigned int extendedtoint( unsigned char *p )
{
	int exponent;
	unsigned int magnitude;
	unsigned int mantissa;

	mantissa = ( p[2] << 24 ) + ( p[3] << 16 ) + ( p[4] << 8 ) + p[5];
	exponent = ( p[0] << 8 ) + p[1];
	exponent -= 16382;
	if ( exponent <= 0 || exponent > 32 )
		return 0;
	magnitude = mantissa >> ( 32 - exponent );
	return magnitude;
}

static char findchunk( Simex::FileHandle *g, const char *id )
{
	unsigned char chunk[8];
	int size;

	bool looking = true;
	while ( looking )
	{
		if ( Simex::FileHandle::Read( g, chunk, 8 ) != 8 )
			return 0;
		if ( !strncmp( (const char *)chunk, id, 4 ) )
			break;
		if ( !strncmp( (const char *)chunk, "FORM", 4 ) )
			size = 4;
		else
			size = ( Simex::FileHandle::GetM( &chunk[4], 4 ) + 1 ) / 2 * 2;
		if ( !Simex::FileHandle::Seek( g, Simex::FileHandle::Tell( g ) + size ) )
			return 0;
	}
	Simex::FileHandle::Seek( g, Simex::FileHandle::Tell( g ) - 8 );
	return 1;
}

int infoaiff( SINSTANCE *instance, SINFO **info, int element )
{
	return siinfoaiff( instance, info, element, 1 );
}

int sireadaiff( SINSTANCE *instance, SINFO *info, int element, int seekstart )
{
	SCOMPSTATE *compstate[SIMEX_MAXCHANNELS] = { 0 };
	__int64 offsets[SIMEX_MAXCHANNELS] = { 0 };
	int bytesread = 0;
	int datalen;
	int success = 0;
	int formsize;
	unsigned char chunk[8];
	SSOUND *sound;

	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from a patch element other than 0 was made." );
		goto exit;
	}
	sound = info->sound[0];
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXCHANNELS ) < 0 )
		goto exit;
	if ( SIMEXI_allocatetracks( sound ) < 0 )
		goto exit;
	if ( seekstart )
		Simex::FileHandle::Seek( instance->g, 0 );
	datalen = readchunktype( instance->g, chunk );
	if ( datalen < 4 )
	{
		SIMEXI_setlasterr( "Couldn't read the FORM chunk." );
		goto exit;
	}
	formsize = datalen;
	Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) + 4 );
	bytesread += 4;
	do
	{
		datalen = readchunktype( instance->g, chunk );
		if ( datalen < 0 || datalen > formsize - bytesread - 8 )
		{
			SIMEXI_setlasterr( "Invalid chunk size or unexpected end of file." );
			goto exit;
		}
		if ( !strncmp( (const char *)chunk, "SSND", 4 ) )
		{
			unsigned char ssndchunk[8];
			if ( datalen < 8 || Simex::FileHandle::Read( instance->g, ssndchunk, sizeof( ssndchunk ) ) < sizeof( ssndchunk ) )
			{
				SIMEXI_setlasterr( "Couldn't read AIFF Sound Data chunk header." );
				goto exit;
			}
			unsigned int offset = Simex::FileHandle::GetM( ssndchunk, 4 );
			if ( offset > (unsigned int)( datalen - 8 ) )
			{
				SIMEXI_setlasterr( "Invalid SSND chunk." );
				goto exit;
			}
			offsets[0] = offset + Simex::FileHandle::Tell( instance->g );
			success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, sound->samplerep, 0, compstate,
				sound->sample, sound );
			goto exit;
		}
		else
		{
			Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) + datalen );
		}
		bytesread += datalen + 8;
	}
	while ( bytesread < formsize );
	SIMEXI_setlasterr( "Couldn't find the SSND chunk." );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXCHANNELS );
	return success;
}

int readaiff( SINSTANCE *instance, SINFO *info, int element )
{
	return sireadaiff( instance, info, element, 1 );
}

int closeaiff( SINSTANCE *instance )
{
	return 1;
}

int writeaiff( SINSTANCE *instance, SINFO *info, int element )
{
	__int64 writepos;
	unsigned char instrumentdata[20];
	unsigned char markinfo[264];
	__int64 ssndstart;
	unsigned char markerrec[262];
	int markersize;
	unsigned char padbyte;
	int channelpos[SIMEX_MAXCHANNELS];
	int i;
	SCOMPSTATE *channelstate[SIMEX_MAXCHANNELS] = { 0 };
	unsigned char chunk[8];
	unsigned char loopstartmarker[262];
	unsigned char ssndchunk[8];
	int ret = 0;
	int markercount;
	unsigned char dvistring[] = { 14, 'D', 'V', 'I', ' ', '4', ':', '1', ' ', 'A', 'D', 'P', 'C', 'M', ' ', 0 };
	unsigned char begloopstr[] = { 8, 'b', 'e', 'g', ' ', 'l', 'o', 'o', 'p', 0 };
	unsigned char endstring[] = { 8, 'e', 'n', 'd', ' ', 'l', 'o', 'o', 'p', 0 };
	int commonsize;
	SSOUND *ss;
	unsigned char form[4];
	unsigned char commbuf[280];
	unsigned char loopendmarker[262];
	int j;
	SMARKERLIST *plist;
	unsigned char usertype[4];

	padbyte = 0;

	if ( element )
	{
		SIMEXI_setlasterr( "AIFF/C files can only contain element 0." );
		goto exit;
	}
	if ( SIMEXI_allocatecompstate( channelstate, SIMEX_MAXCHANNELS ) < 0 )
		goto exit;
	ss = info->sound[0];
	if ( ss->samplerep == SIMEX_DVI_INT )
		strncpy( (char *)form, "AIFC", 4 );
	else
		strncpy( (char *)form, "AIFF", 4 );
	Simex::FileHandle::Write( instance->g, chunk, 8 );
	Simex::FileHandle::Write( instance->g, form, 4 );
	commonsize = 18;
	if ( ss->samplerep == SIMEX_DVI_INT )
		commonsize += 20;
	strncpy( (char *)chunk, "COMM", 4 );
	Simex::FileHandle::PutM( &chunk[4], commonsize, 4 );
	Simex::FileHandle::Write( instance->g, chunk, 8 );
	inttoextended( &commbuf[8], ss->samplerate );
	if ( ss->samplerep == SIMEX_S24B_INT )
		Simex::FileHandle::PutM( &commbuf[6], 24, 2 );
	else if ( ss->samplerep == SIMEX_S16B_INT || ss->samplerep == SIMEX_DVI_INT )
		Simex::FileHandle::PutM( &commbuf[6], 16, 2 );
	else if ( ss->samplerep == SIMEX_S8_INT )
		Simex::FileHandle::PutM( &commbuf[6], 8, 2 );
	else
	{
		SIMEXI_setlasterr( "Unsupported samplerep in AIFF exporter." );
		goto exit;
	}
	Simex::FileHandle::PutM( commbuf, ss->channels, 2 );
	Simex::FileHandle::PutM( &commbuf[2], ss->numsamples, 4 );
	if ( ss->samplerep == SIMEX_DVI_INT )
		strncpy( (char *)&commbuf[18], "ADP4", 4 );
	else
		strncpy( (char *)&commbuf[18], "NONE", 4 );
	if ( ss->samplerep == SIMEX_DVI_INT )
		Simex::FileHandle::Write( instance->g, commbuf, 22 );
	else
		Simex::FileHandle::Write( instance->g, commbuf, 18 );
	if ( ss->samplerep == SIMEX_DVI_INT )
		Simex::FileHandle::Write( instance->g, dvistring, 16 );

	strncpy( (char *)chunk, "INST", 4 );
	Simex::FileHandle::PutM( &chunk[4], 20, 4 );
	Simex::FileHandle::Write( instance->g, chunk, 8 );
	instrumentdata[0] = ss->basenote;
	instrumentdata[1] = (unsigned char)ss->detune;
	instrumentdata[2] = ss->lownote;
	instrumentdata[3] = ss->highnote;
	instrumentdata[4] = ss->lowvelocity;
	instrumentdata[5] = ss->highvelocity;
	Simex::FileHandle::PutM( &instrumentdata[6], 0, 2 );
	if ( ss->loopend > 0 )
	{
		Simex::FileHandle::PutM( &instrumentdata[8], 1, 2 );
		Simex::FileHandle::PutM( &instrumentdata[10], 1, 2 );
		Simex::FileHandle::PutM( &instrumentdata[12], 2, 2 );
	}
	else
	{
		Simex::FileHandle::PutM( &instrumentdata[8], 0, 2 );
		Simex::FileHandle::PutM( &instrumentdata[10], 0, 2 );
		Simex::FileHandle::PutM( &instrumentdata[12], 0, 2 );
	}
	Simex::FileHandle::PutM( &instrumentdata[14], 0, 2 );
	Simex::FileHandle::PutM( &instrumentdata[16], 0, 2 );
	Simex::FileHandle::PutM( &instrumentdata[18], 0, 2 );
	Simex::FileHandle::Write( instance->g, instrumentdata, 20 );

	if ( ss->loopend > 0 )
	{
		Simex::FileHandle::PutM( markinfo, 2, 2 );
		Simex::FileHandle::PutM( loopstartmarker, 1, 2 );
		Simex::FileHandle::PutM( &loopstartmarker[2], ss->loopstart, 4 );
		Simex::FileHandle::PutM( loopendmarker, 2, 2 );
		Simex::FileHandle::PutM( &loopendmarker[2], ss->loopend + 1, 4 );
		strncpy( (char *)chunk, "MARK", 4 );
		Simex::FileHandle::PutM( &chunk[4], 34, 4 );
		Simex::FileHandle::Write( instance->g, chunk, 8 );
		Simex::FileHandle::Write( instance->g, markinfo, 2 );
		Simex::FileHandle::Write( instance->g, loopstartmarker, 6 );
		Simex::FileHandle::Write( instance->g, begloopstr, 10 );
		Simex::FileHandle::Write( instance->g, loopendmarker, 6 );
		Simex::FileHandle::Write( instance->g, endstring, 10 );
	}
	for ( i = 0; i < ss->nummarkerlists; ++i )
	{
		plist = ss->markerlist[i];
		markersize = 2;
		markercount = 0;
		for ( j = 0; j < plist->nummarkers; ++j )
		{
			if ( plist->marker[j] )
			{
				++markercount;
				markersize += 8 + ( plist->marker[j]->datasize & ~1 );
			}
		}
		Simex::FileHandle::PutM( markinfo, markercount, 2 );
		strncpy( (char *)chunk, "MARK", 4 );
		Simex::FileHandle::PutM( &chunk[4], markersize, 4 );
		Simex::FileHandle::Write( instance->g, chunk, 8 );
		Simex::FileHandle::Write( instance->g, markinfo, 2 );
		for ( j = 0; j < plist->nummarkers; ++j )
		{
			if ( plist->marker[j] )
			{
				Simex::FileHandle::PutM( markerrec, plist->marker[j]->id, 2 );
				Simex::FileHandle::PutM( &markerrec[2], plist->marker[j]->position, 4 );
				Simex::FileHandle::Write( instance->g, markerrec, 6 );
				Simex::FileHandle::Write( instance->g, &plist->marker[j]->datasize, 1 );
				Simex::FileHandle::Write( instance->g, plist->marker[j]->data, plist->marker[j]->datasize );
				if ( !( plist->marker[j]->datasize & 1 ) )
					Simex::FileHandle::Write( instance->g, &padbyte, 1 );
			}
		}
	}
	strncpy( (char *)chunk, "APPL", 4 );
	strncpy( (char *)usertype, "User", 4 );
	for ( i = 0; i < SIMEX_MAXUSERDATA; ++i )
	{
		if ( ss->userdata[i] )
		{
			Simex::FileHandle::PutM( &chunk[4], ss->userdatasize[i] + 4, 4 );
			Simex::FileHandle::Write( instance->g, chunk, 8 );
			Simex::FileHandle::Write( instance->g, usertype, 4 );
			Simex::FileHandle::Write( instance->g, ss->userdata[i], ss->userdatasize[i] );
			if ( Simex::FileHandle::Len( instance->g ) & 1 )
				Simex::FileHandle::Write( instance->g, &padbyte, 1 );
		}
	}

	strncpy( (char *)chunk, "SSND", 4 );
	Simex::FileHandle::Write( instance->g, chunk, 8 );
	ssndstart = Simex::FileHandle::Tell( instance->g );
	Simex::FileHandle::PutM( ssndchunk, 0, 4 );
	Simex::FileHandle::PutM( &ssndchunk[4], 0, 4 );
	Simex::FileHandle::Write( instance->g, ssndchunk, 8 );
	ret = SIMEXI_exportsamplesfile( instance, instance->g, 0, ss->numsamples, 0, channelstate, channelpos, ss );
	writepos = Simex::FileHandle::Tell( instance->g );
	Simex::FileHandle::PutM( &chunk[4], writepos - ssndstart, 4 );
	Simex::FileHandle::Seek( instance->g, ssndstart - 8 );
	Simex::FileHandle::Write( instance->g, chunk, 8 );
	Simex::FileHandle::Seek( instance->g, writepos );
	if ( Simex::FileHandle::Len( instance->g ) & 1 )
		Simex::FileHandle::Write( instance->g, &padbyte, 1 );
	strncpy( (char *)chunk, "FORM", 4 );
	writepos = Simex::FileHandle::Tell( instance->g );
	Simex::FileHandle::PutM( &chunk[4], writepos - 8, 4 );
	Simex::FileHandle::Seek( instance->g, 0 );
	Simex::FileHandle::Write( instance->g, chunk, 8 );
	Simex::FileHandle::Seek( instance->g, writepos );
	if ( Simex::FileHandle::Len( instance->g ) & 1 )
		Simex::FileHandle::Write( instance->g, &padbyte, 1 );
exit:
	SIMEXI_freecompstate( channelstate, SIMEX_MAXCHANNELS );
	return ret;
}

static void inttoextended( unsigned char *p, unsigned int value )
{
	unsigned int exponent = 1;
	unsigned int bits = value;
	unsigned int mantissa;

	while ( bits >>= 1 )
		++exponent;
	mantissa = value << ( 32 - exponent );
	exponent += 16382;
	p[0] = (unsigned char)( exponent >> 8 );
	p[1] = (unsigned char)( exponent & 0xff );
	p[2] = (unsigned char)( mantissa >> 24 );
	p[3] = (unsigned char)( ( mantissa >> 16 ) & 0xff );
	p[4] = (unsigned char)( ( mantissa >> 8 ) & 0xff );
	p[5] = (unsigned char)( mantissa & 0xff );
	p[6] = 0;
	p[7] = 0;
	p[8] = 0;
	p[9] = 0;
}
