#include <new>
#include <stdio.h>
#include <string.h>

#include <endian.h>
#include <rw/audio/core/private/bitgetter.h>
#include <rw/audio/core/decoderextended.h>
#include <rw/audio/core/decoderregistry.h>

#include "encoderhelper.h"
#include "seektable.h"
#include "simexi.h"

namespace Simex
{

using namespace rw::audio::core;

char srcSndPlayerSnsName[FILE_NAME_SIZE];

enum SndPlayerCodec
{
	SNDPLAYER_XAS0,
	SNDPLAYER_EALAYER30,
	SNDPLAYER_PCM,
	SNDPLAYER_EAXMA,
	SNDPLAYER_XAS,
	SNDPLAYER_EALAYER3,
	SNDPLAYER_EALAYER3PCM,
	SNDPLAYER_EALAYER3SPIKE,
	SNDPLAYER_GCADPCM
};

enum SndPlayerType
{
	SNDPLAYER_RAM,
	SNDPLAYER_STREAM,
	SNDPLAYER_GIGASAMPLE
};

struct SndPlayerHeaderInfo
{
	char *data;
	unsigned int sampleRate;
	int numSamples;
	int loopStart;
	int loopOffset;
	int ramSamples;
	unsigned char version;
	unsigned char codec;
	unsigned char channels;
	unsigned char type;
};

class BitPut
{
public:
	BitPut() : mBitPosition( 0 ) {}
	~BitPut() {}

	unsigned int GetBitPosition() { return mBitPosition; }

	void PutBits( unsigned int bits, int numBits )
	{
		bits <<= 32 - numBits;
		bits >>= 32 - numBits;
		while ( numBits > 0 )
		{
			int byteIndex = mBitPosition >> 3;
			int freeBits = 8 - ( mBitPosition & 7 );
			int count;
			if ( freeBits == 8 )
				mBitBuffer[byteIndex] = 0;
			if ( numBits > freeBits )
				count = freeBits;
			else
				count = numBits;
			mBitBuffer[byteIndex] |= ( bits >> ( numBits - count ) ) << ( freeBits - count );
			mBitPosition += count;
			numBits -= count;
		}
	}

