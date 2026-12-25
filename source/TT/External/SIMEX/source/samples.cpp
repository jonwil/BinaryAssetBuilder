#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <rw/audio/core/decoderextended.h>
#include <rw/audio/core/decoderregistry.h>

#include "coda.h"
#include "simexi.h"

using namespace rw::audio::core;

int simexgplcodeavailable = 0;
int SIMEXCODAvectored = 0;

void *SIMEXI_New( unsigned int size )
{
	return Simex::Allocator::Alloc( size );
}

void SIMEXI_Delete( void *p )
{
	Simex::Allocator::Free( p );
}

void SIMEXI_vectorCODA()
{
	if ( !SIMEXCODAvectored )
	{
		SIMEX::CODASetNew( SIMEXI_New );
		SIMEX::CODASetDelete( SIMEXI_Delete );
		SIMEXCODAvectored = 1;
	}
}

void SIMEXI_streamwrite( SSTREAM *stream, void *data, int size )
{
	if ( stream->g )
		Simex::FileHandle::Write( stream->g, data, size );
	else
	{
		memcpy( stream->p, data, size );
		stream->p += size;
	}
}

int SIMEXI_streamalign4( SSTREAM *stream )
{
	int byteswritten = 0;
	unsigned char pad = 0;

	if ( stream->g )
	{
		while ( Simex::FileHandle::Tell( stream->g ) & 3 )
		{
			Simex::FileHandle::Write( stream->g, &pad, 1 );
			++byteswritten;
		}
	}
	else
	{
		while ( (unsigned int)stream->p & 3 )
		{
			*stream->p++ = pad;
			++byteswritten;
		}
	}
	return byteswritten;
}

int SIMEXI_writeiopheader( SSTREAM *stream, SSOUND *sound )
{
	unsigned char header[16];

	if ( !( sound->playloc & SIMEX_PLAYLOC_IOPCPU ) )
		return 0;
	memset( header, 0, sizeof( header ) );
	Simex::FileHandle::PutI( header, 0, 1 );
	Simex::FileHandle::PutI( &header[1], sound->samplerep, 1 );
	Simex::FileHandle::PutI( &header[12], sound->numsamples, 4 );
	Simex::FileHandle::PutI( &header[4], sound->loopstart, 4 );
	Simex::FileHandle::PutI( &header[8], sound->loopend, 4 );
	SIMEXI_streamwrite( stream, header, sizeof( header ) );
	return sizeof( header );
}

void SIMEXI_skipiopheader( Simex::FileHandle *g, SSOUND *sound )
{
	if ( sound->playloc & SIMEX_PLAYLOC_IOPCPU )
	{
		while ( Simex::FileHandle::Tell( g ) & 3 )
			Simex::FileHandle::Seek( g, Simex::FileHandle::Tell( g ) + 1 );
		Simex::FileHandle::Seek( g, Simex::FileHandle::Tell( g ) + 16 );
	}
}

int SIMEXI_isbigendian()
{
	int one = 1;
	char *byte = (char *)&one;
	if ( !*byte )
		return 1;
	return 0;
}

int swindCDXAsector( unsigned char *src, unsigned char *dst, int channels, int samplerate )
{
	int codinginfo = 0;
	int group;
	int col;
	int row;
	int value;
	int toggle;
	unsigned char *srcptr;

	if ( samplerate == 18900 )
		codinginfo |= 4;
	if ( channels == 2 )
		codinginfo |= 1;
	*dst++ = 1;
	*dst++ = 1;
	*dst++ = 100;
	*dst++ = (unsigned char)codinginfo;
	*dst++ = 1;
	*dst++ = 1;
	*dst++ = 100;
	*dst++ = (unsigned char)codinginfo;
	for ( group = 0; group < 18; ++group )
	{
		for ( col = 0; col < 4; ++col )
		{
			srcptr = src + group * 128 + col * 16;
			*dst++ = *srcptr;
		}
		for ( col = 0; col < 4; ++col )
		{
			srcptr = src + group * 128 + col * 16 + 1;
			*dst++ = *srcptr;
		}
		for ( col = 4; col < 8; ++col )
		{
			srcptr = src + group * 128 + col * 16;
			*dst++ = *srcptr;
		}
		for ( col = 4; col < 8; ++col )
		{
			srcptr = src + group * 128 + col * 16 + 1;
			*dst++ = *srcptr;
		}
		toggle = 0;
		for ( row = 0; row < 28; ++row )
		{
			for ( col = 0; col < 8; ++col )
			{
				srcptr = src + group * 128 + col * 16 + 2 + row / 2;
				if ( !toggle )
				{
					if ( !( row & 1 ) )
						value = *srcptr & 0xf;
					else
						value = ( *srcptr >> 4 ) & 0xf;
				}
				else
				{
					if ( !( row & 1 ) )
						value |= ( *srcptr << 4 ) & 0xf0;
					else
						value |= *srcptr & 0xf0;
					*dst++ = (unsigned char)value;
				}
				toggle = !toggle;
			}
		}
	}
	for ( row = 0; row < 24; ++row )
		*dst++ = 0;
	return 1;
}

int sunwindCDXAsector( unsigned char *src, unsigned char *dst )
{
	int samplegroup;
	int col;
	int row;
	unsigned char value;
	unsigned char groupheader[16];
	int toggle;
	unsigned char *data;

	for ( samplegroup = 0; samplegroup < 18; ++samplegroup )
	{
		data = src + samplegroup * 128 + 8;
		for ( row = 0; row < 16; ++row )
			groupheader[row] = *data++;
		for ( col = 0; col < 8; ++col )
		{
			if ( col < 4 )
			{
				*dst++ = groupheader[col];
				*dst++ = groupheader[col + 4];
			}
			else
			{
				*dst++ = groupheader[col + 4];
				*dst++ = groupheader[col + 8];
			}
			switch ( col )
			{
				case 0:
				case 1:
					data = src + samplegroup * 128 + 24;
					break;
				case 2:
				case 3:
					data = src + samplegroup * 128 + 25;
					break;
				case 4:
				case 5:
					data = src + samplegroup * 128 + 26;
					break;
				case 6:
				case 7:
					data = src + samplegroup * 128 + 27;
					break;
			}
			toggle = 0;
			for ( row = 0; row < 28; ++row )
			{
				if ( !toggle )
				{
					if ( col & 1 )
						value = ( *data >> 4 ) & 0xf;
					else
						value = *data & 0xf;
					*dst = value;
				}
				else
				{
					if ( col & 1 )
						value |= *data & 0xf0;
					else
						value |= ( *data << 4 ) & 0xf0;
					*dst++ = value;
				}
				toggle = !toggle;
				data += 4;
			}
		}
	}
	return 1;
}

