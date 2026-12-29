#include <string.h>

#include "simexi.h"

void SIMEXI_remapWaveToITU( SSOUND *sound )
{
	short *temp;

	if ( sound->channels == 4 )
	{
		// Each channel is listed, those that keep their places too.
		sound->sample[0] = sound->sample[0];
		sound->sample[1] = sound->sample[1];
		temp = sound->sample[2];
		sound->sample[2] = sound->sample[3];
		sound->sample[3] = temp;
	}
	if ( sound->channels == 6 )
	{
		sound->sample[0] = sound->sample[0];
		temp = sound->sample[1];
		sound->sample[1] = sound->sample[2];
		sound->sample[2] = temp;
		temp = sound->sample[3];
		sound->sample[3] = sound->sample[5];
		sound->sample[5] = sound->sample[4];
		sound->sample[4] = temp;
	}
}

void SIMEXI_remapITUToWave( SSOUND *sound )
{
	short *temp;

	if ( sound->channels == 4 )
	{
		// Each channel is listed, those that keep their places too.
		sound->sample[0] = sound->sample[0];
		sound->sample[1] = sound->sample[1];
		temp = sound->sample[3];
		sound->sample[3] = sound->sample[2];
		sound->sample[2] = temp;
	}
	if ( sound->channels == 6 )
	{
		sound->sample[0] = sound->sample[0];
		temp = sound->sample[2];
		sound->sample[2] = sound->sample[1];
		sound->sample[1] = temp;
		temp = sound->sample[5];
		sound->sample[5] = sound->sample[4];
		sound->sample[4] = sound->sample[3];
		sound->sample[3] = temp;
	}
}

// Moves past a chunk's data, and past the pad byte of an odd size if the file has one.
static bool skipchunk( Simex::FileHandle *g, unsigned int size )
{
	__int64 next = Simex::FileHandle::Tell( g ) + size;
	if ( next > Simex::FileHandle::Len( g ) )
		return false;
	Simex::FileHandle::Seek( g, next );
	unsigned char pad;
	if ( ( size & 1 ) && Simex::FileHandle::Read( g, &pad, 1 ) == 1 && pad != 0 )
		Simex::FileHandle::Seek( g, next );
	return true;
}

__int64 findchunk( Simex::FileHandle *g, const char *id, int *count )
{
	unsigned char chunk[8];
	__int64 filelength;
	__int64 currentpos;
	__int64 savedpos;
	unsigned int nread;

	filelength = Simex::FileHandle::Len( g );
	savedpos = Simex::FileHandle::Tell( g );
	currentpos = 0;
	*count = 0;
	Simex::FileHandle::Seek( g, 0 );
	while ( currentpos < filelength )
	{
		nread = Simex::FileHandle::Read( g, chunk, 8 );
		if ( nread != 8 )
			goto notfound;
		if ( strncmp( (const char *)chunk, id, 4 ) )
		{
			if ( !strncmp( (const char *)chunk, "RIFF", 4 ) )
				currentpos += 12;
			else
			{
				if ( !skipchunk( g, Simex::FileHandle::GetI( &chunk[4], 4 ) ) )
					goto notfound;
				currentpos = Simex::FileHandle::Tell( g );
			}
			Simex::FileHandle::Seek( g, currentpos );
		}
		else if ( !strncmp( (const char *)chunk, "data", 4 ) && Simex::FileHandle::GetI( &chunk[4], 4 ) <= 0 )
		{
			SIMEXI_warningcb( "Data Chunk with invalid size detected." );
			currentpos += 8;
			( *count )++;
			Simex::FileHandle::Seek( g, currentpos );
		}
		else
		{
			Simex::FileHandle::Seek( g, currentpos );
			return currentpos;
		}
	}
notfound:
	Simex::FileHandle::Seek( g, savedpos );
	return -1;
}

int aboutwave( SABOUT *about )
{
	about->Unknown000[0] = -1;
	about->Unknown008[0] = -1;
	about->importsamplereps[0] = SIMEX_S24L_INT;
	about->importsamplereps[1] = SIMEX_S16L_INT;
	about->importsamplereps[2] = SIMEX_U8_INT;
	about->importsamplereps[3] = -1;
	about->Unknown020[0] = -1;
	about->Unknown028[0] = -1;
	about->exportsamplereps[0] = SIMEX_S16L_INT;
	about->exportsamplereps[1] = SIMEX_U8_INT;
	about->exportsamplereps[2] = -1;
	about->Unknown040 = 1;
	about->Unknown044 = 1;
	about->maxchannels = 64;
	about->canimport = 1;
	about->canexport = 1;
	strcpy( about->name, "wave" );
	strcpy( about->description, "Microsoft Wave" );
	return 1;
}