	int GetBytes( void *pBuffer, int size )
	{
		int bytesReady = mBitPosition >> 3;
		int sizeToCopy = bytesReady < size ? bytesReady : size;
		memcpy( pBuffer, mBitBuffer, sizeToCopy );
		memmove( mBitBuffer, mBitBuffer + sizeToCopy, bytesReady - sizeToCopy + 1 );
		mBitPosition -= sizeToCopy * 8;
		return sizeToCopy;
	}

private:
	unsigned int mBitPosition;
	unsigned char mBitBuffer[1024 + 1];
};

void AddExtToSndPlayerFile( char *dest, const char *name, char *suffix, char *extension )
{
	strcpy( dest, name );
	if ( suffix )
		strcat( dest, suffix );
	strcat( dest, "." );
	strcat( dest, extension );
}

void ChangeSndPlayerFileExtension( char *dest, const char *name, char *extension )
{
	char filename[FILE_NAME_SIZE];

	size_t length = strlen( name );
	if ( length < 4 || length >= sizeof( filename ) || length - 4 + 1 + strlen( extension ) >= sizeof( filename ) )
	{
		dest[0] = 0;
		return;
	}
	memcpy( filename, name, length - 4 );
	filename[length - 4] = 0;
	AddExtToSndPlayerFile( dest, filename, NULL, extension );
}

int ReadSndPlayerFileHeader( SndPlayerHeaderInfo *info, char *data )
{
	BitGetter bitGetter;
	bitGetter.SetBitBuffer( data );
	info->version = (unsigned char)bitGetter.GetBits( 4 );
	if ( info->version != 0 )
		return -1;
	info->codec = (unsigned char)bitGetter.GetBits( 4 );
	if ( info->codec != SNDPLAYER_XAS && info->codec != SNDPLAYER_XAS0 &&
		info->codec != SNDPLAYER_EALAYER30 && info->codec != SNDPLAYER_EALAYER3 &&
		info->codec != SNDPLAYER_EAXMA && info->codec != SNDPLAYER_PCM &&
		info->codec != SNDPLAYER_EALAYER3PCM && info->codec != SNDPLAYER_EALAYER3SPIKE &&
		info->codec != SNDPLAYER_GCADPCM )
		return -1;
	info->channels = (unsigned char)( bitGetter.GetBits( 6 ) + 1 );
	if ( info->channels <= 0 || info->channels > SIMEX_MAXCHANNELS )
		return -1;
	info->sampleRate = bitGetter.GetBits( 18 );
	if ( info->sampleRate <= 0 || info->sampleRate >= 200000 )
		return -1;
	info->type = (unsigned char)bitGetter.GetBits( 2 );
	if ( info->type != SNDPLAYER_RAM && info->type != SNDPLAYER_STREAM && info->type != SNDPLAYER_GIGASAMPLE )
		return -1;

	int loop = bitGetter.GetBits( 1 );
	info->numSamples = bitGetter.GetBits( 29 );
	if ( loop )
	{
		info->loopStart = bitGetter.GetBits( 32 );
		if ( info->loopStart < 0 || info->loopStart >= info->numSamples )
			return -1;
	}
	else
		info->loopStart = -1;
	if ( info->type == SNDPLAYER_GIGASAMPLE )
		info->ramSamples = bitGetter.GetBits( 32 );
	else
		info->ramSamples = 0;
	if ( loop )
	{
		if ( info->type == SNDPLAYER_STREAM ||
			( info->type == SNDPLAYER_GIGASAMPLE && info->loopStart >= info->ramSamples ) )
		{
			info->loopOffset = bitGetter.GetBits( 32 );
			if ( info->loopOffset < 0 || info->loopOffset >= 0x40000000 )
				return -1;
		}
		else
			info->loopOffset = 0;
	}
	info->data = data + ( bitGetter.GetBitPosition() >> 3 );
	return 0;
}

int ImportReadSndPlayerHelper( SndPlayerHeaderInfo info, DecoderExtended *decoder, int position,
	char *data, int size, short *samples[] )
{
	int samplesDecoded = 0;
	int total = 0;
	char *input = data;
	char *endPtr = data + size;
	short *output[SIMEX_MAXCHANNELS];

	while ( input < endPtr )
	{
		for ( int i = 0; i < info.channels; ++i )
			output[i] = samples[i] + total;

		if ( endPtr - input < 8 )
			return -1;
		int *pSrc = (int *)input;
		int blockBytes;
		int numBlockSamples;
		Simex::FileHandle::PutM( &blockBytes, *pSrc++, 4 );
		Simex::FileHandle::PutM( &numBlockSamples, *pSrc++, 4 );
		void *pPayload = pSrc;
		blockBytes &= 0x7fffffff;
		if ( blockBytes < 8 || blockBytes > endPtr - input || numBlockSamples < 0 ||
			 numBlockSamples > info.numSamples - position )
			return -1;
		Decoder::FeedType feedType;
		if ( position == 0 || position == info.loopStart )
			feedType = Decoder::FEEDTYPE_NEW;
		else
			feedType = Decoder::FEEDTYPE_CONTINUE;
		decoder->Feed( pPayload, numBlockSamples, feedType );
		samplesDecoded = decoder->Decode( output, numBlockSamples );
		if ( samplesDecoded < 0 || samplesDecoded > numBlockSamples )
			return -1;
		total += samplesDecoded;
		position += samplesDecoded;
		input += blockBytes;
	}
	return total;
}

static int WriteHeaderSndPlayer( SSOUND *sound, Simex::FileHandle *g, int loopOffset, int ramSamples )
{
	BitPut bitPut;
	char snrHeader[64];
	int size;

	bitPut.PutBits( 0, 4 );
	if ( sound->samplerep == SIMEX_XAS_INT )
		bitPut.PutBits( SNDPLAYER_XAS, 4 );
	else if ( sound->samplerep == SIMEX_XAS0_INT )
	{
		SIMEXI_setlasterr( "Error writing SndPlayer header for XAS samplerep." );
		return -1;
	}
	else if ( sound->samplerep == SIMEX_EALAYER3PCM_INT )
		bitPut.PutBits( SNDPLAYER_EALAYER3PCM, 4 );
	else if ( sound->samplerep == SIMEX_EALAYER3SPIKE_INT )
		bitPut.PutBits( SNDPLAYER_EALAYER3SPIKE, 4 );
	else if ( sound->samplerep == SIMEX_EALAYER3_INT )
		bitPut.PutBits( SNDPLAYER_EALAYER3, 4 );
	else if ( sound->samplerep == SIMEX_EALAYER30_INT )
	{
		SIMEXI_setlasterr( "Error writing SndPlayer header for SND_SR_EALAYER3_INT samplerep." );
		return -1;
	}
	else if ( sound->samplerep == SIMEX_EAXMA )
		bitPut.PutBits( SNDPLAYER_EAXMA, 4 );
	else if ( sound->samplerep == SIMEX_GCADPCM )
		bitPut.PutBits( SNDPLAYER_GCADPCM, 4 );
	else
		bitPut.PutBits( SNDPLAYER_PCM, 4 );
	bitPut.PutBits( sound->channels - 1, 6 );
	bitPut.PutBits( sound->samplerate, 18 );
	if ( ( sound->playloc & SIMEX_PLAYLOC_RAM ) || !sound->playloc )
		bitPut.PutBits( SNDPLAYER_RAM, 2 );
	else if ( sound->playloc & SIMEX_PLAYLOC_STREAM )
		bitPut.PutBits( SNDPLAYER_STREAM, 2 );
	else
		bitPut.PutBits( SNDPLAYER_GIGASAMPLE, 2 );
	bitPut.PutBits( sound->loopstart >= 0, 1 );
	if ( sound->loopstart >= 0 )
		bitPut.PutBits( sound->loopend + 1, 29 );
	else
		bitPut.PutBits( sound->numsamples, 29 );
	if ( sound->loopstart >= 0 )
		bitPut.PutBits( sound->loopstart, 32 );
	if ( ( sound->playloc & SIMEX_PLAYLOC_STREAM ) && sound->loopstart >= 0 )
	{
		unsigned int loopPosition = bitPut.GetBitPosition();
		bitPut.PutBits( loopOffset, 32 );
	}
	if ( sound->playloc & SIMEX_PLAYLOC_GIGASAMPLE )
	{
		unsigned int position = bitPut.GetBitPosition();
		bitPut.PutBits( ramSamples, 32 );
		if ( sound->loopstart >= ramSamples )
		{
			position = bitPut.GetBitPosition();
			if ( sound->loopstart == ramSamples )
				bitPut.PutBits( 0, 32 );
			else
				bitPut.PutBits( loopOffset, 32 );
		}
	}
	size = bitPut.GetBytes( snrHeader, sizeof( snrHeader ) );
	if ( !Simex::FileHandle::Write( g, snrHeader, size ) )
	{
		SIMEXI_setlasterr( "Error writing SndPlayer header." );
		return -1;
	}
	return 0;
}

int AboutSndPlayer( SABOUT *about )
{
	about->Unknown000[0] = 0;
	about->Unknown000[1] = -1;
	about->Unknown008[0] = -1;
	about->importsamplereps[0] = SIMEX_XAS_INT;
	about->importsamplereps[1] = SIMEX_XAS0_INT;
	about->importsamplereps[2] = SIMEX_EALAYER3_INT;
	about->importsamplereps[3] = SIMEX_EALAYER30_INT;
	about->importsamplereps[4] = SIMEX_S16B_INT;
	about->importsamplereps[5] = SIMEX_EAXMA;
	about->importsamplereps[6] = SIMEX_EALAYER3PCM_INT;
	about->importsamplereps[7] = SIMEX_EALAYER3SPIKE_INT;
	about->importsamplereps[8] = SIMEX_GCADPCM;
	about->importsamplereps[9] = -1;
	about->Unknown020[0] = 0;
	about->Unknown020[1] = -1;
	about->Unknown028[0] = -1;
	about->exportsamplereps[0] = SIMEX_XAS_INT;
	about->exportsamplereps[1] = SIMEX_S16B_INT;
	about->exportsamplereps[2] = SIMEX_EAXMA;
	about->exportsamplereps[3] = SIMEX_GCADPCM;
	about->exportsamplereps[4] = SIMEX_EALAYER3_INT;
	about->exportsamplereps[5] = SIMEX_EALAYER3PCM_INT;
	about->exportsamplereps[6] = SIMEX_EALAYER3SPIKE_INT;
	about->exportsamplereps[7] = -1;
	about->Unknown040 = 1;
	about->Unknown044 = 1;
	about->maxchannels = 64;
	about->canimport = 1;
	about->canexport = 1;
	about->Unknown084_23 = 1;
	about->Unknown084_20 = 1;
	about->playlocram = 1;
	about->playlocstream = 1;
	about->playlocgigasample = 1;
	strcpy( about->name, "sndplayer" );
	strcpy( about->description, "SND Player" );
	return 1;
}

int ImportIsSndPlayer( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	int score = 50;
	Simex::FileHandle *handle = NULL;
	char fileName[FILE_NAME_SIZE];
	char buffer[64];
	SndPlayerHeaderInfo header;

	if ( !g )
		return 0;
	if ( Simex::FileHandle::Len( g ) < 8 )
		return 0;
	if ( strlen( filename ) >= sizeof( fileName ) || strlen( filename ) < 4 )
		return 0;
	strcpy( fileName, filename );
	_strrev( fileName );
	if ( fileName[0] == 'r' && fileName[1] == 'n' && fileName[2] == 's' && fileName[3] == '.' )
		score = 90;
	Simex::FileHandle::Read( g, buffer, sizeof( buffer ) );
	if ( ReadSndPlayerFileHeader( &header, buffer ) < 0 )
		return 0;
	if ( header.type == SNDPLAYER_STREAM || header.type == SNDPLAYER_GIGASAMPLE )
	{
		memset( srcSndPlayerSnsName, 0, sizeof( srcSndPlayerSnsName ) );
		ChangeSndPlayerFileExtension( srcSndPlayerSnsName, filename, "sns" );
	}
	if ( header.type == SNDPLAYER_STREAM )
	{
		handle = Simex::FileHandle::Open( srcSndPlayerSnsName );
		if ( !handle )
			score = 0;
		Simex::FileHandle::Close( handle );
	}
	else if ( header.type == SNDPLAYER_GIGASAMPLE )
	{
		handle = Simex::FileHandle::Open( srcSndPlayerSnsName );
		if ( !handle && header.ramSamples < header.numSamples )
			score = 0;
		Simex::FileHandle::Close( handle );
	}
	return score;
}

int ImportInfoSndPlayer( SINSTANCE *instance, SINFO **info, int element )
{
	char buffer[64];
	SSOUND *source;
	SndPlayerHeaderInfo header;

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
	source = ( *info )->sound[0];
	Simex::FileHandle::Seek( instance->g, 0 );
	if ( Simex::FileHandle::Len( instance->g ) < 8 )
	{
		SIMEXI_setlasterr( "Invalid SNR file detected." );
		return 0;
	}
	Simex::FileHandle::Read( instance->g, buffer, sizeof( buffer ) );
	if ( ReadSndPlayerFileHeader( &header, buffer ) < 0 )
	{
		SIMEXI_setlasterr( "Couldn't parse the SndPlayer header." );
		return 0;
	}
	source->version = header.version;
	source->gigasampleperiod = (float)header.ramSamples / header.sampleRate;
	source->numsamples = header.numSamples;
	source->channels = header.channels;
	source->samplerate = header.sampleRate;
	if ( header.loopStart >= 0 )
	{
		source->loopstart = header.loopStart;
		source->loopend = header.numSamples - 1;
	}
	if ( header.type == SNDPLAYER_RAM )
		source->playloc = SIMEX_PLAYLOC_RAM;
	else if ( header.type == SNDPLAYER_STREAM )
		source->playloc = SIMEX_PLAYLOC_STREAM;
	else
		source->playloc = SIMEX_PLAYLOC_GIGASAMPLE;
	if ( header.codec == SNDPLAYER_XAS )
		source->samplerep = SIMEX_XAS_INT;
	else if ( header.codec == SNDPLAYER_XAS0 )
		source->samplerep = SIMEX_XAS0_INT;
	else if ( header.codec == SNDPLAYER_EALAYER3PCM )
		source->samplerep = SIMEX_EALAYER3PCM_INT;
	else if ( header.codec == SNDPLAYER_EALAYER3SPIKE )
		source->samplerep = SIMEX_EALAYER3SPIKE_INT;
	else if ( header.codec == SNDPLAYER_EALAYER3 )
		source->samplerep = SIMEX_EALAYER3_INT;
	else if ( header.codec == SNDPLAYER_EALAYER30 )
		source->samplerep = SIMEX_EALAYER30_INT;
	else if ( header.codec == SNDPLAYER_EAXMA )
		source->samplerep = SIMEX_EAXMA;
	else if ( header.codec == SNDPLAYER_GCADPCM )
		source->samplerep = SIMEX_GCADPCM;
	else
		source->samplerep = SIMEX_S16B_INT;
	return 1;
}

int ImportReadSndPlayer( SINSTANCE *instance, SINFO *info, int element )
{
	SSOUND *pSnd;
	DecoderRegistry::DecoderHandle handle;
	char *buffer;
	SndPlayerHeaderInfo sndHeader;
	short *ppSamples[SIMEX_MAXCHANNELS];
	DecoderExtended *pDecoder;
	int offset;
	int success;
	int fileSize;
	int readBytes;
	SCOMPSTATE *channelstate[SIMEX_MAXCHANNELS] = { 0 };
	__int64 fileOffsets[SIMEX_MAXCHANNELS] = { 0 };
	System *system;
	char *pData;
	DecoderRegistry *decRegistry;
	unsigned int guid;

	buffer = NULL;
	pDecoder = NULL;
	success = 0;

	// The assignment keeps the unused parameter from being reported.
	element = element;
	pSnd = info->sound[0];
	if ( SIMEXI_allocatecompstate( channelstate, SIMEX_MAXCHANNELS ) < 0 )
		goto exit;
	if ( SIMEXI_allocatetracks( pSnd ) < 0 )
		goto exit;
	Simex::FileHandle::Seek( instance->g, 0 );
	fileSize = (int)Simex::FileHandle::Len( instance->g );
	if ( fileSize < 8 )
	{
		SIMEXI_setlasterr( "Invalid SNR file detected." );
		goto exit;
	}
	buffer = (char *)Simex::Allocator::Alloc( fileSize );
	if ( !buffer )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory." );
		goto exit;
	}
	if ( Simex::FileHandle::Read( instance->g, buffer, fileSize ) != fileSize )
		goto exit;
	if ( ReadSndPlayerFileHeader( &sndHeader, buffer ) < 0 )
	{
		SIMEXI_setlasterr( "Couldn't parse the SndPlayer header." );
		goto exit;
	}
	guid = 0;
	if ( pSnd->samplerep == SIMEX_XAS_INT )
		guid = 'Xas1';
	else if ( pSnd->samplerep == SIMEX_XAS0_INT )
		guid = 'Xas0';
	else if ( pSnd->samplerep == SIMEX_S16B_INT )
		guid = 'P6B0';
	else if ( pSnd->samplerep == SIMEX_EAXMA )
		guid = 'Xma0';
	else if ( pSnd->samplerep == SIMEX_EALAYER3PCM_INT )
		guid = 'L32P';
	else if ( pSnd->samplerep == SIMEX_EALAYER3SPIKE_INT )
		guid = 'L32S';
	else if ( pSnd->samplerep == SIMEX_EALAYER3_INT )
		guid = 'EL31';
	else if ( pSnd->samplerep == SIMEX_EALAYER30_INT )
		guid = 'EL30';
	else if ( pSnd->samplerep == SIMEX_GCADPCM )
		guid = 'Gca0';
	system = System::GetInstance();
	system->Lock();
	decRegistry = system->GetDecoderRegistry();
	handle = decRegistry->GetDecoderHandle( guid );
	pDecoder = decRegistry->DecoderExtendedFactory( handle, sndHeader.channels, 1, system );
	system->Unlock();

