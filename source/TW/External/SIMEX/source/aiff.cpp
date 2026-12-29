#include <string.h>

#include "simexi.h"

static int readchunktype( GSTREAM *g, unsigned char *chunk );
static unsigned int extendedtoint( unsigned char *p );
static void inttoextended( unsigned char *p, unsigned int value );
static char findchunk( GSTREAM *g, unsigned int id );

int siinfoaiff( SINSTANCE *instance, SINFO **info, int element, int seekstart );
int sireadaiff( SINSTANCE *instance, SINFO *info, int element, int seekstart );

SABOUT *aboutaiff()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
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
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isaiff( GSTREAM *g )
{
	int bytesread = 0;
	int formsize;
	unsigned char comm[280];
	int datalen;
	__int64 originalpos;
	unsigned char chunk[8];
	unsigned char formtype[4];

	if ( glen( g ) < 50 )
		return 0;
	originalpos = gtell( g );
	gseek( g, 0 );
	datalen = readchunktype( g, chunk );
	if ( ggetm( chunk, 4 ) == 'FORM' )
	{
		gread( g, formtype, 4 );
		if ( ggetm( formtype, 4 ) == 'AIFF' )
		{
			gseek( g, originalpos );
			return 100;
		}
		else if ( ggetm( formtype, 4 ) == 'AIFC' )
		{
			formsize = datalen;
			bytesread += 4;
			do
			{
				datalen = readchunktype( g, chunk );
				if ( datalen < 0 || datalen > formsize - bytesread - 8 )
					break;
				switch ( ggetm( chunk, 4 ) )
				{
					case 'COMM':
						if ( datalen < 22 || datalen > (int)sizeof( comm ) || gread( g, comm, datalen ) != datalen )
						{
							gseek( g, originalpos );
							return 0;
						}
						if ( ggetm( &comm[18], 4 ) == 'ADP4' )
						{
							gseek( g, originalpos );
							return 100;
						}
						else if ( ggetm( &comm[18], 4 ) == 'NONE' )
						{
							gseek( g, originalpos );
							return 100;
						}
						else
						{
							gseek( g, originalpos );
							return 0;
						}
					default:
						gseek( g, gtell( g ) + datalen );
						break;
				}
				bytesread += datalen + 8;
			}
			while ( bytesread < formsize );
		}
	}
	gseek( g, originalpos );
	return 0;
}

static int readchunktype( GSTREAM *g, unsigned char *chunk )
{
	int size;
	if ( gread( g, chunk, 8 ) != 8 )
		return -1;
	size = ggetm( &chunk[4], 4 );
	if ( size < 0 || size == 0x7fffffff )
		return -1;
	if ( size & 1 )
		++size;
	return size;
}