int iswave( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	if ( !g )
		return 0;
	unsigned char chunkheader[8];
	unsigned char riff[12];
	unsigned char fmtchunk[24];

	if ( Simex::FileHandle::Read( g, riff, 12 ) == 12 && !strncmp( (const char *)riff, "RIFF", 4 ) && !strncmp( (const char *)&riff[8], "WAVE", 4 ) )
	{
		while ( Simex::FileHandle::Read( g, chunkheader, 8 ) == 8 )
		{
			if ( strncmp( (const char *)chunkheader, "fmt ", 4 ) )
			{
				if ( !skipchunk( g, Simex::FileHandle::GetI( &chunkheader[4], 4 ) ) )
					break;
			}
			else
			{
				Simex::FileHandle::Seek( g, Simex::FileHandle::Tell( g ) - 8 );
				break;
			}
		}
		if ( Simex::FileHandle::Read( g, fmtchunk, 24 ) == 24 && !memcmp( fmtchunk, "fmt ", 4 ) &&
			 Simex::FileHandle::GetI( &fmtchunk[4], 4 ) >= 16 && ( Simex::FileHandle::GetI( &fmtchunk[8], 2 ) == 1 || Simex::FileHandle::GetI( &fmtchunk[8], 2 ) == 0xfffe ) )
		{
			return 100;
		}
	}
	return 0;
}

int infowave( SINSTANCE *instance, SINFO **info, int element )
{
	SSOUND *sound;
	unsigned char subchunk[8];
	SINFO *pinfo = NULL;
	unsigned char wfmt[48];
	unsigned char smplchunk[44];
	__int64 chunkpos;
	int numinvalid;
	unsigned char riff[12];
	unsigned char rawloop[24];
	__int64 fmtchunkpos;

	*info = NULL;
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	Simex::FileHandle::Seek( instance->g, 0 );
	if ( Simex::FileHandle::Read( instance->g, riff, 12 ) != 12 ||
		 memcmp( riff, "RIFF", 4 ) || memcmp( &riff[8], "WAVE", 4 ) )
	{
		SIMEXI_setlasterr( "Couldn't read from file." );
		return 0;
	}
	while ( Simex::FileHandle::Read( instance->g, subchunk, 8 ) == 8 )
	{
		if ( strncmp( (const char *)subchunk, "fmt ", 4 ) )
		{
			if ( !skipchunk( instance->g, Simex::FileHandle::GetI( &subchunk[4], 4 ) ) )
				break;
		}
		else
		{
			Simex::FileHandle::Seek( instance->g, Simex::FileHandle::Tell( instance->g ) - 8 );
			break;
		}
	}
	fmtchunkpos = Simex::FileHandle::Tell( instance->g );
	if ( Simex::FileHandle::Read( instance->g, wfmt, 24 ) != 24 ||
		 memcmp( wfmt, "fmt ", 4 ) || Simex::FileHandle::GetI( &wfmt[4], 4 ) < 16 )
	{
		SIMEXI_setlasterr( "Couldn't read from file." );
		return 0;
	}
	if ( Simex::FileHandle::GetI( &wfmt[8], 2 ) != 1 )
	{
		if ( Simex::FileHandle::GetI( &wfmt[8], 2 ) == 0xfffe )
		{
			Simex::FileHandle::Seek( instance->g, fmtchunkpos );
			if ( Simex::FileHandle::GetI( &wfmt[4], 4 ) < 40 || Simex::FileHandle::Read( instance->g, wfmt, 48 ) != 48 )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				return 0;
			}
		}
		else
		{
			SIMEXI_setlasterr( "Unrecognized wave format tag." );
			return 0;
		}
	}
	unsigned int channels = Simex::FileHandle::GetI( &wfmt[10], 2 );
	if ( !channels || channels > SIMEX_MAXCHANNELS || !Simex::FileHandle::GetI( &wfmt[12], 4 ) )
	{
		SIMEXI_setlasterr( "Invalid Wave channel count or sample rate." );
		return 0;
	}
	*info = SIMEXI_allocatesinfo();
	pinfo = *info;
	if ( !pinfo )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for an SINFO structure." );
		return 0;
	}
	sound = pinfo->sound[0];
	sound->channels = channels;
	numinvalid = 0;
	chunkpos = findchunk( instance->g, "smpl", &numinvalid );
	if ( chunkpos >= 0 )
	{
		Simex::FileHandle::Seek( instance->g, chunkpos );
		if ( Simex::FileHandle::Read( instance->g, smplchunk, 44 ) != 44 )
		{
			SIMEXI_setlasterr( "Couldn't read from file." );
			goto fail;
		}
		if ( Simex::FileHandle::GetI( &smplchunk[36], 4 ) > 0 )
		{
			if ( Simex::FileHandle::Read( instance->g, rawloop, 24 ) != 24 )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto fail;
			}
			sound->loopstart = Simex::FileHandle::GetI( &rawloop[8], 4 );
			sound->loopend = Simex::FileHandle::GetI( &rawloop[12], 4 );
		}
	}
	numinvalid = 0;
	chunkpos = findchunk( instance->g, "data", &numinvalid );
	if ( chunkpos < 0 )
	{
		SIMEXI_setlasterr( "Couldn't find data chunk." );
		goto fail;
	}
	Simex::FileHandle::Seek( instance->g, chunkpos );
	if ( Simex::FileHandle::Read( instance->g, subchunk, 8 ) != 8 )
	{
		SIMEXI_setlasterr( "Couldn't read from file." );
		goto fail;
	}
	if ( Simex::FileHandle::GetI( &subchunk[4], 4 ) > Simex::FileHandle::Len( instance->g ) - Simex::FileHandle::Tell( instance->g ) )
	{
		SIMEXI_setlasterr( "The data chunk is longer than the file." );
		goto fail;
	}
	sound->samplerate = Simex::FileHandle::GetI( &wfmt[12], 4 );
	sound->numsamples = Simex::FileHandle::GetI( &subchunk[4], 4 ) / sound->channels;
	if ( Simex::FileHandle::GetI( &wfmt[22], 2 ) == 8 )
		sound->samplerep = SIMEX_U8_INT;
	else if ( Simex::FileHandle::GetI( &wfmt[22], 2 ) == 16 )
	{
		sound->samplerep = SIMEX_S16L_INT;
		sound->numsamples /= 2;
	}
	else if ( Simex::FileHandle::GetI( &wfmt[22], 2 ) == 24 )
	{
		sound->samplerep = SIMEX_S24L_INT;
		sound->numsamples /= 3;
	}
	else
	{
		SIMEXI_setlasterr( "Unsupported bits per sample in Wave importer." );
		goto fail;
	}
	sound->Unknown040 = Simex::FileHandle::Tell( instance->g );
	return 1;