	if ( !pDecoder )
		goto exit;
	pData = sndHeader.data;
	offset = 0;
	if ( sndHeader.type == SNDPLAYER_RAM || sndHeader.type == SNDPLAYER_GIGASAMPLE )
	{
		fileOffsets[0] = sndHeader.data - buffer;
		readBytes = fileSize - (int)fileOffsets[0];
	}
	else
	{
		fileOffsets[0] = sndHeader.data - buffer;
		readBytes = 0;
	}
	for ( int file = 0; file < 2; ++file )
	{
		for ( int channel = 0; channel < sndHeader.channels; ++channel )
			ppSamples[channel] = pSnd->sample[channel] + offset;
		int decoded = ImportReadSndPlayerHelper( sndHeader, pDecoder, offset, pData, readBytes, ppSamples );
		if ( decoded < 0 )
			goto exit;
		offset += decoded;
		if ( offset == sndHeader.numSamples )
		{
			success = 1;
			file = 2;
		}
		else if ( offset < sndHeader.numSamples && file == 0 )
		{
			Simex::Allocator::Free( buffer );
			buffer = NULL;
			Simex::FileHandle *stream = Simex::FileHandle::Open( srcSndPlayerSnsName );
			if ( !stream )
			{
				SIMEXI_setlasterr( "Couldn't open SndPlayer stream file." );
				goto exit;
			}
			readBytes = (int)Simex::FileHandle::Len( stream );
			if ( readBytes <= 0 )
			{
				SIMEXI_setlasterr( "Invalid SndPlayer stream file detected." );
				Simex::FileHandle::Close( stream );
				goto exit;
			}
			buffer = (char *)Simex::Allocator::Alloc( readBytes );
			if ( !buffer )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory." );
				Simex::FileHandle::Close( stream );
				goto exit;
			}
			if ( Simex::FileHandle::Read( stream, buffer, readBytes ) != readBytes )
			{
				Simex::FileHandle::Close( stream );
				goto exit;
			}
			Simex::FileHandle::Close( stream );
			pData = buffer;
		}
		else
		{
			SIMEXI_setlasterr( "Couldn't import all data from SndPlayer files." );
			goto exit;
		}
	}