int simportSIGN24LIT_INTf( Simex::FileHandle *g, __int64 offsets[], int startframedisk, int startframe, int numframes, int channels,
	int samplerep, int param, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	// Suppress the unused parameter warning for uncompressed samples.
	compstate = compstate;
	SIMEX::CSign24IntDecS16 *pDecoder = new SIMEX::CSign24IntDecS16;
	unsigned char *buf;
	int channelindex;
	short numchannels = (short)channels;
	pDecoder->SetState( &numchannels );
	int size = channels * 3;
	buf = (unsigned char *)Simex::Allocator::Alloc( size );
	short **output = (short **)Simex::Allocator::Alloc( channels * sizeof( short * ) );
	memset( output, 0, channels * sizeof( short * ) );
	for ( int frame = startframe; frame < startframe + numframes; ++frame )
	{
		if ( !Simex::FileHandle::Read( g, buf, size ) )
		{
			// SDK bug: the 24-bit reader reports a 16-bit read error and leaks its allocations.
			SIMEXI_setlasterr( "Couldn't read 16-bit samples from file." );
			return 0;
		}
		// SDK bug: the byte count assumes 16-bit samples.
		pDecoder->Feed( buf, channels * 2, 1 );
		for ( channelindex = 0; channelindex < channels; ++channelindex )
			output[channelindex] = &sample[channelindex][frame];
		pDecoder->Decode( output, 1 );
		if ( !( frame & 0xfff ) )
		{
			float percent = frame * 100.0f / ( startframe + numframes );
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	memset( output, 0, channels * sizeof( short * ) );
	if ( output )
		Simex::Allocator::Free( output );
	if ( buf )
		Simex::Allocator::Free( buf );
	delete pDecoder;
	return 1;
}

int simportSIGN24BIG_INTf( Simex::FileHandle *g, __int64 offsets[], int startframedisk, int startframe, int numframes, int channels,
	int samplerep, int param, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	// Suppress the unused parameter warning for uncompressed samples.
	compstate = compstate;
	SIMEX::CSign24bIntDecS16 *pDecoder = new SIMEX::CSign24bIntDecS16;
	unsigned char *buf;
	int channelindex;
	short numchannels = (short)channels;
	pDecoder->SetState( &numchannels );
	int size = channels * 3;
	buf = (unsigned char *)Simex::Allocator::Alloc( size );
	short **output = (short **)Simex::Allocator::Alloc( channels * sizeof( short * ) );
	memset( output, 0, channels * sizeof( short * ) );
	for ( int frame = startframe; frame < startframe + numframes; ++frame )
	{
		if ( !Simex::FileHandle::Read( g, buf, size ) )
		{
			// SDK bug: the 24-bit reader leaks its allocations on a read error.
			SIMEXI_setlasterr( "Couldn't read 24-bit samples from file." );
			return 0;
		}
		// SDK bug: the byte count assumes 16-bit samples.
		pDecoder->Feed( buf, channels * 2, 1 );
		for ( channelindex = 0; channelindex < channels; ++channelindex )
			output[channelindex] = &sample[channelindex][frame];
		pDecoder->Decode( output, 1 );
		if ( !( frame & 0xfff ) )
		{
			float percent = frame * 100.0f / ( startframe + numframes );
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	memset( output, 0, channels * sizeof( short * ) );
	if ( output )
		Simex::Allocator::Free( output );
	if ( buf )
		Simex::Allocator::Free( buf );
	delete pDecoder;
	return 1;
}

int simportSIGN16BIG_BLKf( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe,
	SCOMPSTATE *compstate[], short *sample[] )
{
	int frame;
	int channel;
	unsigned char samplebytes[2];

	// Suppress the unused parameter warning for uncompressed samples.
	compstate = compstate;
	for ( channel = 0; channel < channels; ++channel )
	{
		if ( offsets[channel] )
			Simex::FileHandle::Seek( g, offsets[channel] );
		if ( SIMEXI_isbigendian() )
		{
			if ( !Simex::FileHandle::Read( g, &sample[channel][startframe], ( endframe - startframe + 1 ) * 2 ) )
			{
				SIMEXI_setlasterr( "Couldn't read 16-bit samples from file." );
				return 0;
			}
		}
		else
		{
			for ( frame = startframe; frame <= endframe; ++frame )
			{
				if ( !Simex::FileHandle::Read( g, samplebytes, 2 ) )
				{
					SIMEXI_setlasterr( "Couldn't read 16-bit samples from file." );
					return 0;
				}
				sample[channel][frame] = (short)Simex::FileHandle::GetM( samplebytes, 2 );
			}
		}
	}
	return 1;
}

int simportSIGN16BIG_INTf( Simex::FileHandle *g, int channels, int startframe, int endframe, short *sample[] )
{
	if ( SIMEXI_isbigendian() && channels == 1 )
	{
		// SDK bug: neither path checks for a short read.
		Simex::FileHandle::Read( g, &sample[0][startframe], ( endframe - startframe + 1 ) * 2 );
	}
	else
	{
		int ret = 1;
		int samplesRequested = endframe - startframe + 1;
		int numDecoded = 0;
		__int64 size = Simex::FileHandle::Len( g ) - Simex::FileHandle::Tell( g );
		if ( samplesRequested <= 0 )
			return ret;
		void *pData = Simex::Allocator::Alloc( (int)size );
		System *instance = System::GetInstance();
		instance->Lock();
		DecoderRegistry *pRegistry = instance->GetDecoderRegistry();
		DecoderRegistry::DecoderHandle handle = pRegistry->GetDecoderHandle( 'P6B0' );
		DecoderExtended *pDecoder = pRegistry->DecoderExtendedFactory( handle, channels, 1, instance );
		instance->Unlock();
		Simex::FileHandle::Read( g, pData, (int)size );
		pDecoder->Feed( pData, samplesRequested, Decoder::FEEDTYPE_NEW );
		short **output = (short **)Simex::Allocator::Alloc( channels * sizeof( short * ) );
		memset( output, 0, channels * sizeof( short * ) );
		for ( int channel = 0; channel < channels; ++channel )
			output[channel] = &sample[channel][startframe];
		numDecoded = pDecoder->Decode( output, samplesRequested );
		if ( numDecoded < samplesRequested )
		{
			SIMEXI_setlasterr( "Error decoding 16-bit samples from file." );
			ret = 0;
		}
		pDecoder->Release();
		Simex::Allocator::Free( output );
		Simex::Allocator::Free( pData );
		return ret;
	}
	return 1;
}

int simportSIGN16LIT_BLKf( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe,
	SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	int frame;
	int channel;
	unsigned char samplebytes[2];

	// Suppress the unused parameter warning for uncompressed samples.
	compstate = compstate;
	for ( channel = 0; channel < channels; ++channel )
	{
		if ( offsets[channel] )
			Simex::FileHandle::Seek( g, offsets[channel] );
		SIMEXI_skipiopheader( g, sound );
		if ( !SIMEXI_isbigendian() )
		{
			if ( !Simex::FileHandle::Read( g, &sample[channel][startframe], ( endframe - startframe + 1 ) * 2 ) )
			{
				SIMEXI_setlasterr( "Couldn't read 16-bit samples from file." );
				return 0;
			}
		}
		else
		{
			for ( frame = startframe; frame <= endframe; ++frame )
			{
				if ( !Simex::FileHandle::Read( g, samplebytes, 2 ) )
				{
					SIMEXI_setlasterr( "Couldn't read 16-bit samples from file." );
					return 0;
				}
				sample[channel][frame] = (short)Simex::FileHandle::GetI( samplebytes, 2 );
			}
		}
	}
	return 1;
}

int simportSIGN16LIT_INTf( Simex::FileHandle *g, int channels, int startframe, int endframe,
	SCOMPSTATE *compstate[], short *sample[] )
{
	int frame;
	int channel;
	unsigned char samplebytes[2];

	// Suppress the unused parameter warning for uncompressed samples.
	compstate = compstate;
	for ( frame = startframe; frame <= endframe; ++frame )
	{
		for ( channel = 0; channel < channels; ++channel )
		{
			if ( !Simex::FileHandle::Read( g, samplebytes, 2 ) )
			{
				SIMEXI_setlasterr( "Couldn't read 16-bit samples from file." );
				return 0;
			}
			sample[channel][frame] = (short)Simex::FileHandle::GetI( samplebytes, 2 );
		}
		if ( !( frame & 0xfff ) )
		{
			float percent = frame * 100.0f / endframe;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return 1;
}

int simportSIGN8_BLKf( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe,
	SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	int frame;
	int channel;
	char data8;

	// Suppress the unused parameter warning for uncompressed samples.
	compstate = compstate;
	for ( channel = 0; channel < channels; ++channel )
	{
		if ( offsets[channel] )
			Simex::FileHandle::Seek( g, offsets[channel] );
		SIMEXI_skipiopheader( g, sound );
		for ( frame = startframe; frame <= endframe; ++frame )
		{
			if ( !Simex::FileHandle::Read( g, &data8, 1 ) )
			{
				SIMEXI_setlasterr( "Couldn't read 8-bit samples from file." );
				return 0;
			}
			sample[channel][frame] = (short)( data8 << 8 );
		}
	}
	return 1;
}

int simportSIGN8_INTf( Simex::FileHandle *g, int channels, int startframe, int endframe,
	SCOMPSTATE *compstate[], short *sample[] )
{
	int frame;
	int channel;
	char data8;

	// Suppress the unused parameter warning for uncompressed samples.
	compstate = compstate;
	for ( frame = startframe; frame <= endframe; ++frame )
	{
		for ( channel = 0; channel < channels; ++channel )
		{
			if ( !Simex::FileHandle::Read( g, &data8, 1 ) )
			{
				SIMEXI_setlasterr( "Couldn't read 8-bit samples from file." );
				return 0;
			}
			sample[channel][frame] = (short)( data8 << 8 );
		}
		if ( !( frame & 0xfff ) )
		{
			float percent = frame * 100.0f / endframe;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return 1;
}

int simportUNSIGN8_INTf( Simex::FileHandle *g, int channels, int startframe, int endframe,
	SCOMPSTATE *compstate[], short *sample[] )
{
	int frame;
	int channel;
	char data8;

	// Suppress the unused parameter warning for uncompressed samples.
	compstate = compstate;
	for ( frame = startframe; frame <= endframe; ++frame )
	{
		for ( channel = 0; channel < channels; ++channel )
		{
			if ( !Simex::FileHandle::Read( g, &data8, 1 ) )
			{
				SIMEXI_setlasterr( "Couldn't read 8-bit samples from file." );
				return 0;
			}
			sample[channel][frame] = (short)( ( data8 - 128 ) << 8 );
		}
		if ( !( frame & 0xfff ) )
		{
			float percent = frame * 100.0f / endframe;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return 1;
}

int simportEAXA_helper( Simex::FileHandle *g, short *sample[], SIMEX::CEAXABLKDec *decoder, int channel, int *frame, __int64 *offset, int remaining )
{
	unsigned char data[5 + 28 * 2];
	SIMEX::XA16STATE decoderstate;
	unsigned int size, i;
	short *sampleptr;
	int count;

	while ( remaining > 0 )
	{
		if ( !Simex::FileHandle::Read( g, data, 1 ) )
		{
			SIMEXI_setlasterr( "Couldn't read XA special block." );
			return 0;
		}
		if ( data[0] == 0xee )
		{
			Simex::FileHandle::Seek( g, *offset );
			if ( !Simex::FileHandle::Read( g, data, 5 ) )
			{
				SIMEXI_setlasterr( "Couldn't read XA special block." );
				return 0;
			}
			*offset = Simex::FileHandle::Tell( g );
			sampleptr = (short *)&data[1];
			decoderstate.sample1 = (short)Simex::FileHandle::GetM( sampleptr, 2 );
			sampleptr = (short *)&data[3];
			decoderstate.sample2 = (short)Simex::FileHandle::GetM( sampleptr, 2 );
			decoder->SetState( &decoderstate );
			if ( remaining >= 28 )
				size = 28;
			else
				size = remaining;
			if ( !Simex::FileHandle::Read( g, &data[5], size * 2 ) )
			{
				SIMEXI_setlasterr( "Couldn't read XA special block." );
				return 0;
			}
			*offset = Simex::FileHandle::Tell( g );
			sampleptr = (short *)&data[5];
			for ( i = 0; i < size; ++i )
			{
				sample[channel][*frame] = (short)Simex::FileHandle::GetM( sampleptr, 2 );
				++*frame;
				++sampleptr;
			}
			remaining -= 28;
		}
		else
		{
			Simex::FileHandle::Seek( g, *offset );
			if ( !Simex::FileHandle::Read( g, data, 15 ) )
			{
				SIMEXI_setlasterr( "Couldn't read XA samples." );
				return 0;
			}
			*offset = Simex::FileHandle::Tell( g );
			if ( remaining >= 28 )
			{
				decoder->Feed( data, 56, 28 );
				sampleptr = &sample[channel][*frame];
				decoder->Decode( &sampleptr, 28 );
				*frame += 28;
			}
			else
			{
				count = remaining;
				decoder->Feed( data, count * 2, count );
				sampleptr = &sample[channel][*frame];
				decoder->Decode( &sampleptr, count );
				*frame += remaining;
			}
			remaining -= 28;
		}
	}
	return 1;
}

// SDK bug: the XA, GCADPCM and Xbox ADPCM readers leak the decoder on a read error.
int simportEAXA_BLKf( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	int count;
	short *sampleptr;
	__int64 fileoffset;
	unsigned char input[15];
	int error;
	__int64 filebase = 0;
	int remaining;
	SIMEX::CEAXABLKDec *pDecoder;
	int ch;
	int destframe;
	SIMEX::XA16STATE xastate;

	for ( ch = 0; ch < channels; ++ch )
	{
		if ( offsets[ch] )
			Simex::FileHandle::Seek( g, offsets[ch] );
		SIMEXI_skipiopheader( g, sound );
		if ( startframe <= 0 )
			pDecoder = new SIMEX::CEAXABLKDec;
		else
			pDecoder = (SIMEX::CEAXABLKDec *)compstate[ch]->decoder;
		remaining = endframe - startframe + 1;
		destframe = startframe;
		if ( !sound->codecversion || ( sound->codecversion == 1 && ( sound->playloc & SIMEX_PLAYLOC_IOPCPU ) ) )
		{
			xastate.sample1 = (short)compstate[ch]->history1;
			xastate.sample2 = (short)compstate[ch]->history2;
			pDecoder->SetState( &xastate );
			while ( remaining > 0 )
			{
				if ( !Simex::FileHandle::Read( g, input, 15 ) )
				{
					SIMEXI_setlasterr( "Couldn't read XA samples." );
					return 0;
				}
				if ( remaining >= 28 )
				{
					pDecoder->Feed( input, 56, 28 );
					sampleptr = &sample[ch][destframe];
					pDecoder->Decode( &sampleptr, 28 );
					destframe += 28;
				}
				else
				{
					count = remaining;
					pDecoder->Feed( input, count * 2, count );
					sampleptr = &sample[ch][destframe];
					pDecoder->Decode( &sampleptr, count );
					destframe += remaining;
				}
				remaining -= 28;
			}
		}
		else
		{
			if ( compstate[0]->streamed )
				Simex::FileHandle::Seek( g, offsets[ch] - 4 );
			fileoffset = Simex::FileHandle::Tell( g );
			if ( !ch )
				filebase = Simex::FileHandle::Tell( g );
			if ( sound->loopend >= 0 )
			{
				remaining = sound->loopstart + 1;
				error = simportEAXA_helper( g, sample, pDecoder, ch, &destframe, &fileoffset, remaining );
				if ( error <= 0 )
					return error;
				Simex::FileHandle::Seek( g, compstate[ch]->loopoffset + filebase );
				fileoffset = Simex::FileHandle::Tell( g );
				remaining = sound->loopend - sound->loopstart + 1;
				error = simportEAXA_helper( g, sample, pDecoder, ch, &destframe, &fileoffset, remaining );
				if ( error <= 0 )
					return error;
			}
			else
			{
				error = simportEAXA_helper( g, sample, pDecoder, ch, &destframe, &fileoffset, remaining );
				if ( error <= 0 )
					return error;
			}
		}
		xastate = pDecoder->GetState();
		compstate[ch]->history1 = xastate.sample1;
		compstate[ch]->history2 = xastate.sample2;
		if ( destframe >= sound->numsamples )
			delete pDecoder;
		else
			compstate[ch]->decoder = pDecoder;
	}
	return 1;
}

int sdecodecdxa( int *history2, int *history1, unsigned char *data, short *output );
int decodemv( int samples, int *history1, int *history2, unsigned char *data, short *output, int *loopstart, int *loopend );
int sdecodedvi( int code, SCOMPSTATE *state );

int simportmcdxaf( Simex::FileHandle *g, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[] )
{
	unsigned char *xa = NULL;
	unsigned char *sector = NULL;
	int success = -1;
	int offset;
	int frame;
	int index;
	int sampleindex = endframe;

	if ( sampleindex % 4032 )
		sampleindex += 4032;
	sampleindex = sampleindex / 4032 * 4032;
	xa = (unsigned char *)Simex::Allocator::Alloc( 2304 );
	if ( !xa )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for XA decompression." );
		success = 0;
		goto cleanup;
	}
	sector = (unsigned char *)Simex::Allocator::Alloc( 2336 );
	if ( !sector )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for XA decompression." );
		success = 0;
		goto cleanup;
	}
	for ( frame = startframe; frame < sampleindex; frame += 4032 )
	{
		if ( !Simex::FileHandle::Read( g, sector, 2336 ) )
		{
			SIMEXI_setlasterr( "Couldn't read XA samples." );
			success = 0;
			goto cleanup;
		}
		sunwindCDXAsector( sector, xa );
		for ( index = frame, offset = 0; index < frame + 4032; index += 28, offset += 16 )
		{
			sdecodecdxa( &compstate[0]->history2, &compstate[0]->history1, &xa[offset], &sample[0][index] );
		}
	}
cleanup:
	if ( xa )
		Simex::Allocator::Free( xa );
	if ( sector )
		Simex::Allocator::Free( sector );
	return success;
}

int simportscdxaf( Simex::FileHandle *g, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[] )
{
	unsigned char *xa = NULL;
	unsigned char *sector = NULL;
	int success = -1;
	int offset;
	int frame;
	int index;
	int sampleindex = endframe;

	if ( sampleindex % 2016 )
		sampleindex += 2016;
	sampleindex = sampleindex / 2016 * 2016;
	xa = (unsigned char *)Simex::Allocator::Alloc( 2304 );
	if ( !xa )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for XA decompression." );
		success = 0;
		goto cleanup;
	}
	sector = (unsigned char *)Simex::Allocator::Alloc( 2336 );
	if ( !sector )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for XA decompression." );
		success = 0;
		goto cleanup;
	}
	for ( frame = startframe; frame < sampleindex; frame += 2016 )
	{
		if ( !Simex::FileHandle::Read( g, sector, 2336 ) )
		{
			SIMEXI_setlasterr( "Couldn't read XA samples." );
			success = 0;
			goto cleanup;
		}
		sunwindCDXAsector( sector, xa );
		for ( index = frame, offset = 0; index < frame + 2016; index += 28, offset += 32 )
		{
			sdecodecdxa( &compstate[0]->history2, &compstate[0]->history1, &xa[offset], &sample[0][index] );
			sdecodecdxa( &compstate[1]->history2, &compstate[1]->history1, &xa[offset + 16], &sample[1][index] );
		}
	}
cleanup:
	if ( xa )
		Simex::Allocator::Free( xa );
	if ( sector )
		Simex::Allocator::Free( sector );
	return success;
}

int simportVAG_BLKf( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[] )
{
	unsigned char vagdata[16];
	int decoded, left;
	int channel, last1, last2;
	int loopStart, loopEnd;
	short samples16[28];
	int frame;

	for ( channel = 0; channel < channels; ++channel )
	{
		if ( offsets[channel] )
			Simex::FileHandle::Seek( g, offsets[channel] );
		loopStart = compstate[channel]->loopstart;
		loopEnd = compstate[channel]->loopend;
		left = endframe - startframe + 1;
		frame = startframe;
		last1 = compstate[channel]->history1;
		last2 = compstate[channel]->history2;
		while ( left > 0 )
		{
			if ( !Simex::FileHandle::Read( g, vagdata, 16 ) )
			{
				SIMEXI_setlasterr( "Couldn't read VAG samples." );
				return 0;
			}
			if ( left >= 28 )
			{
				decodemv( 28, &last1, &last2, vagdata, &sample[channel][frame], &loopStart, &loopEnd );
				decoded = 28;
			}
			else
			{
				decodemv( left, &last1, &last2, vagdata, samples16, &loopStart, &loopEnd );
				memcpy( &sample[channel][frame], samples16, left * 2 );
				decoded = left;
			}
			if ( loopStart >= 0 && compstate[0]->loopstart < 0 )
				compstate[0]->loopstart = frame + loopStart;
			if ( loopEnd >= 0 && compstate[0]->loopend < 0 )
				compstate[0]->loopend = frame + loopEnd - 1;
			frame += decoded;
			left -= 28;
		}
		compstate[channel]->history1 = last1;
		compstate[channel]->history2 = last2;
	}
	return 1;
}

int simpGCADPCM( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	int count;
	short *sampleptr;
	unsigned char input[8];
	int remaining;
	SIMEX::CGCADPCMDec *pDecoder;
	short out[16];
	int ch;
	int pos;

	for ( ch = 0; ch < channels; ++ch )
	{
		if ( offsets[ch] )
			Simex::FileHandle::Seek( g, offsets[ch] );
		if ( startframe <= 0 )
		{
			pDecoder = new SIMEX::CGCADPCMDec;
			pDecoder->SetTable( (short *)sound->codebook[ch] );
		}
		else
			pDecoder = (SIMEX::CGCADPCMDec *)compstate[ch]->decoder;
		remaining = endframe - startframe + 1;
		pos = startframe;
		while ( remaining > 0 )
		{
			if ( !Simex::FileHandle::Read( g, input, 8 ) )
			{
				SIMEXI_setlasterr( "Couldn't read GCADPCM samples." );
				return 0;
			}
			if ( remaining >= 14 )
			{
				count = 14;
				pDecoder->Feed( input, count << 1, count );
				sampleptr = &sample[ch][pos];
				pDecoder->Decode( &sampleptr, count );
				pos += 14;
			}
			else
			{
				count = remaining;
				pDecoder->Feed( input, count << 1, count );
				sampleptr = out;
				pDecoder->Decode( &sampleptr, count );
				memcpy( &sample[ch][pos], out, count * 2 );
				pos += remaining;
			}
			remaining -= 14;
		}
		if ( pos >= sound->numsamples )
			delete pDecoder;
		else
			compstate[ch]->decoder = pDecoder;
	}
	return 1;
}

int simportXBOXADPCMf( Simex::FileHandle *g, __int64 offsets[], int startframedisk, int startframe, int numframes, int channels,
	int samplerep, int param, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	short *sampleptr;
	unsigned char input[36];
	int left, channel;
	short samples16[64];
	SIMEX::CXboxADPCMDecS16 *pDecoder;
	int frame;

	for ( channel = 0; channel < channels; ++channel )
	{
		if ( offsets[channel] )
			Simex::FileHandle::Seek( g, offsets[channel] );
		left = numframes;
		frame = startframe;
		pDecoder = new SIMEX::CXboxADPCMDecS16;
		while ( left > 0 )
		{
			if ( !Simex::FileHandle::Read( g, input, 36 ) )
			{
				SIMEXI_setlasterr( "Couldn't read XBOXADPCM samples." );
				return 0;
			}
			pDecoder->Feed( input, 36 );
			sampleptr = samples16;
			pDecoder->Decode( &sampleptr, 64 );
			if ( left >= 64 )
				memcpy( &sample[channel][frame], samples16, sizeof( samples16 ) );
			else
				memcpy( &sample[channel][frame], samples16, left * 2 );
			frame += 64;
			left -= 64;
		}
		delete pDecoder;
	}
	return 1;
}

int simportmdvif( Simex::FileHandle *g, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[] )
{
	int nibble;
	char input[512];
	int finalframe;
	int remaining;
	int bytes;
	int done = 0;
	int pos;

	while ( !done )
	{
		remaining = endframe - startframe + 1;
		if ( remaining > 1024 )
		{
			remaining = 1024;
			bytes = 512;
		}
		else
		{
			done = 1;
			bytes = remaining >> 1;
			if ( remaining % 2 )
				++bytes;
		}
		if ( !Simex::FileHandle::Read( g, input, bytes ) )
		{
			SIMEXI_setlasterr( "Couldn't read DVI samples." );
			return 0;
		}
		if ( done )
		{
			pos = 0;
			while ( startframe <= endframe )
			{
				nibble = input[pos >> 1];
				if ( startframe & 1 )
					nibble &= 0xf;
				else
					nibble >>= 4;
				sample[0][startframe] = (short)sdecodedvi( nibble, compstate[0] );
				++startframe;
				++pos;
			}
		}
		else
		{
			finalframe = startframe + 1024;
			pos = 0;
			while ( startframe < finalframe )
			{
				nibble = input[pos >> 1];
				if ( startframe & 1 )
					nibble &= 0xf;
				else
					nibble >>= 4;
				sample[0][startframe] = (short)sdecodedvi( nibble, compstate[0] );
				++startframe;
				++pos;
			}
		}
	}
	return 1;
}

int simportsdviif( Simex::FileHandle *g, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[] )
{
	char input[512];
	int finalframe;
	int remaining;
	int done = 0;
	int pos;

	while ( !done )
	{
		remaining = endframe - startframe + 1;
		if ( remaining > 512 )
		{
			remaining = 512;
		}
		else
		{
			done = 1;
		}
		if ( !Simex::FileHandle::Read( g, input, remaining ) )
		{
			SIMEXI_setlasterr( "Couldn't read DVI samples." );
			return 0;
		}
		if ( done )
		{
			pos = 0;
			while ( startframe <= endframe )
			{
				sample[0][startframe] = (short)sdecodedvi( input[pos] >> 4, compstate[0] );
				sample[1][startframe] = (short)sdecodedvi( input[pos] & 0xf, compstate[1] );
				++startframe;
				++pos;
			}
		}
		else
		{
			finalframe = startframe + 512;
			pos = 0;
			while ( startframe < finalframe )
			{
				sample[0][startframe] = (short)sdecodedvi( input[pos] >> 4, compstate[0] );
				sample[1][startframe] = (short)sdecodedvi( input[pos] & 0xf, compstate[1] );
				++startframe;
				++pos;
			}
		}
	}
	return 1;
}

int simportMT_BLKf( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	int inputsize, numsamples;
	unsigned char *input;
	SIMEX::MTFSTATE mtState;
	int channel, loopframes;
	SIMEX::CMTBLKDec *pDecoder;
	int frame;
	short *out;

	for ( channel = 0; channel < channels; ++channel )
	{
		frame = startframe;
		if ( offsets[channel] )
			Simex::FileHandle::Seek( g, offsets[channel] );
		numsamples = endframe - frame + 1;
		if ( !frame )
		{
			compstate[channel]->fileoffset = (int)Simex::FileHandle::Tell( g );
			compstate[channel]->Unknown0030 = 0;
		}
		if ( compstate[channel]->fileoffset != (int)Simex::FileHandle::Tell( g ) )
			compstate[channel]->fileoffset = (int)Simex::FileHandle::Tell( g );
		inputsize = (int)( Simex::FileHandle::Len( g ) - compstate[channel]->fileoffset );
		Simex::FileHandle::Seek( g, compstate[channel]->fileoffset );
		input = (unsigned char *)Simex::Allocator::Alloc( inputsize );
		if ( !input )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory for Micro-talk buffer." );
			return 0;
		}
		if ( !Simex::FileHandle::Read( g, input, inputsize ) )
		{
			SIMEXI_setlasterr( "Couldn't read Micro-talk samples." );
			Simex::Allocator::Free( input );
			return 0;
		}
		if ( compstate[channel]->loopend >= 0 )
		{
			pDecoder = new SIMEX::CMTBLKDec;
			mtState = pDecoder->GetState();
			mtState.doWholeInit = 1;
			pDecoder->SetState( &mtState, 0 );
			loopframes = compstate[channel]->loopstart;
			pDecoder->Feed( input, loopframes * 2, loopframes );
			out = &sample[channel][frame];
			pDecoder->Decode( &out, loopframes );
			mtState.bufframes = 0;
			mtState.shiftreg = 0;
			mtState.doWholeInit = 1;
			pDecoder->SetState( &mtState, 0 );
			loopframes = compstate[channel]->loopend - compstate[channel]->loopstart + 1;
			pDecoder->Feed( input + compstate[channel]->loopoffset - (int)( offsets[channel] - offsets[0] ), loopframes * 2, loopframes );
			out = &sample[channel][compstate[channel]->loopstart];
			pDecoder->Decode( &out, loopframes );
			delete pDecoder;
		}
		else if ( sound->codecversion < 1 )
		{
			if ( !frame )
			{
				compstate[channel]->mtdecoder = new SIMEX::CMTBLKDec;
				pDecoder = (SIMEX::CMTBLKDec *)compstate[channel]->mtdecoder;
				mtState = pDecoder->GetState();
				mtState.doWholeInit = 1;
				pDecoder->SetState( &mtState, 0 );
				pDecoder->SetCodecVersion( sound->codecversion );
			}
			else
			{
				pDecoder = (SIMEX::CMTBLKDec *)compstate[channel]->mtdecoder;
				mtState = pDecoder->GetState();
				mtState.doWholeInit = 0;
				pDecoder->SetState( &mtState, 0 );
			}
			pDecoder->Feed( input, numsamples * 2, numsamples );
			out = &sample[channel][frame];
			pDecoder->Decode( &out, numsamples );
			if ( endframe + 1 >= sound->numsamples )
			{
				delete pDecoder;
				compstate[channel]->mtdecoder = NULL;
			}
		}
		else
		{
			if ( !frame )
			{
				compstate[channel]->mtdecoder = new SIMEX::CMTBLKDec;
				pDecoder = (SIMEX::CMTBLKDec *)compstate[channel]->mtdecoder;
				mtState = pDecoder->GetState();
				mtState.bufframes = 0;
				mtState.doWholeInit = 1;
				pDecoder->SetState( &mtState, 0 );
				pDecoder->SetCodecVersion( sound->codecversion );
			}
			else
			{
				pDecoder = (SIMEX::CMTBLKDec *)compstate[channel]->mtdecoder;
				mtState = pDecoder->GetState();
				mtState.doWholeInit = 0;
				pDecoder->SetState( &mtState, 0 );
			}
			pDecoder->Feed( input, numsamples * 2, numsamples );
			out = &sample[channel][frame];
			pDecoder->Decode( &out, numsamples );
			if ( endframe + 1 >= sound->numsamples )
			{
				delete pDecoder;
				compstate[channel]->mtdecoder = NULL;
			}
		}
		compstate[channel]->fileoffset += compstate[channel]->Unknown15DC - compstate[channel]->Unknown1038;
		Simex::Allocator::Free( input );
	}
	return 1;
}

int simportMT10_BLKf( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	return simportMT_BLKf( g, offsets, channels, startframe, endframe, compstate, sample, sound );
}

int simportMT5_BLKf( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	return simportMT_BLKf( g, offsets, channels, startframe, endframe, compstate, sample, sound );
}

int simportLAYER123f( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	unsigned char *pBuffer;
	short *sampleptr[2];
	DecoderRegistry *decoders;
	System *system;
	__int64 size;
	DecoderRegistry::DecoderHandle handle;
	int remaining;
	DecoderExtended *pDecoder;
	int samplesdecoded = 0;
	int ret = 1;

	size = Simex::FileHandle::Len( g );
	if ( channels > 2 )
	{
		SIMEXI_setlasterr( "Error decoding MPEG Layer 3 data. Only 2 channels supported at this time" );
		ret = 0;
		goto done;
	}
	pBuffer = (unsigned char *)Simex::Allocator::Alloc( (int)( size + 4608 ) );
	if ( offsets[0] )
	{
		Simex::FileHandle::Seek( g, offsets[0] );
		size -= offsets[0];
	}
	remaining = endframe - startframe + 1;
	if ( remaining <= 0 )
	{
		Simex::Allocator::Free( pBuffer );
		return ret;
	}
	system = System::GetInstance();
	system->Lock();
	decoders = system->GetDecoderRegistry();
	handle = decoders->GetDecoderHandle( 'MP30' );
	pDecoder = decoders->DecoderExtendedFactory( handle, channels, 1, system );
	system->Unlock();
	Simex::FileHandle::Read( g, pBuffer, (int)size );
	pDecoder->Feed( pBuffer, remaining, Decoder::FEEDTYPE_NEW );
	sampleptr[0] = &sample[0][startframe];
	if ( sound->channels == 2 )
		sampleptr[1] = &sample[1][startframe];
	samplesdecoded = pDecoder->Decode( sampleptr, remaining );
	if ( samplesdecoded < remaining )
	{
		// SDK bug: the decoder and its input buffer leak on a decode error.
		SIMEXI_setlasterr( "Error decoding MPEG Layer 123 data." );
		ret = 0;
		goto done;
	}
	pDecoder->Release();
	Simex::Allocator::Free( pBuffer );
done:
	return ret;
}

int simportEALAYER3( Simex::FileHandle *g, __int64 offsets[], int channels, int startframe, int endframe, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	int inputsize, numsamples;
	int numStreams;
	unsigned char *input;
	int channel, loopframes;
	short *psample[2];
	SIMEX::CEALayer3DecS16 *pDecoder;
	unsigned char *loopdata;

	if ( channels <= 2 )
		numStreams = 1;
	else
		numStreams = channels;
	for ( channel = 0; channel < numStreams; ++channel )
	{
		if ( offsets[channel] )
			Simex::FileHandle::Seek( g, offsets[channel] );
		numsamples = endframe - startframe + 1;
		if ( !startframe )
		{
			compstate[channel]->fileoffset = (int)Simex::FileHandle::Tell( g );
			compstate[channel]->Unknown0030 = 0;
		}
		if ( compstate[channel]->fileoffset != (int)Simex::FileHandle::Tell( g ) )
			compstate[channel]->fileoffset = (int)Simex::FileHandle::Tell( g );
		inputsize = (int)( Simex::FileHandle::Len( g ) - compstate[channel]->fileoffset );
		Simex::FileHandle::Seek( g, compstate[channel]->fileoffset );
		input = (unsigned char *)Simex::Allocator::Alloc( inputsize );
		if ( !input )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory for EALayer3 buffer." );
			return 0;
		}
		if ( !Simex::FileHandle::Read( g, input, inputsize ) )
		{
			SIMEXI_setlasterr( "Couldn't read EALayer3 samples." );
			Simex::Allocator::Free( input );
			return 0;
		}
		if ( !startframe )
		{
			compstate[channel]->ealayer3decoder = new SIMEX::CEALayer3DecS16;
			( (SIMEX::CEALayer3DecS16 *)compstate[channel]->ealayer3decoder )->Reset();
			compstate[channel]->decodedframes = 0;
		}
		pDecoder = (SIMEX::CEALayer3DecS16 *)compstate[channel]->ealayer3decoder;
		if ( compstate[0]->streamed )
		{
			pDecoder->Feed( input, inputsize, numsamples );
			if ( channels == 2 )
			{
				psample[0] = &sample[0][startframe];
				psample[1] = &sample[1][startframe];
			}
			else
			{
				psample[0] = &sample[channel][startframe];
				psample[1] = NULL;
			}
			compstate[channel]->decodedframes = pDecoder->Decode( psample, numsamples );
		}
		else if ( compstate[channel]->loopend >= 0 )
		{
			loopframes = compstate[channel]->loopstart;
			pDecoder->Feed( input, INT_MAX, loopframes );
			if ( channels == 2 )
			{
				psample[0] = &sample[0][compstate[channel]->decodedframes];
				psample[1] = &sample[1][compstate[channel]->decodedframes];
			}
			else
			{
				psample[0] = &sample[channel][compstate[channel]->decodedframes];
				psample[1] = NULL;
			}
			compstate[channel]->decodedframes = pDecoder->Decode( psample, loopframes );
			loopdata = input + ( compstate[channel]->loopoffset - ( offsets[channel] - offsets[0] ) );
			loopframes = compstate[channel]->loopend - compstate[channel]->loopstart + 1;
			pDecoder->Reset();
			pDecoder->Feed( loopdata, INT_MAX, loopframes );
			if ( channels == 2 )
			{
				psample[0] = &sample[0][compstate[channel]->decodedframes];
				psample[1] = &sample[1][compstate[channel]->decodedframes];
			}
			else
			{
				psample[0] = &sample[channel][compstate[channel]->decodedframes];
				psample[1] = NULL;
			}
			compstate[channel]->decodedframes += pDecoder->Decode( psample, loopframes );
		}
		else
		{
			pDecoder->Feed( input, INT_MAX, numsamples );
			if ( channels == 2 )
			{
				psample[0] = &sample[0][compstate[channel]->decodedframes];
				psample[1] = &sample[1][compstate[channel]->decodedframes];
			}
			else
			{
				psample[0] = &sample[channel][compstate[channel]->decodedframes];
				psample[1] = NULL;
			}
			compstate[channel]->decodedframes = pDecoder->Decode( psample, numsamples );
		}
		Simex::Allocator::Free( input );
		if ( endframe + 1 >= sound->numsamples )
			delete pDecoder;
	}
	return 1;
}

typedef int ( *SIMPORTFN )( Simex::FileHandle *g, __int64 offsets[], int startframedisk, int startframe, int numframes, int channels,
	int samplerep, int param, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound );

SIMPORTFN simeximportfn[SIMEX_NUMSAMPLEREPS] =
{
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	simportSIGN24LIT_INTf,
	simportXBOXADPCMf,
	simportSIGN24BIG_INTf
};

int SIMEXI_importsamples( Simex::FileHandle *g, __int64 offsets[], int startframedisk, int startframe, int numframes, int channels,
	int samplerep, int param, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound )
{
	int endframe, fileoffset;

	SIMEXI_vectorCODA();
	endframe = startframe + numframes - 1;
	// SDK bug: a single sample at the start of the sound is skipped.
	if ( endframe <= 0 )
		return 1;
	if ( startframedisk )
	{
		if ( samplerep != SIMEX_S24B_INT && samplerep != SIMEX_S16B_INT && samplerep != SIMEX_S8_INT )
		{
			SIMEXI_setlasterr( "Unsupported sample representation for computing startframedisk." );
			return 0;
		}
		fileoffset = startframedisk * channels;
		if ( samplerep == SIMEX_S16B_INT )
			fileoffset *= 2;
		else if ( samplerep == SIMEX_S24B_INT )
			fileoffset *= 3;
		offsets[0] += fileoffset;
	}
	Simex::FileHandle::Seek( g, offsets[0] );
	if ( samplerep == SIMEX_S16B_BLK )
		return simportSIGN16BIG_BLKf( g, offsets, channels, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_S16B_INT )
		return simportSIGN16BIG_INTf( g, channels, startframe, endframe, sample );
	else if ( samplerep == SIMEX_S16L_BLK )
		return simportSIGN16LIT_BLKf( g, offsets, channels, startframe, endframe, compstate, sample, sound );
	else if ( samplerep == SIMEX_S16L_INT )
		return simportSIGN16LIT_INTf( g, channels, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_S8_BLK )
		return simportSIGN8_BLKf( g, offsets, channels, startframe, endframe, compstate, sample, sound );
	else if ( samplerep == SIMEX_S8_INT )
		return simportSIGN8_INTf( g, channels, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_U8_INT )
		return simportUNSIGN8_INTf( g, channels, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_EAXA_BLK )
		return simportEAXA_BLKf( g, offsets, channels, startframe, endframe, compstate, sample, sound );
	else if ( samplerep == SIMEX_VAG_BLK )
		return simportVAG_BLKf( g, offsets, channels, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_CDXA_INT && channels == 1 )
		return simportmcdxaf( g, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_CDXA_INT && channels == 2 )
		return simportscdxaf( g, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_DVI_INT && channels == 1 )
		return simportmdvif( g, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_DVI_INT && channels == 2 )
		return simportsdviif( g, startframe, endframe, compstate, sample );
	else if ( samplerep == SIMEX_GCADPCM )
		return simpGCADPCM( g, offsets, channels, startframe, endframe, compstate, sample, sound );
	else if ( samplerep == SIMEX_MT_BLK )
		return simportMT10_BLKf( g, offsets, channels, startframe, endframe, compstate, sample, sound );
	else if ( samplerep == SIMEX_MT5_BLK )
		return simportMT5_BLKf( g, offsets, channels, startframe, endframe, compstate, sample, sound );
	else if ( samplerep == SIMEX_LAYER3 )
		return simportLAYER123f( g, offsets, channels, startframe, endframe, compstate, sample, sound );
	else if ( samplerep == SIMEX_EALAYER3 )
		return simportEALAYER3( g, offsets, channels, startframe, endframe, compstate, sample, sound );
	else if ( simeximportfn[samplerep] )
		return simeximportfn[samplerep]( g, offsets, startframedisk, startframe, numframes, channels, samplerep, param, compstate, sample, sound );
	else
	{
		SIMEXI_setlasterr( "Unsupported sample import format." );
		return 0;
	}
}

int SIMEXI_exportmemneeded( int numsamples, SSOUND *sound )
{
	int header = 0;

	if ( sound->playloc & SIMEX_PLAYLOC_IOPCPU )
		header = sound->channels * 20;
	if ( sound->samplerep == SIMEX_S16L_INT || sound->samplerep == SIMEX_S16B_INT ||
		sound->samplerep == SIMEX_S16L_BLK || sound->samplerep == SIMEX_S16B_BLK )
		return numsamples * sound->channels * 2 + header;
	if ( sound->samplerep == SIMEX_S8_INT || sound->samplerep == SIMEX_S8_BLK || sound->samplerep == SIMEX_U8_INT )
		return numsamples * sound->channels + header;
	// SDK bug: the 8-bit test is repeated and the 24-bit formats are missing.
	if ( sound->samplerep == SIMEX_S8_INT || sound->samplerep == SIMEX_S8_BLK || sound->samplerep == SIMEX_U8_INT )
		return numsamples * sound->channels + header;
	if ( sound->samplerep == SIMEX_EAXA_BLK )
	{
		if ( numsamples % 28 )
			numsamples += 28 - numsamples % 28;
		return header + ( numsamples * 15 / 28 ) * sound->channels + 3000;
	}
	if ( sound->samplerep == SIMEX_VAG_BLK )
	{
		if ( numsamples % 28 )
			numsamples += 28 - numsamples % 28;
		numsamples += 56;
		return header + ( numsamples * 4 / 7 ) * sound->channels + 1024;
	}
	if ( sound->samplerep == SIMEX_GCADPCM )
	{
		if ( numsamples % 14 )
			numsamples += 14 - numsamples % 14;
		return header + ( numsamples * 8 / 14 ) * sound->channels + 1024;
	}
	if ( sound->samplerep == SIMEX_XBOXADPCM )
	{
		if ( numsamples % 64 )
			numsamples += 64 - numsamples % 64;
		return ( numsamples * 36 / 64 ) * sound->channels + 1024;
	}
	if ( sound->samplerep == SIMEX_MT_BLK )
		return header + (int)( numsamples * sound->channels / 2.5 ) + 12288;
	if ( sound->samplerep == SIMEX_MT5_BLK )
		return header + (int)( numsamples * sound->channels / 1.25 ) + 3072;
	if ( sound->samplerep == SIMEX_DVI_INT )
	{
		if ( sound->channels == 1 && numsamples % 2 )
			++numsamples;
		return header + numsamples * sound->channels / 2 + 1024;
	}
	if ( sound->samplerep == SIMEX_LAYER1 || sound->samplerep == SIMEX_LAYER2 || sound->samplerep == SIMEX_LAYER3 )
		return header + numsamples * 3 + 5120;
	if ( sound->samplerep == SIMEX_EALAYER3 )
		return header + numsamples * sound->channels * 3 + 5120;
	if ( sound->samplerep == SIMEX_ATRAC3_INT || sound->samplerep == SIMEX_ATRAC3PLUS_INT )
		return header + numsamples * 2 * sound->channels + 4096;
	SIMEXI_setlasterr( "Unsupported compression type in memory exporter." );
	return 0;
}

int sexpSIGN16LIT_INT( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	unsigned char value[2];
	int channel, frame;

	// These formats need no offsets, compression state or version.
	offsets = offsets;
	compstate = compstate;
	version = version;
	for ( frame = startframe; frame <= endframe; ++frame )
	{
		for ( channel = 0; channel < sound->channels; ++channel )
		{
			Simex::FileHandle::PutI( value, sound->sample[channel][frame], 2 );
			SIMEXI_streamwrite( stream, value, 2 );
		}
		if ( !( frame & 0xffff ) )
		{
			float percent = frame * 100.0f / sound->numsamples;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return -1;
}

int sexpSIGN16BIG_INT( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	unsigned char value[2];
	int channel, frame;

	// These formats need no offsets, compression state or version.
	offsets = offsets;
	compstate = compstate;
	version = version;
	for ( frame = startframe; frame <= endframe; ++frame )
	{
		for ( channel = 0; channel < sound->channels; ++channel )
		{
			Simex::FileHandle::PutM( value, sound->sample[channel][frame], 2 );
			SIMEXI_streamwrite( stream, value, 2 );
		}
		if ( !( frame & 0xffff ) )
		{
			float percent = frame * 100.0f / sound->numsamples;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return -1;
}

int sexpSIGN8_INT( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	char value;
	int channel, frame;

	// These formats need no offsets, compression state or version.
	offsets = offsets;
	compstate = compstate;
	version = version;
	for ( frame = startframe; frame <= endframe; ++frame )
	{
		for ( channel = 0; channel < sound->channels; ++channel )
		{
			value = (char)( sound->sample[channel][frame] >> 8 );
			SIMEXI_streamwrite( stream, &value, 1 );
		}
		if ( !( frame & 0xffff ) )
		{
			float percent = frame * 100.0f / sound->numsamples;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return -1;
}

int write_special_MT_BLK( SSTREAM *stream, SSOUND *sound, int channel, int startframe, int samples, int sampleoffset, short *decoded, int mode )
{
	short value;
	int numframes = samples;
	int fadesamples = numframes / 2;
	unsigned char pcmblock[4 + 432 * 2];
	int fadecount;
	unsigned char *pOut;
	int offset = sampleoffset;
	int pos;

	pOut = pcmblock;
	Simex::FileHandle::PutM( pOut, offset, 2 );
	pOut += 2;
	Simex::FileHandle::PutM( pOut, numframes, 2 );
	pOut += 2;
	if ( mode == 0 )
	{
		for ( pos = 0; pos < fadesamples; ++pos )
		{
			value = (short)( decoded[pos] * ( (float)fadesamples - pos ) / fadesamples );
			decoded[pos] = (short)( sound->sample[channel][startframe + offset + pos] * (float)pos / fadesamples );
			value = value + decoded[pos];
			Simex::FileHandle::PutM( pOut, value, 2 );
			pOut += 2;
		}
		for ( pos = fadesamples; pos < numframes; ++pos )
		{
			Simex::FileHandle::PutM( pOut, sound->sample[channel][startframe + offset + pos], 2 );
			pOut += 2;
		}
	}
	else if ( mode == 1 )
	{
		for ( pos = 0; pos < fadesamples; ++pos )
		{
			Simex::FileHandle::PutM( pOut, sound->sample[channel][startframe + offset + pos], 2 );
			pOut += 2;
		}
		fadecount = 0;
		for ( pos = fadesamples; pos < numframes; ++pos )
		{
			value = (short)( sound->sample[channel][startframe + offset + pos] * ( (float)fadesamples - fadecount ) / fadesamples );
			decoded[pos] = (short)( decoded[pos] * (float)fadecount / fadesamples );
			value = value + decoded[pos];
			Simex::FileHandle::PutM( pOut, value, 2 );
			++fadecount;
			pOut += 2;
		}
	}
	else
	{
		for ( pos = 0; pos < numframes; ++pos )
		{
			Simex::FileHandle::PutM( pOut, sound->sample[channel][startframe + offset + pos], 2 );
			pOut += 2;
		}
	}
	SIMEXI_streamwrite( stream, pcmblock, numframes * 2 + 4 );
	return numframes * 2 + 4;
}

int writeMT_BLK( SSTREAM *stream, int startframe, int numframes, int channel, SSOUND *sound, SCOMPSTATE *state, int version, int mode )
{
	int first, extra, outputbytes;
	short output[432];
	char code;
	SIMEX::MTFSTATE mtstate;
	int frames, index;
	short *channels[2];
	SIMEX::CMTBLKDec *pDecoder;
	char padding;
	short lastblock[432];
	char buffer[432];
	int frame;

	first = startframe;
	frame = startframe;
	outputbytes = 0;
	pDecoder = new SIMEX::CMTBLKDec;
	mtstate = pDecoder->GetState();
	mtstate.doWholeInit = 1;
	pDecoder->SetState( &mtstate, 0 );
	if ( version & 0x40 )
	{
		if ( !frame )
			code = 1;
		else
			code = 0;
		SIMEXI_streamwrite( stream, &code, 1 );
		++outputbytes;
	}
	buffer[0] = 0;
	if ( ( state->streamed && !frame ) || !state->streamed )
	{
		if ( mode == 1 )
			utalkencodeinit( 1, (UTPROFILE *)&utprofile_10to1, &buffer[1], &state->mtencoder );
		else
			utalkencodeinit( 0, (UTPROFILE *)&utprofile_5to1, &buffer[1], &state->mtencoder );
	}
	while ( frame + 432 <= first + numframes )
	{
		utalkencode( &sound->sample[channel][frame], &state->mtencoder );
		if ( state->mtencoder.bitcount > 0 )
		{
			buffer[state->mtencoder.bytes + 1] = (char)state->mtencoder.bits;
			state->mtencoder.bits = 0;
			state->mtencoder.bitcount = 0;
			padding = 1;
		}
		else
			padding = 0;

		pDecoder->Feed( buffer, 864, 432 );
		channels[0] = output;
		pDecoder->Decode( channels, 432 );
		mtstate = pDecoder->GetState();
		mtstate.doWholeInit = 0;
		pDecoder->SetState( &mtstate, 0 );

		if ( state->streamed )
		{
			if ( frame == 0 )
			{
				code = (char)0xee;
				SIMEXI_streamwrite( stream, &code, 1 );
				++outputbytes;
				SIMEXI_streamwrite( stream, &buffer[1], state->mtencoder.bytes + padding );
				outputbytes += state->mtencoder.bytes + padding;
				outputbytes += write_special_MT_BLK( stream, sound, channel, frame, 216, 0, output, 1 );
			}
			else if ( frame + 648 > sound->numsamples )
			{
				code = (char)0xee;
				SIMEXI_streamwrite( stream, &code, 1 );
				++outputbytes;
				SIMEXI_streamwrite( stream, &buffer[1], state->mtencoder.bytes + padding );
				outputbytes += state->mtencoder.bytes + padding;
				frames = sound->numsamples - ( frame + 432 );
				extra = 216 - frames;
				outputbytes += write_special_MT_BLK( stream, sound, channel, frame, extra, 432 - extra, output, 2 );
			}
			else
			{
				SIMEXI_streamwrite( stream, buffer, state->mtencoder.bytes + padding + 1 );
				outputbytes += state->mtencoder.bytes + padding + 1;
			}
		}
		else
		{
			if ( frame == first )
			{
				code = (char)0xee;
				SIMEXI_streamwrite( stream, &code, 1 );
				++outputbytes;
				SIMEXI_streamwrite( stream, &buffer[1], state->mtencoder.bytes + padding );
				outputbytes += state->mtencoder.bytes + padding;
				outputbytes += write_special_MT_BLK( stream, sound, channel, frame, 216, 0, output, 1 );
			}
			else if ( frame + 648 > first + numframes )
			{
				code = (char)0xee;
				SIMEXI_streamwrite( stream, &code, 1 );
				++outputbytes;
				SIMEXI_streamwrite( stream, &buffer[1], state->mtencoder.bytes + padding );
				outputbytes += state->mtencoder.bytes + padding;
				frames = numframes + first - ( frame + 432 );
				extra = 216 - frames;
				outputbytes += write_special_MT_BLK( stream, sound, channel, frame, extra, 432 - extra, output, 2 );
			}
			else
			{
				SIMEXI_streamwrite( stream, buffer, state->mtencoder.bytes + padding + 1 );
				outputbytes += state->mtencoder.bytes + padding + 1;
			}
		}
		frame += 432;
		state->mtencoder.bytes = 0;
		if ( state->streamed )
		{
			if ( !channel )
			{
				float percent = frame * 100.0f / sound->numsamples;
				SIMEXI_progresscb( RoundToInt( percent ) );
			}
		}
		else
		{
			float percent = ( frame + channel * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	if ( frame < first + numframes )
	{
		memset( &buffer[2], 0, 430 );
		frames = numframes + first - frame;
		memset( lastblock, 0, sizeof( lastblock ) );
		memcpy( lastblock, &sound->sample[channel][frame], frames * 2 );
		for ( index = frames; index < 432; ++index )
			lastblock[index] = lastblock[frames - 1];
		utalkencode( lastblock, &state->mtencoder );
		if ( state->mtencoder.bitcount > 0 )
		{
			buffer[state->mtencoder.bytes + 1] = (char)state->mtencoder.bits;
			state->mtencoder.bits = 0;
			state->mtencoder.bitcount = 0;
			padding = 1;
		}
		else
			padding = 0;

		pDecoder->Feed( buffer, 864, frames );
		channels[0] = output;
		pDecoder->Decode( channels, frames );

		if ( state->streamed )
		{
			if ( frame == 0 )
			{
				code = (char)0xee;
				SIMEXI_streamwrite( stream, &code, 1 );
				++outputbytes;
				SIMEXI_streamwrite( stream, &buffer[1], state->mtencoder.bytes + padding );
				outputbytes += state->mtencoder.bytes + padding;
				outputbytes += write_special_MT_BLK( stream, sound, channel, frame, frames, 0, output, 1 );
			}
			else if ( frame + 432 >= sound->numsamples )
			{
				code = (char)0xee;
				SIMEXI_streamwrite( stream, &code, 1 );
				++outputbytes;
				SIMEXI_streamwrite( stream, &buffer[1], state->mtencoder.bytes + padding );
				outputbytes += state->mtencoder.bytes + padding;
				outputbytes += write_special_MT_BLK( stream, sound, channel, frame, frames, 0, output, 2 );
			}
			else
			{
				SIMEXI_streamwrite( stream, buffer, state->mtencoder.bytes + padding + 1 );
				outputbytes += state->mtencoder.bytes + padding + 1;
			}
		}
		else
		{
			if ( frame == first )
			{
				code = (char)0xee;
				SIMEXI_streamwrite( stream, &code, 1 );
				++outputbytes;
				SIMEXI_streamwrite( stream, &buffer[1], state->mtencoder.bytes + padding );
				outputbytes += state->mtencoder.bytes + padding;
				outputbytes += write_special_MT_BLK( stream, sound, channel, frame, frames, 0, output, 1 );
			}
			else if ( frame + 432 >= first + numframes )
			{
				code = (char)0xee;
				SIMEXI_streamwrite( stream, &code, 1 );
				++outputbytes;
				SIMEXI_streamwrite( stream, &buffer[1], state->mtencoder.bytes + padding );
				outputbytes += state->mtencoder.bytes + padding;
				outputbytes += write_special_MT_BLK( stream, sound, channel, frame, frames, 0, output, 0 );
			}
			else
			{
				SIMEXI_streamwrite( stream, buffer, state->mtencoder.bytes + padding + 1 );
				outputbytes += state->mtencoder.bytes + padding + 1;
			}
		}
	}
	delete pDecoder;
	return outputbytes;
}

int sexpMT10_BLK( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	int i;
	int total = 0;
	char terminator;
	int preloop = 0;

	for ( i = 0; i < sound->channels; ++i )
	{
		offsets[i] = total;
		preloop = 0;
		if ( sound->loopend >= 0 )
		{
			if ( sound->loopstart > 0 )
			{
				preloop = writeMT_BLK( stream, 0, sound->loopstart, i, sound, compstate[i], version, 1 );
				total += preloop;
			}
			compstate[i]->loopoffset = total;
			total += writeMT_BLK( stream, sound->loopstart, sound->loopend - sound->loopstart + 1, i, sound, compstate[i], version, 1 );
		}
		else
			total += writeMT_BLK( stream, startframe, endframe - startframe + 1, i, sound, compstate[i], version, 1 );
	}
	terminator = 0;
	SIMEXI_streamwrite( stream, &terminator, 1 );
	++total;
	return total;
}

int sexpMT5_BLK( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	int i;
	int total = 0;
	char terminator;
	int preloop = 0;

	for ( i = 0; i < sound->channels; ++i )
	{
		offsets[i] = total;
		preloop = 0;
		if ( sound->loopend >= 0 )
		{
			if ( sound->loopstart > 0 )
			{
				preloop = writeMT_BLK( stream, 0, sound->loopstart, i, sound, compstate[i], version, 0 );
				total += preloop;
			}
			compstate[i]->loopoffset = total;
			total += writeMT_BLK( stream, sound->loopstart, sound->loopend - sound->loopstart + 1, i, sound, compstate[i], version, 0 );
		}
		else
			total += writeMT_BLK( stream, startframe, endframe - startframe + 1, i, sound, compstate[i], version, 0 );
	}
	terminator = 0;
	SIMEXI_streamwrite( stream, &terminator, 1 );
	++total;
	return total;
}

int sexpATRAC3_INT( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	SINSTANCE *wavInstance;
	char cmd[100];
	int length;
	SINFO tmpwavinfo;
	int error;
	void *samples;
	Simex::FileHandle *file;
	int bitrate;
	int origsamplerep;

	if ( sound->samplerate != 44100 )
	{
		SIMEXI_setlasterr( "ATRAC encoding must be done at 44.1kHz!" );
		goto failed;
	}
	if ( startframe )
	{
		SIMEXI_setlasterr( "ATRAC encoding must be performed on the whole file!" );
		goto failed;
	}
	remove( "tmpwav56674645.wav" );
	remove( "tmpatrac12341234.at3" );
	error = SIMEX_create( "tmpwav56674645.wav", SIMEX_WAVE, &wavInstance );
	if ( !error )
	{
		SIMEXI_setlasterr( "Couldn't create temp .wav file for ATRAC encode!\n" );
		goto failed;
	}
	tmpwavinfo.sound[0] = sound;
	tmpwavinfo.numsounds = 1;
	origsamplerep = sound->samplerep;
	// SDK bug: on failure the sample representation is left changed.
	sound->samplerep = SIMEX_S16L_INT;
	error = SIMEX_write( wavInstance, &tmpwavinfo, 0 );
	if ( !error )
	{
		SIMEXI_setlasterr( "Couldn't write temp .wav file for ATRAC encode!\n" );
		goto failed;
	}
	error = SIMEX_wclose( wavInstance );
	if ( !error )
	{
		SIMEXI_setlasterr( "Couldn't close temp .wav file for ATRAC encode!\n" );
		goto failed;
	}

	if ( sound->quality <= 100 )
	{
		if ( origsamplerep == SIMEX_ATRAC3PLUS_INT )
		{
			if ( sound->channels == 2 )
			{
				if ( sound->quality < 20 )
					bitrate = 48;
				else if ( sound->quality < 30 )
					bitrate = 64;
				else if ( sound->quality < 45 )
					bitrate = 96;
				else if ( sound->quality < 60 )
					bitrate = 128;
				else if ( sound->quality < 85 )
					bitrate = 192;
				else
					bitrate = 256;
			}
			else
			{
				if ( sound->quality <= 25 )
					bitrate = 32;
				else if ( sound->quality < 40 )
					bitrate = 48;
				else if ( sound->quality < 60 )
					bitrate = 64;
				else if ( sound->quality < 85 )
					bitrate = 96;
				else
					bitrate = 128;
			}
		}
		else
		{
			if ( sound->channels == 2 )
			{
				if ( sound->quality <= 50 )
					bitrate = 66;
				else if ( sound->quality < 75 )
					bitrate = 105;
				else
					bitrate = 132;
			}
			else
			{
				SIMEXI_setlasterr( "ATRAC3 encoding not available for MONO\n" );
				goto failed;
			}
		}
	}
	else
	{
		switch ( sound->quality )
		{
			case 32000:
				if ( sound->channels == 2 || origsamplerep == SIMEX_ATRAC3_INT )
				{
					SIMEXI_setlasterr( "CBR Bitrate 32000 only available for mono atrac3plus encoding\n" );
					goto failed;
				}
				break;
			case 48000:
			case 64000:
			case 96000:
			case 128000:
				if ( origsamplerep == SIMEX_ATRAC3_INT )
				{
					SIMEXI_setlasterr( "CBR Bitrate selected only available for atrac3plus encoding\n" );
					goto failed;
				}
				break;
			case 192000:
			case 256000:
				if ( sound->channels != 2 || origsamplerep == SIMEX_ATRAC3_INT )
				{
					SIMEXI_setlasterr( "CBR Bitrate selected only available for stereo atrac3plus encoding\n" );
					goto failed;
				}
				break;
			case 66000:
			case 105000:
			case 132000:
				if ( sound->channels != 2 || origsamplerep == SIMEX_ATRAC3PLUS_INT )
				{
					SIMEXI_setlasterr( "CBR Bitrate selected only available for stereo Atrac3 (not plus) encoding\n" );
					goto failed;
				}
				break;
			default:
				SIMEXI_setlasterr( "UNKNOWN CBR Bitrate\n" );
				goto failed;
		}
		bitrate = sound->quality / 1000;
	}
	if ( sound->loopstart >= 0 )
		sprintf( cmd, "at3tool -e -br %d -loop %d %d %s %s", bitrate, sound->loopstart, sound->loopend, "tmpwav56674645.wav", "tmpatrac12341234.at3" );
	else
		sprintf( cmd, "at3tool -e -br %d %s %s", bitrate, "tmpwav56674645.wav", "tmpatrac12341234.at3" );
	error = system( cmd );
	if ( error )
	{
		SIMEXI_setlasterr( "ATRAC encoding - at3tool returned errors or was not present!\n" );
		goto failed;
	}
	sound->samplerep = (char)origsamplerep;
	file = Simex::FileHandle::Open( "tmpatrac12341234.at3" );
	length = (int)Simex::FileHandle::Len( file );
	samples = Simex::Allocator::Alloc( length );
	if ( !samples )
	{
		// SDK bug: the encoded file remains open on allocation failure.
		SIMEXI_setlasterr( "ATRAC encoding - ERROR ALLOCATING MEMORY!\n" );
		goto failed;
	}
	Simex::FileHandle::Read( file, samples, length );
	Simex::FileHandle::Close( file );
	SIMEXI_streamwrite( stream, samples, length );
	Simex::Allocator::Free( samples );
	remove( "tmpwav56674645.wav" );
	remove( "tmpatrac12341234.at3" );
	return length;
failed:
	return 0;
}

int sencodevag( short *src, unsigned char *dest, int samples, int *history1, int *history2, double *error1, double *error2, int mask );

int sexpVAG_BLK( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	int byteswritten = 0;
	int mode = 0;
	int loopbit = 0;
	int i, channel;
	unsigned char data[16];
	int blocksize, frame;

	// The VAG block format is independent of the version.
	version = version;
	if ( compstate[0]->streamed || compstate[0]->loopend > 0 )
		loopbit = 2;
	for ( channel = 0; channel < sound->channels; ++channel )
	{
		offsets[channel] = byteswritten;
		if ( startframe <= 0 && !compstate[channel]->streamed )
		{
			for ( i = 0; i < 16; ++i )
				data[i] = 0;
			SIMEXI_streamwrite( stream, data, 16 );
			byteswritten += 16;
		}
		frame = startframe;
		while ( frame <= endframe )
		{
			if ( !compstate[channel]->streamed && compstate[channel]->loopend > 0 )
			{
				if ( frame >= compstate[channel]->loopstart && frame < compstate[channel]->loopstart + 28 )
					mode = 4;
				else if ( frame >= compstate[channel]->loopend - 28 )
					mode = 3;
				else
					mode = 0;
			}
			blocksize = endframe - frame + 1;
			if ( blocksize > 28 )
				blocksize = 28;
			if ( !sencodevag( &sound->sample[channel][frame], data, blocksize,
				&compstate[channel]->history1, &compstate[channel]->history2,
				&compstate[channel]->error1, &compstate[channel]->error2, 31 ) )
				return 0;
			data[1] = (unsigned char)( loopbit | mode );
			SIMEXI_streamwrite( stream, data, 16 );
			byteswritten += 16;
			frame += 28;
			if ( frame > endframe && !compstate[channel]->streamed && compstate[channel]->loopend <= 0 )
			{
				for ( i = 0; i < 16; ++i )
					data[i] = 0;
				data[1] = 1;
				SIMEXI_streamwrite( stream, data, 16 );
				byteswritten += 16;
			}
			if ( compstate[0]->streamed )
			{
				if ( !channel )
				{
					float percent = frame * 100.0f / sound->numsamples;
					SIMEXI_progresscb( RoundToInt( percent ) );
				}
			}
			else
			{
				float percent = ( frame + channel * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
				SIMEXI_progresscb( RoundToInt( percent ) );
			}
		}
	}
	return byteswritten;
}

void GCADPCM_codebookgen( short *samples, int count, short *table );
int GCADPCM_encode( short *samples, unsigned char *block, short *table );
void GCADPCM_loopstategen( unsigned char *data, short *table, int count, int loopstart, void *state );

int sexpGCADPCM( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	short *pcm;
	unsigned char *encoded;
	int position, i;
	int total = 0;
	int index;
	int samplesbytes = 0;

	// This writer uses neither the channel offsets nor the version.
	offsets = offsets;
	version = version;
	encoded = (unsigned char *)Simex::Allocator::Alloc( ( endframe - startframe + 1 ) * 8 / 14 + 8 );
	for ( i = 0; i < sound->channels; ++i )
	{
		samplesbytes = sound->numsamples * 2;
		pcm = (short *)Simex::Allocator::Alloc( samplesbytes + 32 );
		memset( pcm, 0, samplesbytes + 32 );
		memcpy( pcm + 2, sound->sample[i], samplesbytes );
		position = 0;
		if ( sound->codebook[i] )
			Simex::Allocator::Free( sound->codebook[i] );
		sound->codebook[i] = Simex::Allocator::Alloc( 33 );
		sound->codebooksize[i] = 33;
		GCADPCM_codebookgen( sound->sample[i], endframe - startframe + 1, (short *)sound->codebook[i] );
		index = startframe;
		while ( index <= endframe )
		{
			GCADPCM_encode( pcm + index, encoded + position, (short *)sound->codebook[i] );
			position += 8;
			if ( !index )
				( (unsigned char *)sound->codebook[i] )[32] = encoded[0];
			total += 8;
			index += 14;
			float percent = ( index + i * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
		if ( sound->loopend > 0 )
		{
			sound->loopstate[i] = Simex::Allocator::Alloc( 5 );
			sound->loopstatesize[i] = 5;
			GCADPCM_loopstategen( encoded, (short *)sound->codebook[i], endframe - startframe + 1, sound->loopstart, sound->loopstate[i] );
		}
		SIMEXI_streamwrite( stream, encoded, position );
		Simex::Allocator::Free( pcm );
	}
	Simex::Allocator::Free( encoded );
	return total;
}

int sencodedvi( int sample, SCOMPSTATE *state );

int sexpXBOXADPCM( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	unsigned char encoded[36];
	int i, currframe, channel;
	int remaining;
	short tempbuf[64];
	int byteswritten = 0;
	short temp = 0;

	memset( encoded, 0, sizeof( encoded ) );
	for ( channel = 0; channel < sound->channels; ++channel )
	{
		offsets[channel] = byteswritten;
		for ( currframe = startframe; currframe <= endframe; currframe += 64 )
		{
			compstate[channel]->history1 = sound->sample[channel][currframe];
			Simex::FileHandle::PutI( &temp, sound->sample[channel][currframe], 2 );
			*(short *)encoded = temp;
			Simex::FileHandle::PutI( &temp, compstate[channel]->stepindex, 2 );
			*(short *)&encoded[2] = temp;
			remaining = endframe - currframe;
			if ( remaining > 63 )
				remaining = 63;
			memcpy( tempbuf, &sound->sample[channel][currframe + 1], remaining << 1 );
			memset( tempbuf + remaining, 0, ( 63 - remaining ) * 2 );
			for ( i = 0; i < 63; ++i )
			{
				if ( i & 1 )
					encoded[4 + ( i >> 1 )] |= sencodedvi( tempbuf[i], compstate[channel] ) << 4;
				else
					encoded[4 + ( i >> 1 )] = (unsigned char)sencodedvi( tempbuf[i], compstate[channel] );
			}
			byteswritten += 36;
			SIMEXI_streamwrite( stream, encoded, 36 );
			float percent = ( currframe + channel * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return byteswritten;
}

int sexpSIGN24BIG_INT( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	unsigned char sampledata[2];
	char lowbyte = 0;
	int channel, frame;

	// The 24-bit writer needs no compression state or version.
	compstate = compstate;
	version = version;
	for ( frame = startframe; frame <= endframe; ++frame )
	{
		for ( channel = 0; channel < sound->channels; ++channel )
		{
			Simex::FileHandle::PutM( sampledata, sound->sample[channel][frame], 2 );
			SIMEXI_streamwrite( stream, sampledata, 2 );
			SIMEXI_streamwrite( stream, &lowbyte, 1 );
		}
		if ( !( frame & 0xffff ) )
		{
			float percent = frame * 100.0f / sound->numsamples;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return -1;
}

int sexpSIGN16BIG_BLK( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	unsigned char value[2];
	int frames, channel, frame;

	// PCM uses the stream flag for progress only and ignores the codec version.
	compstate = compstate;
	version = version;
	frames = endframe - startframe + 1;
	for ( channel = 0; channel < sound->channels; ++channel )
	{
		for ( frame = startframe; frame <= endframe; ++frame )
		{
			Simex::FileHandle::PutM( value, sound->sample[channel][frame], 2 );
			SIMEXI_streamwrite( stream, value, 2 );
			if ( !( frame & 0xfff ) )
			{
				if ( compstate[0]->streamed )
				{
					if ( !channel )
					{
						float percent = frame * 100.0f / sound->numsamples;
						SIMEXI_progresscb( RoundToInt( percent ) );
					}
				}
				else
				{
					float percent = ( frame + channel * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
					SIMEXI_progresscb( RoundToInt( percent ) );
				}
			}
		}
		offsets[channel] = frames * channel * 2;
	}
	return -1;
}

int sexpSIGN16LIT_BLK( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	unsigned char value[2];
	int total = 0;
	int frames, channel, frame;

	// PCM uses the stream flag for progress only and ignores the codec version.
	compstate = compstate;
	version = version;
	frames = endframe - startframe + 1;
	for ( channel = 0; channel < sound->channels; ++channel )
	{
		if ( sound->playloc & SIMEX_PLAYLOC_IOPCPU )
			total += SIMEXI_streamalign4( stream );
		offsets[channel] = total;
		total += SIMEXI_writeiopheader( stream, sound );
		for ( frame = startframe; frame <= endframe; ++frame )
		{
			Simex::FileHandle::PutI( value, sound->sample[channel][frame], 2 );
			SIMEXI_streamwrite( stream, value, 2 );
			if ( !( frame & 0xfff ) )
			{
				if ( compstate[0]->streamed )
				{
					if ( !channel )
					{
						float percent = frame * 100.0f / sound->numsamples;
						SIMEXI_progresscb( RoundToInt( percent ) );
					}
				}
				else
				{
					float percent = ( frame + channel * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
					SIMEXI_progresscb( RoundToInt( percent ) );
				}
			}
		}
		total += frames * 2;
	}
	return total;
}

int sexpSIGN8_BLK( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	char data8;
	int i, numframes, frame;
	int byteswritten = 0;

	// PCM uses the stream flag for progress only and ignores the codec version.
	compstate = compstate;
	version = version;
	numframes = endframe - startframe + 1;
	for ( i = 0; i < sound->channels; ++i )
	{
		if ( sound->playloc & SIMEX_PLAYLOC_IOPCPU )
			byteswritten += SIMEXI_streamalign4( stream );
		offsets[i] = byteswritten;
		byteswritten += SIMEXI_writeiopheader( stream, sound );
		for ( frame = startframe; frame <= endframe; ++frame )
		{
			data8 = (char)( sound->sample[i][frame] >> 8 );
			SIMEXI_streamwrite( stream, &data8, 1 );
			if ( !( frame & 0xfff ) )
			{
				if ( compstate[0]->streamed )
				{
					if ( !i )
					{
						float percent = frame * 100.0f / sound->numsamples;
						SIMEXI_progresscb( RoundToInt( percent ) );
					}
				}
				else
				{
					float percent = ( frame + i * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
					SIMEXI_progresscb( RoundToInt( percent ) );
				}
			}
		}
		byteswritten += numframes;
	}
	return byteswritten;
}

int sencodexa( short *src, unsigned char *dest, int samples, int *history1, int *history2, double *error1, double *error2, int mask );

int writeEAXA( SSTREAM *stream, int startframe, int numframes, int channel, SSOUND *sound, SCOMPSTATE *state )
{
	unsigned char specialtype;
	int nbytes = 0;
	specialtype = 0xee;
	int blocksize = 28;
	short output[28];
	int pcmblocks = 3;
	int special = 1;
	unsigned char encodedblock[16];
	SIMEX::CEAXABLKDec *xadec;
	int intro = 1;
	short h1, h2;
	short *dst;
	short temp[28];
	short *input;
	int end;
	SIMEX::XA16STATE decoderstate;
	unsigned char specialpacket[61];
	int j, frame;

	xadec = new SIMEX::CEAXABLKDec;
	if ( state->streamed )
	{
		if ( !startframe )
			special = 1;
		else
			special = 0;
	}
	for ( frame = startframe; frame < startframe + numframes; frame += 28 )
	{
		blocksize = 28;
		if ( frame + 27 > startframe + numframes - 28 )
		{
			if ( startframe + numframes - frame < 28 )
				blocksize = startframe + numframes - frame;
			for ( j = 0; j < blocksize; ++j )
				temp[j] = sound->sample[channel][frame + j];
			if ( !state->streamed || ( state->streamed && frame + 27 > sound->numsamples ) )
			{
				special = 1;
				intro = 0;
				pcmblocks = 1;
			}
			input = temp;
		}
		else
			input = &sound->sample[channel][frame];
		h1 = (short)state->history1;
		h2 = (short)state->history2;
		sencodexa( input, encodedblock, blocksize, &state->history1, &state->history2, &state->error1, &state->error2, 15 );
		decoderstate.sample1 = h1;
		decoderstate.sample2 = h2;
		xadec->SetState( &decoderstate );
		xadec->Feed( encodedblock, blocksize * 2, blocksize );
		dst = output;
		xadec->Decode( &dst, blocksize );
		if ( special )
		{
			if ( intro )
			{
				if ( pcmblocks == 1 )
				{
					special = 0;
					for ( j = 0; j < 28; ++j )
					{
						temp[j] = (short)( sound->sample[channel][frame + j] * ( 28.0f - j ) / 28.0f );
						output[j] = (short)( output[j] * (float)j / 28.0f );
						temp[j] = temp[j] + output[j];
					}
				}
				else
				{
					for ( j = 0; j < 28; ++j )
						temp[j] = sound->sample[channel][frame + j];
				}
			}
			else
			{
				for ( j = 0; j < blocksize; ++j )
				{
					temp[j] = (short)( output[j] * ( (float)blocksize - j ) / blocksize );
					output[j] = (short)( sound->sample[channel][frame + j] * (float)j / blocksize );
					temp[j] = temp[j] + output[j];
				}
				// SDK bug: the padding reads the sample just past the block.
				end = j;
				for ( ; j < 28; ++j )
					temp[j] = sound->sample[channel][frame + end];
				special = 0;
			}
			--pcmblocks;
			Simex::FileHandle::PutM( specialpacket, specialtype, 1 );
			dst = (short *)&specialpacket[1];
			Simex::FileHandle::PutM( dst, state->history1, 2 );
			dst = (short *)&specialpacket[3];
			Simex::FileHandle::PutM( dst, state->history2, 2 );
			dst = (short *)&specialpacket[5];
			for ( j = 0; j < 28; ++j )
			{
				Simex::FileHandle::PutM( dst, temp[j], 2 );
				++dst;
			}
			SIMEXI_streamwrite( stream, specialpacket, 61 );
			nbytes += 61;
		}
		else
		{
			SIMEXI_streamwrite( stream, encodedblock, 15 );
			nbytes += 15;
		}
		if ( state->streamed )
		{
			if ( !channel )
			{
				float percent = frame * 100.0f / sound->numsamples;
				SIMEXI_progresscb( RoundToInt( percent ) );
			}
		}
		else
		{
			float percent = ( frame + channel * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	delete xadec;
	return nbytes;
}

int writeEaxaIop( SSTREAM *stream, int startframe, int numframes, int channel, SSOUND *sound, SCOMPSTATE *state )
{
	int endframe;
	unsigned char xa[15];
	short temp[28];
	int currframe;
	int total = 0;
	int k, blocksize;

	endframe = startframe + numframes - 1;
	for ( currframe = startframe; currframe <= endframe; currframe += 28 )
	{
		if ( currframe + 27 > endframe )
		{
			blocksize = startframe + numframes - currframe;
			for ( k = 0; k < blocksize; ++k )
				temp[k] = sound->sample[channel][currframe + k];
			blocksize = k;
			for ( ; k < 28; ++k )
				temp[k] = 0;
			sencodexa( temp, xa, blocksize, &state->history1, &state->history2, &state->error1, &state->error2, 15 );
		}
		else
			sencodexa( &sound->sample[channel][currframe], xa, 28, &state->history1, &state->history2,
				&state->error1, &state->error2, 15 );
		SIMEXI_streamwrite( stream, xa, 15 );
		total += 15;
		if ( state->streamed )
		{
			if ( !channel )
			{
				float percent = currframe * 100.0f / sound->numsamples;
				SIMEXI_progresscb( RoundToInt( percent ) );
			}
		}
		else
		{
			float percent = ( currframe + channel * sound->numsamples ) * 100.0f / ( sound->numsamples * sound->channels );
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return total;
}

int sexpEAXA_BLK( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	int nbytes;
	unsigned char data[4] = { 0 };
	nbytes = 0;
	unsigned char addheader = 0;
	int loopoffset, channel;
	int ps2;
	char pad;
	int blocksize = 0;

	if ( instance )
	{
		switch ( instance->fileformat )
		{
			case SIMEX_PCBANK:
			case SIMEX_PS2BANK:
			case SIMEX_GCBANK:
			case SIMEX_XBOXBANK:
			case SIMEX_XENONBANK:
			case SIMEX_PSPBANK:
			case SIMEX_PS3BANK:
			case SIMEX_WIIBANK:
				addheader = 1;
				break;
			case SIMEX_AIFF:
			case SIMEX_WAVE:
			case SIMEX_CDXA:
			case SIMEX_VAG:
			case SIMEX_RAW:
			case SIMEX_PCSTREAM:
			case SIMEX_PS2STREAM:
			case SIMEX_GCSTREAM:
			case SIMEX_XBOXSTREAM:
			case SIMEX_QUICKTIME:
			case 32:
			case SIMEX_MPEG:
			case SIMEX_SNDSTREAM:
			case SIMEX_XENONSTREAM:
			case SIMEX_PSPSTREAM:
			case SIMEX_PS3STREAM:
			case SIMEX_WIISTREAM:
				addheader = 0;
				break;
			default:
				addheader = 0;
		}
		if ( sound->playloc & SIMEX_PLAYLOC_IOPCPU )
			addheader = 0;
	}
	// SDK bug: the platform test dereferences instance even when it is null.
	ps2 = 0;
	if ( instance->fileformat == SIMEX_PS2STREAM || instance->fileformat == SIMEX_PS2BANK )
		ps2 = 1;
	for ( channel = 0; channel < sound->channels; ++channel )
	{
		if ( ps2 )
			nbytes += SIMEXI_streamalign4( stream );
		offsets[channel] = nbytes;
		if ( ps2 )
			nbytes += SIMEXI_writeiopheader( stream, sound );
		if ( addheader )
		{
			SIMEXI_streamwrite( stream, data, 4 );
			offsets[channel] += 4;
			nbytes += 4;
		}
		blocksize = 0;
		if ( sound->loopend >= 0 )
		{
			if ( ps2 )
			{
				blocksize = writeEaxaIop( stream, startframe, endframe - startframe + 1, channel, sound, compstate[channel] );
				if ( sound->loopstart % 28 == 0 )
					loopoffset = sound->loopstart / 28 * 15;
				else
					loopoffset = ( sound->loopstart / 28 + 1 ) * 15;
				compstate[channel]->loopoffset = nbytes + loopoffset - 4;
				nbytes += blocksize;
			}
			else
			{
				if ( sound->loopstart > 0 )
					nbytes += writeEAXA( stream, 0, sound->loopstart, channel, sound, compstate[channel] );
				compstate[channel]->loopoffset = nbytes - 4;
				nbytes += writeEAXA( stream, sound->loopstart, sound->loopend - sound->loopstart + 1, channel, sound, compstate[channel] );
			}
		}
		else
		{
			if ( ps2 )
				nbytes += writeEaxaIop( stream, startframe, endframe - startframe + 1, channel, sound, compstate[channel] );
			else
				nbytes += writeEAXA( stream, startframe, endframe - startframe + 1, channel, sound, compstate[channel] );
		}
		if ( ( nbytes & 1 ) && ( version & 0x40 ) )
		{
			pad = 0;
			SIMEXI_streamwrite( stream, &pad, 1 );
			++nbytes;
		}
	}
	return nbytes;
}

int sexpUNSIGN8_INT( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	char value;
	int channel, frame;

	// These formats need no offsets, compression state or version.
	offsets = offsets;
	compstate = compstate;
	version = version;
	for ( frame = startframe; frame <= endframe; ++frame )
	{
		for ( channel = 0; channel < sound->channels; ++channel )
		{
			value = (char)( ( sound->sample[channel][frame] >> 8 ) + 128 );
			SIMEXI_streamwrite( stream, &value, 1 );
		}
		if ( !( frame & 0xffff ) )
		{
			float percent = frame * 100.0f / sound->numsamples;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
	return -1;
}

int sexpDVI_INT( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	int end;
	unsigned char data;
	int frame;

	// DVI interleaves the channels and has no version field.
	offsets = offsets;
	version = version;
	if ( sound->channels == 1 )
	{
		end = endframe - 1;
		for ( frame = startframe; frame <= end; frame += 2 )
		{
			data = (unsigned char)( sencodedvi( sound->sample[0][frame], compstate[0] ) << 4 );
			data |= sencodedvi( sound->sample[0][frame + 1], compstate[0] );
			SIMEXI_streamwrite( stream, &data, 1 );
			if ( !( frame & 0xffff ) )
			{
				float percent = frame * 100.0f / sound->numsamples;
				SIMEXI_progresscb( RoundToInt( percent ) );
			}
		}
		if ( ( end - startframe ) % 2 )
		{
			data = (unsigned char)( sencodedvi( sound->sample[0][frame], compstate[0] ) << 4 );
			SIMEXI_streamwrite( stream, &data, 1 );
		}
	}
	else if ( sound->channels == 2 )
	{
		for ( frame = startframe; frame <= endframe; ++frame )
		{
			data = (unsigned char)( sencodedvi( sound->sample[0][frame], compstate[0] ) << 4 );
			data |= sencodedvi( sound->sample[1][frame], compstate[1] );
			SIMEXI_streamwrite( stream, &data, 1 );
			if ( !( frame & 0xffff ) )
			{
				float percent = frame * 100.0f / sound->numsamples;
				SIMEXI_progresscb( RoundToInt( percent ) );
			}
		}
	}
	else
	{
		SIMEXI_setlasterr( "DVI exporter cannot handle this numchannels." );
		return 0;
	}
	return -1;
}

int sexpLAYER1( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound )
{
	return -1;
}

int sencodecdxa( short *src, unsigned char *dest, int samples, int *history1, int *history2, double *error1, double *error2, int mask );

int sexportc1CDXAf( Simex::FileHandle *g, int startframe, int endframe, short *sample[], SCOMPSTATE *compstate[] )
{
	int blockindex = 0;
	unsigned char *raw = NULL;
	unsigned char *sector = NULL;
	int success = -1;
	short temp[28];
	int blocksize, numsamples, i, frame;

	numsamples = endframe + 1;
	if ( numsamples % 4032 )
		numsamples += 4032;
	numsamples = numsamples / 4032 * 4032;
	raw = (unsigned char *)Simex::Allocator::Alloc( 2304 );
	if ( !raw )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory XA winding." );
		success = 0;
		goto cleanup;
	}
	sector = (unsigned char *)Simex::Allocator::Alloc( 2336 );
	if ( !sector )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory XA winding." );
		success = 0;
		goto cleanup;
	}
	for ( frame = startframe; frame < numsamples; frame += 28 )
	{
		// SDK bug: an inclusive end exactly 28 samples ahead copies 29 samples.
		if ( frame + 28 >= endframe )
		{
			for ( i = 0; i <= endframe - frame; ++i )
			{
				temp[i] = sample[0][frame + i];
			}
			blocksize = i;
			for ( ; i < 28; ++i )
			{
				temp[i] = 0;
			}
			sencodecdxa( temp, &raw[blockindex * 16], 28, &compstate[0]->history1, &compstate[0]->history2,
				&compstate[0]->error1, &compstate[0]->error2, 15 );
		}
		else
		{
			sencodecdxa( &sample[0][frame], &raw[blockindex * 16], 28, &compstate[0]->history1, &compstate[0]->history2,
				&compstate[0]->error1, &compstate[0]->error2, 15 );
		}
		blockindex += 1;
		if ( blockindex >= 144 )
		{
			swindCDXAsector( raw, sector, 1, compstate[0]->samplerate );
			if ( !Simex::FileHandle::Write( g, sector, 2336 ) )
			{
				SIMEXI_setlasterr( "Couldn't write CD-XA samples to file stream." );
				success = 0;
				goto cleanup;
			}
			blockindex = 0;
			float percent = frame * 100.0f / numsamples;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
cleanup:
	if ( raw )
		Simex::Allocator::Free( raw );
	if ( sector )
		Simex::Allocator::Free( sector );
	return success;
}

int sexportc2CDXAf( Simex::FileHandle *g, int startframe, int endframe, short *sample[], SCOMPSTATE *compstate[] )
{
	int success;
	int nblocks = 0;
	unsigned char *xa = NULL;
	unsigned char *sectorbuffer = NULL;
	success = -1;
	int blocksize, index, frames, frame;
	short leftpcm[28], rightpcm[28];

	frames = endframe + 1;
	if ( frames % 2016 )
		frames += 2016;
	frames = frames / 2016 * 2016;
	xa = (unsigned char *)Simex::Allocator::Alloc( 2304 );
	if ( !xa )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory XA winding." );
		success = 0;
		goto cleanup;
	}
	sectorbuffer = (unsigned char *)Simex::Allocator::Alloc( 2336 );
	if ( !sectorbuffer )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory XA winding." );
		success = 0;
		goto cleanup;
	}
	for ( frame = startframe; frame < frames; frame += 28 )
	{
		// SDK bug: an inclusive end exactly 28 samples ahead copies 29 samples.
		if ( frame + 28 >= endframe )
		{
			for ( index = 0; index <= endframe - frame; ++index )
			{
				leftpcm[index] = sample[0][frame + index];
				rightpcm[index] = sample[1][frame + index];
			}
			blocksize = index;
			for ( ; index < 28; ++index )
			{
				leftpcm[index] = 0;
				rightpcm[index] = 0;
			}
			sencodecdxa( leftpcm, &xa[nblocks * 16], 28, &compstate[0]->history1, &compstate[0]->history2,
				&compstate[0]->error1, &compstate[0]->error2, 15 );
			sencodecdxa( rightpcm, &xa[( nblocks + 1 ) * 16], 28, &compstate[1]->history1, &compstate[1]->history2,
				&compstate[1]->error1, &compstate[1]->error2, 15 );
		}
		else
		{
			sencodecdxa( &sample[0][frame], &xa[nblocks * 16], 28, &compstate[0]->history1, &compstate[0]->history2,
				&compstate[0]->error1, &compstate[0]->error2, 15 );
			sencodecdxa( &sample[1][frame], &xa[( nblocks + 1 ) * 16], 28, &compstate[1]->history1, &compstate[1]->history2,
				&compstate[1]->error1, &compstate[1]->error2, 15 );
		}
		nblocks += 2;
		if ( nblocks >= 144 )
		{
			swindCDXAsector( xa, sectorbuffer, 2, compstate[0]->samplerate );
			if ( !Simex::FileHandle::Write( g, sectorbuffer, 2336 ) )
			{
				SIMEXI_setlasterr( "Couldn't write CD-XA samples to file stream." );
				success = 0;
				goto cleanup;
			}
			nblocks = 0;
			float percent = frame * 100.0f / frames;
			SIMEXI_progresscb( RoundToInt( percent ) );
		}
	}
cleanup:
	if ( xa )
		Simex::Allocator::Free( xa );
	if ( sectorbuffer )
		Simex::Allocator::Free( sectorbuffer );
	return success;
}

typedef int ( *SEXPORTFN )( SINSTANCE *instance, SSTREAM *stream, int startframe, int endframe, int offsets[],
	SCOMPSTATE *compstate[], int version, SSOUND *sound );

SEXPORTFN simexexportfn[SIMEX_NUMSAMPLEREPS] =
{
	sexpSIGN16LIT_INT, sexpSIGN16BIG_INT, sexpSIGN8_INT, NULL,
	sexpMT10_BLK, sexpVAG_BLK, NULL, sexpSIGN16BIG_BLK,
	sexpSIGN16LIT_BLK, sexpSIGN8_BLK, sexpEAXA_BLK, sexpUNSIGN8_INT,
	NULL, sexpDVI_INT, NULL, NULL,
	NULL, NULL, sexpGCADPCM, NULL,
	sexpXBOXADPCM, sexpSIGN24BIG_INT, sexpMT5_BLK, NULL,
	NULL, NULL, sexpATRAC3_INT, sexpATRAC3_INT
};

int isexportsamples( SINSTANCE *instance, Simex::FileHandle *g, void *data, int startsample, int numsamples, int version,
	SCOMPSTATE *compstate[], int offsets[], SSOUND *sound )
{
	int result = -1;
	SSTREAM stream;
	int endframe;

	SIMEXI_vectorCODA();
	if ( !numsamples )
		return 1;
	if ( sound->samplerep < 0 || sound->samplerep >= SIMEX_NUMSAMPLEREPS )
	{
		SIMEXI_setlasterr( "Unsupported samplerep in export samples." );
		return 0;
	}
	stream.g = g;
	stream.p = (unsigned char *)data;
	endframe = startsample + numsamples - 1;
	if ( simexexportfn[sound->samplerep] )
		result = simexexportfn[sound->samplerep]( instance, &stream, startsample, endframe, offsets, compstate, version, sound );
	else if ( sound->samplerep == SIMEX_CDXA_INT && sound->channels == 1 && g )
		result = sexportc1CDXAf( g, startsample, endframe, sound->sample, compstate );
	else if ( sound->samplerep == SIMEX_CDXA_INT && sound->channels == 2 && g )
		result = sexportc2CDXAf( g, startsample, endframe, sound->sample, compstate );
	else
	{
		SIMEXI_setlasterr( "Unsupported sample format in isexportsamples." );
		return 0;
	}
	return result;
}

int SIMEXI_exportsamplesmem( SINSTANCE *instance, void **data, int numsamples, int version, SCOMPSTATE *compstate[],
	int offsets[], SSOUND *sound )
{
	int size, result;
	void *resized;

	size = SIMEXI_exportmemneeded( numsamples, sound );
	if ( !size )
		return 0;
	if ( sound->samplerep == SIMEX_EAXA_BLK && instance )
	{
		switch ( instance->fileformat )
		{
			case SIMEX_PCBANK:
			case SIMEX_PS2BANK:
			case SIMEX_GCBANK:
			case SIMEX_XBOXBANK:
			case SIMEX_XENONBANK:
			case SIMEX_PSPBANK:
			case SIMEX_PS3BANK:
			case SIMEX_WIIBANK:
				size += sound->channels * 4;
				break;
		}
	}
	*data = Simex::Allocator::Alloc( size );
	if ( !*data )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for audio samples." );
		return 0;
	}
	result = isexportsamples( instance, NULL, *data, 0, numsamples, version, compstate, offsets, sound );
	if ( result == -1 )
		return size;
	else if ( !result )
		return 0;
	else
	{
		if ( result && result != size )
		{
			resized = Simex::Allocator::Alloc( result );
			if ( !resized )
				return result;
			memcpy( resized, *data, result );
			Simex::Allocator::Free( *data );
			*data = resized;
		}
		return result;
	}
}

int SIMEXI_exportsamplesfile( SINSTANCE *instance, Simex::FileHandle *g, int startsample, int numsamples, int version,
	SCOMPSTATE *compstate[], int offsets[], SSOUND *sound )
{
	int result = -1;
	result = isexportsamples( instance, g, NULL, startsample, numsamples, version, compstate, offsets, sound );
	if ( result == -1 )
		return 1;
	else
		return result;
}