fail:
	SIMEX_freesinfo( *info );
	*info = NULL;
	return 0;
}

int readwave( SINSTANCE *instance, SINFO *info, int element )
{
	SCOMPSTATE *compstate[SIMEX_MAXCHANNELS] = { 0 };
	__int64 offsets[SIMEX_MAXCHANNELS] = { 0 };
	int success = 0;
	unsigned char subchunk[8];
	SSOUND *sound;
	unsigned char smplchunk[44];
	__int64 chunkpos;
	int numinvalid;
	unsigned char rawloop[24];
	SSOUND oldsound;

	// The assignment keeps the unused parameter from being reported.
	element = element;
	sound = info->sound[0];
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXCHANNELS ) < 0 )
		goto exit;
	if ( SIMEXI_allocatetracks( sound ) < 0 )
		goto exit;
	numinvalid = 0;
	chunkpos = findchunk( instance->g, "smpl", &numinvalid );
	if ( chunkpos >= 0 )
	{
		Simex::FileHandle::Seek( instance->g, chunkpos );
		if ( Simex::FileHandle::Read( instance->g, smplchunk, 44 ) != 44 )
		{
			SIMEXI_setlasterr( "Couldn't read from file." );
			goto exit;
		}
		if ( Simex::FileHandle::GetI( &smplchunk[36], 4 ) > 0 )
		{
			if ( Simex::FileHandle::Read( instance->g, rawloop, 24 ) != 24 )
			{
				SIMEXI_setlasterr( "Couldn't read from file." );
				goto exit;
			}
			sound->loopstart = Simex::FileHandle::GetI( &rawloop[8], 4 );
			sound->loopend = Simex::FileHandle::GetI( &rawloop[12], 4 );
		}
	}
	numinvalid = 0;
	chunkpos = findchunk( instance->g, "data", &numinvalid );
	if ( chunkpos < 0 )
	{
		SIMEXI_setlasterr( "Couldn't find data chunk." );
		goto exit;
	}
	Simex::FileHandle::Seek( instance->g, chunkpos );
	if ( Simex::FileHandle::Read( instance->g, subchunk, 8 ) != 8 )
	{
		SIMEXI_setlasterr( "Couldn't read from file." );
		goto exit;
	}
	offsets[0] = Simex::FileHandle::Tell( instance->g );
	memcpy( &oldsound, sound, sizeof( SSOUND ) );
	if ( !sound->nochannelreordering )
		SIMEXI_remapWaveToITU( sound );
	success = SIMEXI_importsamples( instance->g, offsets, 0, 0, sound->numsamples, sound->channels, sound->samplerep, 0, compstate,
		sound->sample, sound );
	memcpy( sound, &oldsound, sizeof( SSOUND ) );
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXCHANNELS );
	return success;
}