exit:
	if ( buffer )
		Simex::Allocator::Free( buffer );
	SIMEXI_freecompstate( channelstate, SIMEX_MAXCHANNELS );
	if ( pDecoder )
		pDecoder->Release();
	return success;
}

int ImportCloseSndPlayer( SINSTANCE *instance )
{
	return 1;
}

int ExportOpenSndPlayer( SINSTANCE *instance )
{
	return 1;
}

int ExportWriteSndPlayerHelper( SINSTANCE *instance, FileHandle **stream, SSOUND *sound, EncoderHelper *encoder, SeekTable *seekTable,
	int position, int count, int streaming, int flush, bool newFeed, int writeHeader, int *encoded,
	int *streamOpen, char *fileName, int *ramSamples )
{
	int written = 0;
	int samplePosition = position;
	int numFrames = count;
	*encoded = 0;
	FileHandle *file = *stream;
	if ( count <= 0 )
		return count;
	short **samples = (short **)Allocator::Alloc( sound->channels * sizeof( short * ) );
	if ( !samples )
		return -1;
	if ( sound->samplerep == SIMEX_EAXMA )
	{
		struct ChunkInfo
		{
			ChunkInfo *pNext;
			unsigned char *pData;
			int samples;
			int bytes;
			int seekSize;
		};

		for ( int i = 0; i < sound->channels; ++i )
			samples[i] = sound->sample[i] + samplePosition;
		int streams = ( sound->channels + 1 ) / 2;
		unsigned char *data = NULL;
		int dataSize = 0;
		unsigned char *seekData = NULL;
		int seekSize = 0;
		int encodedSamples = encoder->Encode( samples, &data, count, &dataSize, sound, &seekData, &seekSize );
		if ( encodedSamples < 0 )
			goto failed;
		{
			int flushed = encoder->Flush( &data, &dataSize, &seekData, &seekSize );
			if ( flushed < 0 )
				goto failed;
			encodedSamples += flushed;
		}
		ChunkInfo *chunk = (ChunkInfo *)seekData;
		int offset = 0;
		bool first = true;
		if ( sound->playloc & SIMEX_PLAYLOC_GIGASAMPLE )
		{
			int ramEnd = (int)( sound->samplerate * sound->gigasampleperiod );
			if ( position < ramEnd )
			{
				int remaining = ramEnd - position;
				if ( remaining < encodedSamples )
				{
					unsigned char pad[2048];
					memset( pad, -1, sizeof( pad ) );
					int bytes = 8;
					int blockSamples = -1;
					unsigned int header[2];
					__int64 blockPos = FileHandle::Tell( file );
					FileHandle::Write( file, header, 8 );
					for ( int iStream = 0; iStream < streams; ++iStream )
					{
						int numSamples = 0;
						unsigned int streamHeader = 0;
						__int64 streamPos = FileHandle::Tell( file );
						FileHandle::Write( file, &streamHeader, 4 );
						ChunkInfo *pChunk = chunk;
						unsigned char *pBlock = data;
						int size = 4;
						unsigned int rate = 0;
						while ( numSamples < remaining )
						{
							unsigned char *pStream = pBlock;
							unsigned int streamInfo;
							FileHandle::PutM( &streamInfo, *(unsigned int *)pStream, 4 );
							unsigned int streamSize = streamInfo >> 2;
							for ( int i = 0; i < iStream; ++i )
							{
								pStream += streamSize;
								unsigned int nextStreamInfo;
								FileHandle::PutM( &nextStreamInfo, *(unsigned int *)pStream, 4 );
								streamSize = nextStreamInfo >> 2;
							}
							int length = streamSize - 4;
							FileHandle::Write( file, pStream + 4, length );
							numSamples += pChunk->samples;
							int padding = 0;
							if ( numSamples < remaining )
							{
								padding = ( ( length + 2047 ) & ~2047 ) - length;
								FileHandle::Write( file, pad, padding );
							}
							else
							{
								unsigned int flags;
								FileHandle::PutM( &flags, *(unsigned int *)pStream, 4 );
								rate = flags & 3;
							}
							pBlock += pChunk->bytes;
							pChunk = pChunk->pNext;
							size += length + padding;
						}
						unsigned int streamWord;
						FileHandle::PutM( &streamWord, ( size << 2 ) | ( rate & 3 ), 4 );
						streamHeader = streamWord;
						__int64 end = FileHandle::Tell( file );
						FileHandle::Seek( file, streamPos );
						FileHandle::Write( file, &streamHeader, 4 );
						FileHandle::Seek( file, end );
						bytes += size;
						blockSamples = numSamples;
					}
					int endSample = position + blockSamples;
					int left = blockSamples;
					while ( left )
					{
						left -= chunk->samples;
						offset += chunk->bytes;
						chunk = chunk->pNext;
					}
					FileHandle::PutM( header, bytes, 4 );
					FileHandle::PutM( &header[1], blockSamples, 4 );
					__int64 end = FileHandle::Tell( file );
					FileHandle::Seek( file, blockPos );
					FileHandle::Write( file, header, 8 );
					FileHandle::Seek( file, end );
					*ramSamples = endSample;
					written = bytes;
					first = false;
					streaming = 1;
					char snr[FILE_NAME_SIZE];
					char sns[FILE_NAME_SIZE];
					AddExtToSndPlayerFile( snr, instance->filename, NULL, "snr" );
					AddExtToSndPlayerFile( sns, instance->filename, NULL, "sns" );
					AddExtToSndPlayerFile( fileName, instance->filename, "H", "snr" );
					FileHandle::Close( file );
					Rename( fileName, snr );
					AddExtToSndPlayerFile( fileName, instance->filename, "S", "sns" );
					Remove( fileName );
					*stream = FileHandle::WOpen( fileName );
					file = *stream;
					if ( !file )
						goto failed;
					*streamOpen = 1;
				}
				else
					*ramSamples = ramEnd;
			}
		}
		else
			*ramSamples = 0;
		while ( chunk )
		{
			int bytes = chunk->bytes + 8;
			int padding = 0;
			unsigned int flags = 0;
			if ( !chunk->pNext )
			{
				if ( streaming )
					flags = 0x80000000;
				if ( ( sound->playloc & SIMEX_PLAYLOC_STREAM ) || ( sound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) )
				{
					padding = ( ( bytes + 63 ) & ~63 ) - bytes;
					bytes += padding;
				}
			}
			unsigned int header[2];
			FileHandle::PutM( header, bytes | flags, 4 );
			FileHandle::PutM( &header[1], chunk->samples, 4 );
			FileHandle::Write( file, header, 8 );
			FileHandle::Write( file, data + offset, chunk->bytes );
			if ( padding > 0 )
			{
				unsigned char pad[64];
				memset( pad, 0, sizeof( pad ) );
				FileHandle::Write( file, pad, padding );
			}
			if ( seekTable )
				seekTable->AddEntry( bytes, chunk->samples, first, chunk->pData, chunk->seekSize );
			written += bytes;
			offset += chunk->bytes;
			chunk = chunk->pNext;
			first = false;
		}
		*encoded += encodedSamples;
	}
	else
	{
		while ( count )
		{
			unsigned int totalDataSize;
			unsigned int blockLength;
			if ( streaming )
			{
				double seconds = ( 2048.0f - 8.0f ) / encoder->GetAverageDataRate();
				numFrames = (int)( seconds * sound->samplerate );
				if ( numFrames < 1 )
					numFrames = 1;
				if ( numFrames > count )
					numFrames = count;
			}
			for ( int i = 0; i < sound->channels; ++i )
				samples[i] = sound->sample[i] + samplePosition;
			unsigned char *pEncodedData;
			unsigned char *pFlushedData;
			pEncodedData = NULL;
			pFlushedData = NULL;
			int encodedBytes = 0;
			int flushBytes = 0;
			unsigned char *seekData = NULL;
			unsigned char *flushSeekData = NULL;
			int seekBytes = 0;
			int flushSeekBytes = 0;
			int framesWritten = encoder->Encode( samples, &pEncodedData, numFrames, &encodedBytes, sound, &seekData, &seekBytes );
			if ( framesWritten < 0 )
				goto failed;
			count -= numFrames;
			samplePosition += numFrames;
			int padding = 0;
			if ( encodedBytes > 0 || flush )
			{
				if ( count <= 0 )
				{
					if ( flush )
					{
						int flushed = encoder->Flush( &pFlushedData, &flushBytes, &flushSeekData, &flushSeekBytes );
						if ( flushed < 0 )
							goto failed;
						framesWritten += flushed;
					}
					blockLength = encodedBytes + flushBytes + 8;
					totalDataSize = blockLength;
					if ( streaming )
						blockLength |= 0x80000000;
				}
				else
				{
					blockLength = encodedBytes + 8;
					totalDataSize = blockLength;
				}
				written += encodedBytes + flushBytes;
				bool hasData = totalDataSize > 8;
				if ( writeHeader && hasData )
				{
					unsigned int header[2];
					written += 8;
					if ( count <= 0 && streaming )
					{
						padding = ( 64 - written % 64 ) % 64;
						blockLength += padding;
						totalDataSize += padding;
						written += padding;
					}
					__int64 blockPos = FileHandle::Tell( file );
					FileHandle::PutM( header, blockLength, 4 );
					FileHandle::PutM( &header[1], framesWritten, 4 );
					FileHandle::Write( file, header, 8 );
				}
				if ( seekTable && hasData )
				{
					int size = seekBytes + flushSeekBytes;
					if ( sound->samplerep == SIMEX_EALAYER3_INT )
						size -= 2;
					else if ( sound->samplerep == SIMEX_EALAYER3PCM_INT || sound->samplerep == SIMEX_EALAYER3SPIKE_INT )
					{
						int entries = size / 2;
						size = 0;
						int offset = 0;
						int sum = 0;
						int num = 0;
						for ( int i = 0; i < entries; ++i )
						{
							if ( num == 10 )
							{
								unsigned char *entry = seekData + size;
								entry[0] = (unsigned char)( sum >> 8 );
								entry[1] = (unsigned char)sum;
								size += 2;
								sum = 0;
								num = 0;
							}
							short length;
							ENDIAN::FromBig( length, seekData + offset );
							sum += length;
							offset += 2;
							++num;
						}
					}
					seekTable->AddEntry( totalDataSize, framesWritten, newFeed, seekData, size );
					if ( framesWritten > 0 )
						newFeed = false;
				}
			}
			*encoded += framesWritten;
			FileHandle::Write( file, pEncodedData, encodedBytes );
			if ( count <= 0 && flush )
				FileHandle::Write( file, pFlushedData, flushBytes );
			if ( padding )
			{
				unsigned char pad[64];
				memset( pad, 0, sizeof( pad ) );
				FileHandle::Write( file, pad, padding );
			}
		}
	}
	Allocator::Free( samples );
	return written;

failed:
	Allocator::Free( samples );
	SIMEXI_setlasterr( "Could not encode SndPlayer samples." );
	return -1;
}