int converttomilliseconds( int samples, int samplerate )
{
	int milliseconds = samples * 1000 / samplerate;
	return milliseconds;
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
	int fileformat = 0;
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
		gseek( instance->g, 0 );
	startpos = gtell( instance->g );
	if ( findchunk( instance->g, 'SSND' ) )
		soundout->Unknown040 = (int)gtell( instance->g ) + 16;
	gseek( instance->g, startpos );

	datalen = readchunktype( instance->g, chunk );
	if ( datalen < 4 )
	{
		SIMEXI_setlasterr( "Couldn't read the FORM chunk." );
		goto fail;
	}
	formsize = datalen;
	bytesread += 4;
	gread( instance->g, aiffid, 4 );
	if ( ggetm( aiffid, 4 ) == 'AIFF' )
		fileformat = 'AIFF';
	else if ( ggetm( aiffid, 4 ) == 'AIFC' )
		fileformat = 'AIFC';
	soundout->nummarkerlists = 0;
	do
	{
		datalen = readchunktype( instance->g, chunk );
		if ( datalen < 0 || datalen > formsize - bytesread - 8 )
		{
			SIMEXI_setlasterr( "Invalid chunk size or unexpected end of file." );
			goto fail;
		}
		switch ( ggetm( chunk, 4 ) )
		{
			case 'COMM':
				if ( datalen < ( fileformat == 'AIFC' ? 22 : 18 ) || datalen > (int)sizeof( comm ) ||
					 gread( instance->g, comm, datalen ) != datalen )
				{
					SIMEXI_setlasterr( "Invalid COMM chunk." );
					goto fail;
				}
				haveCommon = true;
				soundout->samplerate = extendedtoint( &comm[8] );
				soundout->channels = ggetm( comm, 2 );
				soundout->numsamples = ggetm( &comm[2], 4 );
				if ( ggetm( &comm[6], 2 ) == 8 )
					soundout->samplerep = SIMEX_S8_INT;
				else if ( ggetm( &comm[6], 2 ) == 16 )
					soundout->samplerep = SIMEX_S16B_INT;
				else if ( ggetm( &comm[6], 2 ) == 24 )
					soundout->samplerep = SIMEX_S24B_INT;
				else
				{
					SIMEXI_setlasterr( "Unsupported bits per sample in AIFF importer." );
					goto fail;
				}
				if ( fileformat == 'AIFC' && ggetm( &comm[18], 4 ) == 'ADP4' )
					soundout->samplerep = SIMEX_DVI_INT;
				break;
			case 'INST':
				if ( datalen != sizeof( instchunk ) || gread( instance->g, instchunk, datalen ) != datalen )
				{
					SIMEXI_setlasterr( "Invalid INST chunk." );
					goto fail;
				}
				startmark = ggetm( &instchunk[10], 2 );
				lastmark = ggetm( &instchunk[12], 2 );
				soundout->sustainloopmode = ggetm( &instchunk[8], 2 );
				soundout->sustainloopstartid = startmark;
				soundout->sustainloopendid = lastmark;
				break;
			case 'MARK':
				if ( datalen < 2 || soundout->nummarkerlists >= SIMEX_MAXMARKERLISTS )
				{
					SIMEXI_setlasterr( "Invalid MARK chunk." );
					goto fail;
				}
				markerSizes[soundout->nummarkerlists] = datalen;
				markptr = (unsigned char *)galloc( datalen );
				if ( !markptr )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for a marker chunk." );
					goto fail;
				}
				markerblocks[soundout->nummarkerlists++] = markptr;
				if ( gread( instance->g, markptr, datalen ) != datalen )
				{
					SIMEXI_setlasterr( "Invalid MARK chunk." );
					goto fail;
				}
				break;
			case 'APPL':
				if ( datalen < 4 )
				{
					SIMEXI_setlasterr( "Invalid APPL chunk." );
					goto fail;
				}
				appldata = (unsigned char *)galloc( datalen );
				if ( !appldata )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for an application (user) chunk." );
					goto fail;
				}
				if ( gread( instance->g, appldata, datalen ) != datalen )
				{
					SIMEXI_setlasterr( "Invalid APPL chunk." );
					goto fail;
				}
				if ( ggetm( appldata, 4 ) == 'User' )
				{
					applparam.datasize = ggetm( &chunk[4], 4 ) - 4;
					applparam.data = appldata + 4;
					SIMEX_filterssound( soundout, SIMEX_FILTER_EMBEDUSERDATA, &applparam );
				}
				gfree( appldata );
				appldata = NULL;
				break;
			default:
				gseek( instance->g, gtell( instance->g ) + datalen );
				break;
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
		soundout->markerlist[i] = (SMARKERLIST *)galloc( sizeof( SMARKERLIST ) );
		if ( !soundout->markerlist[i] )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory for siinfoaiff.\n" );
			goto fail;
		}
		memset( soundout->markerlist[i], 0, sizeof( SMARKERLIST ) );
		markerlist = soundout->markerlist[i];
		if ( markptr )
		{
			int count = ggetm( markptr, 2 );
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
				if ( (int)ggetm( &pmarker[2], 4 ) <= soundout->numsamples && (int)ggetm( &pmarker[2], 4 ) >= 0 )
				{
					if ( ggetm( &instchunk[8], 2 ) == 1 )
					{
						if ( ggetm( pmarker, 2 ) == startmark )
						{
							soundout->loopstart = ggetm( &pmarker[2], 4 );
						}
						if ( ggetm( pmarker, 2 ) == lastmark )
						{
							soundout->loopend = ggetm( &pmarker[2], 4 ) - 1;
						}
					}
					if ( soundout->sustainloopmode != 1 || ( ggetm( pmarker, 2 ) != startmark && ggetm( pmarker, 2 ) != lastmark ) )
					{
						int index = markerlist->nummarkers++;
						markerlist->marker[index] = (SMARKER *)galloc( sizeof( SMARKER ) );
						if ( !markerlist->marker[index] )
						{
							SIMEXI_setlasterr( "Couldn't allocate memory for siinfoaiff.\n" );
							goto fail;
						}
						markerlist->marker[index]->data = NULL;
						markerlist->marker[index]->id = ggetm( pmarker, 2 );
						markerlist->marker[index]->position = ggetm( &pmarker[2], 4 );
						markerlist->marker[index]->datasize = ggetm( &pmarker[6], 1 );
						if ( markerlist->marker[index]->datasize > 0 )
						{
							markerlist->marker[index]->data = galloc( pmarker[6] + 1 );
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
			gfree( markptr );
			markerblocks[i] = NULL;
		}
	}
	return 1;

fail:
	if ( appldata )
		gfree( appldata );
	for ( i = 0; i < SIMEX_MAXMARKERLISTS; ++i )
		if ( markerblocks[i] )
			gfree( markerblocks[i] );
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

static char findchunk( GSTREAM *g, unsigned int id )
{
	unsigned char chunk[8];
	int size;

	bool looking = true;
	while ( looking )
	{
		if ( gread( g, chunk, 8 ) != 8 )
			return 0;
		if ( ggetm( chunk, 4 ) == id )
			break;
		if ( ggetm( chunk, 4 ) == 'FORM' )
			size = 4;
		else
			size = ( ( ggetm( &chunk[4], 4 ) + 1 ) >> 1 ) << 1;
		if ( !gseek( g, gtell( g ) + size ) )
			return 0;
	}
	gseek( g, gtell( g ) - 8 );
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
		gseek( instance->g, 0 );
	datalen = readchunktype( instance->g, chunk );
	if ( datalen < 4 )
	{
		SIMEXI_setlasterr( "Couldn't read the FORM chunk." );
		goto exit;
	}
	formsize = datalen;
	gseek( instance->g, gtell( instance->g ) + 4 );
	bytesread += 4;
	do
	{
		datalen = readchunktype( instance->g, chunk );
		if ( datalen < 0 || datalen > formsize - bytesread - 8 )
		{
			SIMEXI_setlasterr( "Invalid chunk size or unexpected end of file." );
			goto exit;
		}
		switch ( ggetm( chunk, 4 ) )
		{
			case 'SSND':
			{
				unsigned char header[8];
				if ( datalen < 8 || gread( instance->g, header, 8 ) != 8 )
				{
					SIMEXI_setlasterr( "Invalid SSND chunk." );
					goto exit;
				}
				unsigned int offset = ggetm( header, 4 );
				if ( offset > (unsigned int)( datalen - 8 ) )
				{
					SIMEXI_setlasterr( "Invalid SSND chunk." );
					goto exit;
				}
				offsets[0] = gtell( instance->g ) + offset;
				success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, sound->samplerep, 0, compstate,
					sound->sample, sound );
				goto exit;
			}
			default:
				gseek( instance->g, gtell( instance->g ) + datalen );
				break;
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
	int result = 1;

	if ( instance && !gfree( instance ) )
		result = 0;
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

int wopenaiff( SINSTANCE **instance, GSTREAM *g )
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

int writeaiff( SINSTANCE *instance, SINFO *info, int element )
{
	int writepos;
	unsigned char instrumentdata[20];
	unsigned char markinfo[264];
	int ssndstart;
	unsigned char markerrec[264];
	int markersize;
	unsigned char padbyte;
	int channelpos[SIMEX_MAXCHANNELS];
	int i;
	SCOMPSTATE *channelstate[SIMEX_MAXCHANNELS] = { 0 };
	unsigned char chunk[8];
	unsigned char loopstartmarker[264];
	unsigned char ssndchunk[8];
	int ret = 0;
	int markercount;
	unsigned char dvistring[] = { 14, 'D', 'V', 'I', ' ', '4', ':', '1', ' ', 'A', 'D', 'P', 'C', 'M', ' ', 0 };
	unsigned char begloopstr[] = { 8, 'b', 'e', 'g', ' ', 'l', 'o', 'o', 'p', 0 };
	unsigned char endstring[] = { 8, 'e', 'n', 'd', ' ', 'l', 'o', 'o', 'p', 0 };
	int commonsize;
	int startpos;
	SSOUND *ss;
	unsigned char form[4];
	unsigned char commbuf[280];
	unsigned char loopendmarker[264];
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
	startpos = (int)gtell( instance->g );
	if ( ss->samplerep == SIMEX_DVI_INT )
		gputm( form, 'AIFC', 4 );
	else
		gputm( form, 'AIFF', 4 );
	gwrite( instance->g, chunk, 8 );
	gwrite( instance->g, form, 4 );
	commonsize = 18;
	if ( ss->samplerep == SIMEX_DVI_INT )
		commonsize += 20;
	gputm( chunk, 'COMM', 4 );
	gputm( &chunk[4], commonsize, 4 );
	gwrite( instance->g, chunk, 8 );
	inttoextended( &commbuf[8], ss->samplerate );
	if ( ss->samplerep == SIMEX_S24B_INT )
		gputm( &commbuf[6], 24, 2 );
	else if ( ss->samplerep == SIMEX_S16B_INT || ss->samplerep == SIMEX_DVI_INT )
		gputm( &commbuf[6], 16, 2 );
	else if ( ss->samplerep == SIMEX_S8_INT )
		gputm( &commbuf[6], 8, 2 );
	else
	{
		SIMEXI_setlasterr( "Unsupported samplerep in AIFF exporter." );
		goto exit;
	}
	gputm( commbuf, ss->channels, 2 );
	gputm( &commbuf[2], ss->numsamples, 4 );
	if ( ss->samplerep == SIMEX_DVI_INT )
		gputm( &commbuf[18], 'ADP4', 4 );
	else
		gputm( &commbuf[18], 'NONE', 4 );
	if ( ss->samplerep == SIMEX_DVI_INT )
		gwrite( instance->g, commbuf, 22 );
	else
		gwrite( instance->g, commbuf, 18 );
	if ( ss->samplerep == SIMEX_DVI_INT )
		gwrite( instance->g, dvistring, 16 );

	gputm( chunk, 'INST', 4 );
	gputm( &chunk[4], 20, 4 );
	gwrite( instance->g, chunk, 8 );
	instrumentdata[0] = ss->basenote;
	instrumentdata[1] = (unsigned char)ss->detune;
	instrumentdata[2] = ss->lownote;
	instrumentdata[3] = ss->highnote;
	instrumentdata[4] = ss->lowvelocity;
	instrumentdata[5] = ss->highvelocity;
	gputm( &instrumentdata[6], 0, 2 );
	if ( ss->loopend > 0 )
	{
		gputm( &instrumentdata[8], 1, 2 );
		gputm( &instrumentdata[10], 1, 2 );
		gputm( &instrumentdata[12], 2, 2 );
	}
	else
	{
		gputm( &instrumentdata[8], 0, 2 );
		gputm( &instrumentdata[10], 0, 2 );
		gputm( &instrumentdata[12], 0, 2 );
	}
	gputm( &instrumentdata[14], 0, 2 );
	gputm( &instrumentdata[16], 0, 2 );
	gputm( &instrumentdata[18], 0, 2 );
	gwrite( instance->g, instrumentdata, 20 );

	if ( ss->loopend > 0 )
	{
		gputm( markinfo, 2, 2 );
		gputm( loopstartmarker, 1, 2 );
		gputm( &loopstartmarker[2], ss->loopstart, 4 );
		gputm( loopendmarker, 2, 2 );
		gputm( &loopendmarker[2], ss->loopend + 1, 4 );
		gputm( chunk, 'MARK', 4 );
		gputm( &chunk[4], 34, 4 );
		gwrite( instance->g, chunk, 8 );
		gwrite( instance->g, markinfo, 2 );
		gwrite( instance->g, loopstartmarker, 6 );
		gwrite( instance->g, begloopstr, 10 );
		gwrite( instance->g, loopendmarker, 6 );
		gwrite( instance->g, endstring, 10 );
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
		gputm( markinfo, markercount, 2 );
		gputm( chunk, 'MARK', 4 );
		gputm( &chunk[4], markersize, 4 );
		gwrite( instance->g, chunk, 8 );
		gwrite( instance->g, markinfo, 2 );
		for ( j = 0; j < plist->nummarkers; ++j )
		{
			if ( plist->marker[j] )
			{
				gputm( markerrec, plist->marker[j]->id, 2 );
				gputm( &markerrec[2], plist->marker[j]->position, 4 );
				gwrite( instance->g, markerrec, 6 );
				gwrite( instance->g, &plist->marker[j]->datasize, 1 );
				gwrite( instance->g, plist->marker[j]->data, plist->marker[j]->datasize );
				if ( !( plist->marker[j]->datasize & 1 ) )
					gwrite( instance->g, &padbyte, 1 );
			}
		}
	}
	gputm( chunk, 'APPL', 4 );
	gputm( usertype, 'User', 4 );
	for ( i = 0; i < SIMEX_MAXUSERDATA; ++i )
	{
		if ( ss->userdata[i] )
		{
			gputm( &chunk[4], ss->userdatasize[i] + 4, 4 );
			gwrite( instance->g, chunk, 8 );
			gwrite( instance->g, usertype, 4 );
			gwrite( instance->g, ss->userdata[i], ss->userdatasize[i] );
			if ( glen( instance->g ) & 1 )
				gwrite( instance->g, &padbyte, 1 );
		}
	}

	gputm( chunk, 'SSND', 4 );
	gwrite( instance->g, chunk, 8 );
	ssndstart = (int)gtell( instance->g );
	gputm( ssndchunk, 0, 4 );
	gputm( &ssndchunk[4], 0, 4 );
	gwrite( instance->g, ssndchunk, 8 );
	ret = SIMEXI_exportsamplesfile( instance, instance->g, 0, ss->numsamples, 0, channelstate, channelpos, ss );
	writepos = (int)gtell( instance->g );
	gputm( &chunk[4], writepos - ssndstart, 4 );
	gseek( instance->g, ssndstart - 8 );
	gwrite( instance->g, chunk, 8 );
	gseek( instance->g, writepos );
	if ( glen( instance->g ) & 1 )
		gwrite( instance->g, &padbyte, 1 );
	gputm( chunk, 'FORM', 4 );
	writepos = (int)gtell( instance->g );
	gputm( &chunk[4], writepos - startpos - 8, 4 );
	gseek( instance->g, startpos );
	gwrite( instance->g, chunk, 8 );
	gseek( instance->g, writepos );
	if ( glen( instance->g ) & 1 )
		gwrite( instance->g, &padbyte, 1 );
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

int wcloseaiff( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}