int closewave( SINSTANCE *instance )
{
	return 1;
}

int writewave( SINSTANCE *instance, SINFO *info, int element )
{
	SCOMPSTATE *compstate[SIMEX_MAXCHANNELS] = { 0 };
	unsigned char riff[12];
	int outbits = 0;
	int success = 0;
	SSOUND *sound;
	unsigned char subchunk[8];
	unsigned char wfmt[48];
	unsigned char smplchunk[44];
	unsigned char rawloop[24];
	int blockoffsets[SIMEX_MAXCHANNELS];
	__int64 totalbytes;
	SSOUND oldsound;

	if ( element )
	{
		SIMEXI_setlasterr( "WAVE files can only contain element 0." );
		goto exit;
	}
	if ( SIMEXI_allocatecompstate( compstate, SIMEX_MAXCHANNELS ) < 0 )
		goto exit;
	sound = info->sound[0];
	Simex::FileHandle::Seek( instance->g, 0 );
	if ( !Simex::FileHandle::Write( instance->g, riff, 12 ) )
	{
		SIMEXI_setlasterr( "Couldn't write to file stream." );
		goto exit;
	}

	Simex::FileHandle::PutI( &wfmt[8], 1, 2 );
	Simex::FileHandle::PutI( &wfmt[10], sound->channels, 2 );
	Simex::FileHandle::PutI( &wfmt[12], sound->samplerate, 4 );
	if ( sound->samplerep == SIMEX_S16L_INT )
		outbits = 16;
	else if ( sound->samplerep == SIMEX_U8_INT )
		outbits = 8;
	else
	{
		SIMEXI_setlasterr( "Unsupported bits per sample in Wave exporter." );
		goto exit;
	}
	Simex::FileHandle::PutI( &wfmt[16], ( outbits >> 3 ) * sound->channels * sound->samplerate, 4 );
	Simex::FileHandle::PutI( &wfmt[20], ( outbits >> 3 ) * sound->channels, 2 );
	Simex::FileHandle::PutI( &wfmt[22], outbits, 2 );
	if ( sound->channels > 2 )
	{
		Simex::FileHandle::PutI( &wfmt[8], 0xfffe, 2 );
		Simex::FileHandle::PutI( &wfmt[24], 22, 2 );
		Simex::FileHandle::PutI( &wfmt[26], outbits, 2 );
		if ( sound->channels == 8 )
			Simex::FileHandle::PutI( &wfmt[28], 0xff, 4 );
		else if ( sound->channels == 6 )
			Simex::FileHandle::PutI( &wfmt[28], 0x3f, 4 );
		else if ( sound->channels == 4 )
			Simex::FileHandle::PutI( &wfmt[28], 0x33, 4 );
		else
		{
			SIMEXI_setlasterr( "Invalid number of channels in Wave exporter.  Only 1, 2, 4 or 6 are allowed." );
			goto exit;
		}
		if ( *(short *)&wfmt[26] == outbits )
		{
			wfmt[32] = 0x01;
			wfmt[33] = 0x00;
			wfmt[34] = 0x00;
			wfmt[35] = 0x00;
			wfmt[36] = 0x00;
			wfmt[37] = 0x00;
			wfmt[38] = 0x10;
			wfmt[39] = 0x00;
			wfmt[40] = 0x80;
			wfmt[41] = 0x00;
			wfmt[42] = 0x00;
			wfmt[43] = 0xaa;
			wfmt[44] = 0x00;
			wfmt[45] = 0x38;
			wfmt[46] = 0x9b;
			wfmt[47] = 0x71;
		}
		else
		{
			wfmt[32] = 0x71;
			wfmt[33] = 0x9b;
			wfmt[34] = 0x38;
			wfmt[35] = 0x00;
			wfmt[36] = 0xaa;
			wfmt[37] = 0x00;
			wfmt[38] = 0x00;
			wfmt[39] = 0x80;
			wfmt[40] = 0x00;
			wfmt[41] = 0x10;
			wfmt[42] = 0x00;
			wfmt[43] = 0x00;
			wfmt[44] = 0x00;
			wfmt[45] = 0x00;
			wfmt[46] = 0x00;
			wfmt[47] = 0x01;
		}
		if ( !Simex::FileHandle::Write( instance->g, wfmt, 48 ) )
		{
			SIMEXI_setlasterr( "Couldn't write to file stream." );
			goto exit;
		}
	}
	else
	{
		if ( !Simex::FileHandle::Write( instance->g, wfmt, 24 ) )
		{
			SIMEXI_setlasterr( "Couldn't write to file stream." );
			goto exit;
		}
	}
	if ( sound->loopstart >= 0 && sound->loopend >= 0 )
	{
		strncpy( (char *)smplchunk, "smpl", 4 );
		Simex::FileHandle::PutI( &smplchunk[4], 60, 4 );
		Simex::FileHandle::PutI( &smplchunk[8], 0, 4 );
		Simex::FileHandle::PutI( &smplchunk[12], 0, 4 );
		Simex::FileHandle::PutI( &smplchunk[16], (unsigned int)( ( 1.0 / sound->samplerate ) * 1000000000.0 ), 4 );
		Simex::FileHandle::PutI( &smplchunk[20], 60, 4 );
		Simex::FileHandle::PutI( &smplchunk[24], 0, 4 );
		Simex::FileHandle::PutI( &smplchunk[28], 0, 4 );
		Simex::FileHandle::PutI( &smplchunk[32], 0, 4 );
		Simex::FileHandle::PutI( &smplchunk[36], 1, 4 );
		Simex::FileHandle::PutI( &smplchunk[40], 0, 4 );
		if ( !Simex::FileHandle::Write( instance->g, smplchunk, 44 ) )
		{
			SIMEXI_setlasterr( "Couldn't write to file stream." );
			goto exit;
		}
		Simex::FileHandle::PutI( rawloop, 0, 4 );
		Simex::FileHandle::PutI( &rawloop[4], 0, 4 );
		Simex::FileHandle::PutI( &rawloop[8], sound->loopstart, 4 );
		Simex::FileHandle::PutI( &rawloop[12], sound->loopend, 4 );
		Simex::FileHandle::PutI( &rawloop[16], 0, 4 );
		Simex::FileHandle::PutI( &rawloop[20], 0, 4 );
		if ( !Simex::FileHandle::Write( instance->g, rawloop, 24 ) )
		{
			SIMEXI_setlasterr( "Couldn't write to file stream." );
			goto exit;
		}
	}
	strncpy( (char *)subchunk, "data", 4 );
	Simex::FileHandle::PutI( &subchunk[4], sound->numsamples * sound->channels * ( outbits >> 3 ), 4 );
	if ( !Simex::FileHandle::Write( instance->g, subchunk, 8 ) )
	{
		SIMEXI_setlasterr( "Couldn't write to file stream." );
		goto exit;
	}
	memcpy( &oldsound, sound, sizeof( SSOUND ) );
	if ( !sound->nochannelreordering )
		SIMEXI_remapITUToWave( sound );
	success = SIMEXI_exportsamplesfile( instance, instance->g, 0, sound->numsamples, 0, compstate, blockoffsets, sound );
	memcpy( sound, &oldsound, sizeof( SSOUND ) );
	if ( !success )
		goto exit;
	totalbytes = Simex::FileHandle::Tell( instance->g );
	Simex::FileHandle::Seek( instance->g, 0 );
	strncpy( (char *)riff, "RIFF", 4 );
	Simex::FileHandle::PutI( &riff[4], totalbytes - 8, 4 );
	strncpy( (char *)&riff[8], "WAVE", 4 );
	if ( !Simex::FileHandle::Write( instance->g, riff, 12 ) )
	{
		SIMEXI_setlasterr( "Couldn't write to file stream." );
		success = 0;
		goto exit;
	}
	strncpy( (char *)subchunk, "fmt ", 4 );
	if ( sound->channels > 2 )
		Simex::FileHandle::PutI( &subchunk[4], 40, 4 );
	else
		Simex::FileHandle::PutI( &subchunk[4], 16, 4 );
	if ( !Simex::FileHandle::Write( instance->g, subchunk, 8 ) )
	{
		SIMEXI_setlasterr( "Couldn't write to file stream." );
		success = 0;
	}
exit:
	SIMEXI_freecompstate( compstate, SIMEX_MAXCHANNELS );
	return success;
}