int ExportWriteSndPlayer( SINSTANCE *instance, SINFO *info, int element )
{
	SSOUND *pSound;
	int ramWritten;
	SeekTable *seekTable;
	FileHandle *seekFile;
	bool seekable;
	bool newFeed;
	int ramSamples;
	int streamOpen;
	int empty;
	EncoderHelper *pCodec = NULL;
	int totalBytesWritten;
	int framesToWrite;
	int total;
	unsigned int size;
	int offset;
	int loopOffset;
	SCOMPSTATE *channelState[SIMEX_MAXCHANNELS] = { 0 };
	char snsfilename[FILE_NAME_SIZE];
	void *snrData = NULL;
	int flush;
	char snrfilename[FILE_NAME_SIZE];
	char tempName[FILE_NAME_SIZE];
	int loopBlock;
	int encodedSamples;
	int streaming;
	FileHandle *stream = NULL;

	totalBytesWritten = 0;
	loopOffset = -1;
	ramSamples = 0;
	seekTable = NULL;

	if ( element )
	{
		SIMEXI_setlasterr( "TBD files can only contain element 0." );
		goto exit;
	}
	pSound = info->sound[0];
	if ( SIMEXI_allocatecompstate( channelState, SIMEX_MAXCHANNELS ) < 0 )
		goto exit;
	if ( pSound->samplerep == SIMEX_XAS_INT )
		pCodec = EncoderHelper::CreateInstance( pSound, 'Xas1' );
	else if ( pSound->samplerep == SIMEX_XAS0_INT )
	{
		SIMEXI_setlasterr( "Error creating Deprecated XAS encoder." );
		goto exit;
	}
	else if ( pSound->samplerep == SIMEX_S16B_INT )
		pCodec = EncoderHelper::CreateInstance( pSound, 'P6B0' );
	else if ( pSound->samplerep == SIMEX_EAXMA )
		pCodec = EncoderHelper::CreateInstance( pSound, 'EXm0' );
	else if ( pSound->samplerep == SIMEX_EALAYER3PCM_INT )
		pCodec = EncoderHelper::CreateInstance( pSound, 'L32P' );
	else if ( pSound->samplerep == SIMEX_EALAYER3SPIKE_INT )
		pCodec = EncoderHelper::CreateInstance( pSound, 'L32S' );
	else if ( pSound->samplerep == SIMEX_EALAYER3_INT )
		pCodec = EncoderHelper::CreateInstance( pSound, 'EL31' );
	else if ( pSound->samplerep == SIMEX_EALAYER30_INT )
	{
		SIMEXI_setlasterr( "Error creating Deprecated EALayer3 encoder." );
		goto exit;
	}
	else if ( pSound->samplerep == SIMEX_GCADPCM )
	{
		if ( ( pSound->playloc & SIMEX_PLAYLOC_STREAM ) || ( pSound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) )
		{
			SIMEXI_setlasterr( "GCADPCM does not support stream nor giga sample." );
			totalBytesWritten = 0;
			goto exit;
		}
		if ( pSound->channels > 6 )
		{
			SIMEXI_setlasterr( "GCADPCM does not support more than 5.1 channel sample." );
			totalBytesWritten = 0;
			goto exit;
		}
		pCodec = EncoderHelper::CreateInstance( pSound, 'Gca0' );
	}

	if ( !pCodec )
	{
		SIMEXI_setlasterr( "Could not create SndPlayer encoder." );
		goto exit;
	}
	if ( pSound->seekable && !( pSound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) && pSound->loopstart < 0 )
	{
		seekable = true;
		if ( !pCodec->IsSeekable() )
		{
			SIMEXI_warningcb( "The chosen codec does not yet support seeking. No seek table will be created.\n" );
			seekable = false;
		}
	}
	else
		seekable = false;

	AddExtToSndPlayerFile( snrfilename, instance->filename, NULL, "snr" );
	Remove( snrfilename );
	AddExtToSndPlayerFile( snsfilename, instance->filename, NULL, "sns" );
	Remove( snsfilename );
	AddExtToSndPlayerFile( tempName, instance->filename, "H", "snr" );
	Remove( tempName );
	stream = FileHandle::WOpen( tempName );
	if ( !stream )
		goto failed;
	seekFile = NULL;
	if ( seekable )
	{
		char seekName[FILE_NAME_SIZE];
		AddExtToSndPlayerFile( seekName, instance->filename, NULL, "sek" );
		Remove( seekName );
		seekFile = FileHandle::WOpen( seekName );
		void *memory = seekFile ? Allocator::Alloc( sizeof( SeekTable ) ) : NULL;
		if ( !memory )
		{
			if ( seekFile )
				FileHandle::Close( seekFile );
			SIMEXI_setlasterr( "Could not create SndPlayer seek table." );
			goto exit;
		}
		seekTable = new ( memory ) SeekTable( seekFile );
		seekTable->mVersion = pCodec->GetSeekDataVersion();
		seekTable->mLatency = pCodec->GetMaxLatency();
	}
	if ( ( pSound->playloc & SIMEX_PLAYLOC_STREAM ) || ( pSound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) )
		pCodec->SetIsChunked( true );
	else
		pCodec->SetIsChunked( false );
	offset = 0;
	encodedSamples = 0;
	loopBlock = 0;
	flush = 0;
	streamOpen = 0;
	ramWritten = 0;
	newFeed = true;
	if ( pSound->loopstart >= 0 )
		total = pSound->loopend + 1;
	else
		total = pSound->numsamples;

	if ( ( pSound->playloc & SIMEX_PLAYLOC_RAM ) || !pSound->playloc || ( pSound->playloc & SIMEX_PLAYLOC_STREAM ) )
	{
		if ( pSound->gigasampleperiod > 0.0f )
			SIMEXI_warningcb( "    NOTE: This is not a Gigasample file, therefore the period of %f is ignored.\n", pSound->gigasampleperiod );
	}
	else
	{
		if ( pSound->gigasampleperiod <= 0.0f )
		{
			SIMEXI_warningcb( "    NOTE: No Gigasample in-RAM period specified. Using default of 1 second.\n" );
			pSound->gigasampleperiod = 1.0f;
		}
		ramSamples = (int)( pSound->samplerate * pSound->gigasampleperiod );
		if ( ramSamples > total )
			ramSamples = total;
	}

	while ( offset < total )
	{
		__int64 endPosition;
		float progress;
		int numEncoded;
		__int64 startOffset;
		int bytesWritten;

		if ( !streamOpen && ( pSound->playloc == SIMEX_PLAYLOC_STREAM || ( ramWritten && ( pSound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) ) ) )
		{
			FileHandle::Close( stream );
			Rename( tempName, snrfilename );
			AddExtToSndPlayerFile( tempName, instance->filename, "S", "sns" );
			Remove( tempName );
			stream = FileHandle::WOpen( tempName );
			if ( !stream )
				goto failed;
			streamOpen = 1;
		}
		if ( ( pSound->playloc & SIMEX_PLAYLOC_RAM ) || !pSound->playloc || ( pSound->playloc & SIMEX_PLAYLOC_STREAM ) )
		{
			streaming = pSound->playloc == SIMEX_PLAYLOC_STREAM;
			if ( pSound->loopstart >= 0 )
			{
				if ( pSound->samplerep == SIMEX_GCADPCM )
				{
					SIMEX_filtertruncatesustainendsound( pSound );
					total = framesToWrite = pSound->numsamples;
				}
				else if ( offset < pSound->loopstart )
				{
					framesToWrite = pSound->loopstart;
					loopBlock = 1;
				}
				else
					framesToWrite = pSound->loopend - pSound->loopstart + 1;
			}
			else
				framesToWrite = pSound->numsamples;
			flush = 1;
		}
		else if ( pSound->samplerep == SIMEX_EAXMA )
		{
			flush = 1;
			streaming = 0;
			if ( pSound->loopstart >= 0 )
			{
				if ( offset < pSound->loopstart )
				{
					framesToWrite = pSound->loopstart;
					if ( ramSamples < pSound->loopstart )
					{
						loopBlock = 1;
						streaming = 1;
						pCodec->SetIsChunked( true );
					}
					else
						pCodec->SetIsChunked( false );
				}
				else
				{
					framesToWrite = pSound->loopend - pSound->loopstart + 1;
					pCodec->SetIsChunked( true );
					if ( ramSamples <= offset )
						streaming = 1;
				}
			}
			else
				framesToWrite = total;
		}
		else if ( pSound->loopstart < 0 )
		{
			if ( offset < ramSamples )
			{
				framesToWrite = total < ramSamples ? total : ramSamples;
				streaming = 0;
				flush = total <= ramSamples;
			}
			else
			{
				framesToWrite = total - offset;
				streaming = 1;
				flush = 1;
			}
		}
		else if ( offset < ramSamples )
		{
			if ( pSound->loopstart < ramSamples )
			{
				framesToWrite = offset < pSound->loopstart ? pSound->loopstart : ramSamples - pSound->loopstart;
				loopBlock = offset < pSound->loopstart;
				streaming = 0;
				flush = offset < pSound->loopstart;
				if ( offset + framesToWrite - 1 == pSound->loopend )
					flush = 1;
			}
			else
			{
				framesToWrite = ramSamples;
				loopBlock = 1;
				streaming = 0;
				flush = 0;
			}
		}
		else if ( offset < pSound->loopstart )
		{
			framesToWrite = pSound->loopstart - offset;
			loopBlock = 1;
			streaming = 1;
			flush = 1;
		}
		else
		{
			framesToWrite = pSound->loopend - offset + 1;
			loopBlock = 0;
			streaming = 1;
			flush = 1;
		}

		startOffset = FileHandle::Tell( stream );
		bytesWritten = ExportWriteSndPlayerHelper( instance, &stream, pSound, pCodec, seekTable, offset, framesToWrite, streaming, flush, newFeed, 1,
			&numEncoded, &streamOpen, tempName, &ramSamples );
		if ( bytesWritten < 0 )
			goto failed;
		totalBytesWritten += bytesWritten;
		newFeed = flush != 0;
		if ( loopOffset < 0 )
		{
			if ( loopBlock && streaming )
			{
				endPosition = FileHandle::Tell( stream );
				loopOffset = (int)( endPosition - startOffset );
			}
			if ( !pSound->loopstart )
				loopOffset = 0;
		}
		offset += framesToWrite;
		encodedSamples += numEncoded;
		progress = offset * 100.0f / total;
		SIMEXI_progresscb( RoundToInt( progress ) );
		if ( numEncoded < framesToWrite )
		{
			if ( pSound->playloc & SIMEX_PLAYLOC_GIGASAMPLE )
			{
				int addHeader = numEncoded == 0;
				int extra = 0;
				while ( extra <= 0 && offset < total )
				{
					if ( offset + 1 == pSound->loopstart )
						flush = 1;
					int extraBytes = ExportWriteSndPlayerHelper( instance, &stream, pSound, pCodec, seekTable, offset, 1, streaming, flush, newFeed,
						addHeader, &extra, &streamOpen, tempName, &ramSamples );
					if ( extraBytes < 0 )
						goto failed;
					++offset;
					bytesWritten += extraBytes;
					totalBytesWritten += extraBytes;
					newFeed = flush != 0;
				}
				encodedSamples += extra;
				ramSamples = encodedSamples;
				if ( !addHeader )
				{
					char blockDataSize[4];
					char sampleCount[4];
					endPosition = FileHandle::Tell( stream );
					FileHandle::Seek( stream, startOffset );
					FileHandle::PutM( blockDataSize, bytesWritten, 4 );
					FileHandle::Write( stream, blockDataSize, 4 );
					FileHandle::PutM( sampleCount, numEncoded + extra, 4 );
					FileHandle::Write( stream, sampleCount, 4 );
					FileHandle::Seek( stream, endPosition );
				}
			}
			else
			{
				SIMEXI_setlasterr( "Unexpected behavior: Encoded less frames than requested in non-gigasample data export." );
				goto failed;
			}
		}
		if ( ( pSound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) && offset >= ramSamples )
			ramWritten = 1;
	}

	empty = 0;
	FileHandle::Seek( stream, 0 );
	if ( !FileHandle::Len( stream ) )
		empty = 1;
	FileHandle::Close( stream );
	if ( empty )
		Remove( tempName );
	else if ( streamOpen )
		Rename( tempName, snsfilename );
	else
		Rename( tempName, snrfilename );
	pCodec->Release();
	pCodec = NULL;
	stream = FileHandle::Open( snrfilename );
	if ( !stream )
	{
		SIMEXI_setlasterr( "Error reopening SndPlayer SNR file for header update." );
		totalBytesWritten = 0;
		goto exit;
	}
	size = (unsigned int)FileHandle::Len( stream );
	snrData = NULL;
	if ( size > 0 )
	{
		snrData = Allocator::Alloc( size );
		if ( !snrData || FileHandle::Read( stream, snrData, size ) != size )
			goto failed;
	}
	FileHandle::Close( stream );
	Remove( snrfilename );
	AddExtToSndPlayerFile( tempName, instance->filename, "H", "snr" );
	Remove( tempName );
	stream = FileHandle::WOpen( tempName );
	if ( !stream )
		goto failed;
	if ( WriteHeaderSndPlayer( pSound, stream, loopOffset, ramSamples ) < 0 )
	{
		SIMEXI_setlasterr( "Error writing the header file." );
		totalBytesWritten = 0;
		goto exit;
	}
	if ( size > 0 )
	{
		FileHandle::Write( stream, snrData, size );
	}
	FileHandle::Close( stream );
	stream = NULL;
	Rename( tempName, snrfilename );
	if ( seekable )
	{
		seekTable->Write();
		FileHandle::Close( seekFile );
		seekTable->~SeekTable();
		Allocator::Free( seekTable );
		seekTable = NULL;
	}
	goto exit;

failed:
	totalBytesWritten = 0;
exit:
	if ( pCodec )
		pCodec->Release();
	if ( stream )
		FileHandle::Close( stream );
	if ( snrData )
		Allocator::Free( snrData );
	SIMEXI_freecompstate( channelState, SIMEX_MAXCHANNELS );
	if ( seekTable )
	{
		FileHandle::Close( seekFile );
		seekTable->~SeekTable();
		Allocator::Free( seekTable );
	}
	return totalBytesWritten;
}

}
