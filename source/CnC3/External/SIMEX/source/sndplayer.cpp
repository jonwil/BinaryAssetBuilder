#include <stdio.h>
#include <string.h>

#include <rw/audio/core/private/bitgetter.h>
#include <rw/audio/core/decoderextended.h>
#include <rw/audio/core/decoderregistry.h>

#include "encoderhelper.h"
#include "simexi.h"

namespace Simex
{

using namespace rw::audio::core;

char srcSndPlayerSnsName[GFILENAME_SIZE];

enum SndPlayerCodec
{
	SNDPLAYER_XAS0,
	SNDPLAYER_EALAYER30,
	SNDPLAYER_PCM,
	SNDPLAYER_EAXMA,
	SNDPLAYER_XAS,
	SNDPLAYER_EALAYER3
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
	unsigned char mBitBuffer[1024];
};

static int WriteHeaderSndPlayer( SSOUND *sound, GSTREAM *g, int loopOffset, int ramSamples );

void AddExtToSndPlayerFile( char *dest, char *name, char *suffix, char *extension )
{
	strcpy( dest, name );
	if ( suffix )
		strcat( dest, suffix );
	strcat( dest, "." );
	strcat( dest, extension );
}

void ChangeSndPlayerFileExtension( char *dest, char *name, char *extension )
{
	char filename[GFILENAME_SIZE];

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
		info->codec != SNDPLAYER_EAXMA && info->codec != SNDPLAYER_PCM )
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
		gputm( &blockBytes, *pSrc++, 4 );
		gputm( &numBlockSamples, *pSrc++, 4 );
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

unsigned int XmaCopyBitsSkippingPacketHeaders( void *src, unsigned int srcPosition, void *dst,
	unsigned int dstPosition, unsigned int numBits, int lastBit, int *pLastBit, bool *pSkipHeader )
{
	unsigned int i;
	unsigned int startBitPosition;
	unsigned char *pSrc = (unsigned char *)src + ( srcPosition >> 3 );
	unsigned char *pDst = (unsigned char *)dst + ( dstPosition >> 3 );
	startBitPosition = ( srcPosition >> 3 ) << 3;
	*pLastBit = -1;

	rw::audio::core::BitGetter reader;
	reader.SetBitBuffer( pSrc );
	reader.GetBits( srcPosition % 8 );
	unsigned int numPackets = ( ( srcPosition + numBits ) >> 14 ) - ( srcPosition >> 14 );
	for ( i = 0; i < numPackets + 1 && numBits > 0; ++i )
	{
		unsigned int count = ( ( ( srcPosition >> 14 ) + 1 ) << 14 ) - srcPosition;
		if ( count > numBits )
			count = numBits;
		numBits -= count;
		srcPosition += count;
		if ( dstPosition % 8 )
		{
			unsigned int shift = 8 - dstPosition % 8;
			unsigned int numToCopy = 0;
			int increment = 0;
			if ( shift > count )
			{
				increment = 0;
				numToCopy = count;
				shift -= count;
			}
			else
			{
				numToCopy = shift;
				shift = 0;
				increment = 1;
			}
			*pDst &= ~( ( 1 << ( shift + numToCopy ) ) - 1 );
			unsigned char bits = (unsigned char)reader.GetBits( numToCopy );
			*pLastBit = bits & 1;
			bits <<= shift;
			*pDst |= bits;
			pDst += increment;
			count -= numToCopy;
			dstPosition += numToCopy;
		}
		while ( count >= 8 )
		{
			*pDst = (unsigned char)reader.GetBits( 8 );
			count -= 8;
			dstPosition += 8;
			*pLastBit = *pDst & 1;
			++pDst;
		}
		if ( count )
		{
			unsigned int bits = reader.GetBits( count );
			*pLastBit = bits & 1;
			*pDst = (unsigned char)( ( bits << ( 8 - count ) ) & 0xff );
			dstPosition += count;
		}
		if ( ( reader.GetBitPosition() + startBitPosition ) % 16384 == 0 )
		{
			reader.GetBits( 32 );
			srcPosition += 32;
			if ( !*pLastBit && !numBits )
				*pSkipHeader = false;
		}
	}
	if ( lastBit == 0 )
	{
		if ( dstPosition % 8 )
		{
			unsigned int mask = ~( ( 1 << ( 9 - dstPosition % 8 ) ) - 1 );
			*pDst &= (unsigned char)mask;
		}
		else
		{
			--pDst;
			*pDst &= 0xfe;
			++pDst;
		}
	}
	else if ( lastBit == 1 )
	{
		if ( dstPosition % 8 )
			*pDst |= 1 << ( 8 - dstPosition % 8 );
		else
		{
			--pDst;
			*pDst |= 1;
			++pDst;
		}
	}
	startBitPosition += reader.GetBitPosition();
	return startBitPosition;
}

int ExportWriteSndPlayerHelper( GSTREAM **stream, SSOUND *sound, EncoderHelper *encoder,
	int position, int count, int streaming, int flush, int writeHeader, int *encoded,
	int *streamOpen, char *fileName, int *ramSamples )
{
	__int64 streamPosition;
	int samplePosition;
	int numFrames;
	__int64 blockPos;
	unsigned int blockLength;
	float maxBlockSize;
	int written;
	GSTREAM *file;
	short **samples;

	maxBlockSize = 2048.0f;
	written = 0;
	samplePosition = position;
	numFrames = count;
	blockPos = 0;
	streamPosition = 0;
	blockLength = 0;
	*encoded = 0;
	file = *stream;
	if ( count <= 0 )
		return count;
	samples = (short **)galloc( sound->channels * sizeof( short * ) );
	if ( !samples )
		return -1;
	if ( sound->samplerep == SIMEX_EAXMA && streaming )
	{
		unsigned int bytes = 0;
		while ( count )
		{
			for ( int i = 0; i < sound->channels; ++i )
				samples[i] = sound->sample[i] + samplePosition;
			unsigned int ramEnd;
			int dataSize;
			int numBytesFlushed;
			unsigned int currentPosition;
			int blockCount;
			bool skipToNextPacket;
			unsigned int streamFlags;
			unsigned int numStreams;
			int encodedSamples;
			unsigned int iStream;
			int inputOffset;
			unsigned char *pEncodedData;
			unsigned char *pFlushedData;
			unsigned int totalDataSize;
			bool first;
			unsigned int numSamplesToWrite;

			pEncodedData = NULL;
			pFlushedData = NULL;
			dataSize = 0;
			numBytesFlushed = 0;
			iStream = 0;
			encodedSamples = encoder->Encode( samples, &pEncodedData, numFrames, &dataSize, sound );
			flush = 1;
			if ( encodedSamples < 0 )
				goto failed;
			count -= numFrames;
			samplePosition += numFrames;
			if ( count <= 0 )
			{
				if ( flush )
				{
					int flushed = encoder->Flush( &pFlushedData, &numBytesFlushed );
					if ( flushed < 0 )
						goto failed;
					encodedSamples += flushed;
				}
				blockLength = dataSize + numBytesFlushed + 8;
				totalDataSize = blockLength;
				blockLength |= 0x80000000;
				dataSize += numBytesFlushed;
			}
			else
			{
				blockLength = dataSize + 8;
				totalDataSize = blockLength;
			}

			numStreams = ( sound->channels + 1 ) >> 1;
			unsigned int srcBitOffset[SIMEX_MAXCHANNELS / 2] = { 0 };
			unsigned int dstPosition[SIMEX_MAXCHANNELS / 2] = { 0 };
			unsigned int streamSizes[SIMEX_MAXCHANNELS / 2] = { 0 };
			unsigned char *pStreams[SIMEX_MAXCHANNELS / 2] = { 0 };
			streamFlags = 0;
			blockCount = 0;
			inputOffset = 0;
			srcBitOffset[0] = 32;
			pStreams[0] = pFlushedData + 4;
			for ( iStream = 0; iStream < numStreams; ++iStream )
			{
				unsigned int streamHeader = 0;
				unsigned int raw = *(unsigned int *)&pFlushedData[inputOffset];
				gputm( &streamHeader, raw, 4 );
				streamSizes[iStream] = streamHeader >> 2;
				if ( iStream < numStreams - 1 )
				{
					inputOffset += streamSizes[iStream];
					srcBitOffset[iStream + 1] += 32;
					pStreams[iStream + 1] = &pFlushedData[inputOffset + 4];
				}
				streamFlags = streamHeader & 3;
			}

			numSamplesToWrite = numFrames + 384;
			currentPosition = position;
			first = true;
			skipToNextPacket = true;
			ramEnd = (unsigned int)( (double)sound->samplerate * sound->gigasampleperiod );
			ramEnd += 384;
			ramEnd += 511;
			ramEnd = ( ramEnd >> 9 ) << 9;
			ramEnd -= 384;
			if ( currentPosition >= ramEnd )
			{
				// The stream has already reached the end of the RAM portion.
			}
			else
			{
				ramEnd = (unsigned int)( (double)sound->samplerate * sound->gigasampleperiod );
				ramEnd += 384;
				ramEnd += 511;
				ramEnd -= currentPosition;
				ramEnd = ( ramEnd >> 9 ) << 9;
				ramEnd += currentPosition;
				ramEnd -= 384;
			}
			*ramSamples = ramEnd;
			while ( numSamplesToWrite )
			{
				bytes = 0;
				unsigned int blockSamples = 5120;
				if ( ( sound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) && currentPosition < ramEnd )
				{
					streaming = 0;
					blockSamples = ramEnd - currentPosition + ( first ? 384 : 0 );
				}
				if ( blockSamples > numSamplesToWrite )
					blockSamples = numSamplesToWrite;
				unsigned int blockFrames = ( blockSamples + 511 ) >> 9;
				if ( writeHeader && totalDataSize > 8 )
				{
					unsigned int header[2];
					blockPos = gtell( file );
					gputm( header, 0, 4 );
					gputm( &header[1], blockSamples, 4 );
					gwrite( file, header, 8 );
				}
				for ( iStream = 0; iStream < numStreams; ++iStream )
				{
					int payloadBytes = 0;
					unsigned int packetHeaderBits = 0;
					int placeholder;
					unsigned int frame = 0;
					unsigned char xmaPacketBuffer[2048];
					streamPosition = gtell( file );
					placeholder = 0;
					gwrite( file, &placeholder, 4 );
					bytes += 4;
					written += 4;
					memset( xmaPacketBuffer, 0, sizeof( xmaPacketBuffer ) );
					gputm( &packetHeaderBits, 0x08000000, 4 );
					*(unsigned int *)xmaPacketBuffer = packetHeaderBits;
					dstPosition[iStream] = 32;
					for ( frame = 0; frame < blockFrames; ++frame )
					{
						unsigned int bitCount = 0;
						int last = -1;
						unsigned int srcByte = srcBitOffset[iStream] >> 3;
						unsigned int byte0 = srcByte;
						unsigned int byte1 = srcByte + 1;
						unsigned int byte2 = srcByte + 2;
						if ( !( byte1 & 2047 ) )
						{
							byte1 += 4;
							byte2 += 4;
						}
						else if ( !( byte2 & 2047 ) )
							byte2 += 4;
						bitCount = ( pStreams[iStream][byte0] << 16 ) | ( pStreams[iStream][byte1] << 8 ) | pStreams[iStream][byte2];
						bitCount >>= 9 - srcBitOffset[iStream] % 8;
						bitCount &= 0x7fff;
						int hasMore = frame != blockFrames - 1;
						if ( bitCount + dstPosition[iStream] <= 16384 )
						{
							int nextBit;
							if ( bitCount + dstPosition[iStream] == 16384 )
								nextBit = 0;
							else
								nextBit = hasMore;
							srcBitOffset[iStream] = XmaCopyBitsSkippingPacketHeaders( pStreams[iStream], srcBitOffset[iStream], xmaPacketBuffer,
								dstPosition[iStream], bitCount, nextBit, &last, &skipToNextPacket );
							dstPosition[iStream] += bitCount;
							if ( !last )
							{
								if ( !skipToNextPacket )
									skipToNextPacket = true;
								else
								{
									if ( srcBitOffset[iStream] % 16384 )
									{
										srcBitOffset[iStream] &= 0xffffc000;
										srcBitOffset[iStream] += 16384;
									}
									srcBitOffset[iStream] += 32;
									skipToNextPacket = true;
								}
							}
						}
						else
						{
							unsigned int bitsRemaining = 16384 - dstPosition[iStream];
							srcBitOffset[iStream] = XmaCopyBitsSkippingPacketHeaders( pStreams[iStream], srcBitOffset[iStream], xmaPacketBuffer,
								dstPosition[iStream], bitsRemaining, -1, &last, &skipToNextPacket );
							packetHeaderBits = 0;
							gwrite( file, xmaPacketBuffer, 2048 );
							payloadBytes += 2048;
							bytes += 2048;
							written += 2048;
							memset( xmaPacketBuffer, 0, sizeof( xmaPacketBuffer ) );
							unsigned int headerBits = 0;
							if ( hasMore )
							{
								headerBits = 0x08000000;
								if ( bitsRemaining )
									headerBits |= ( bitCount - bitsRemaining ) << 11;
							}
							else
								headerBits = 0x22000000;
							gputm( &packetHeaderBits, headerBits, 4 );
							*(unsigned int *)xmaPacketBuffer = packetHeaderBits;
							dstPosition[iStream] = 32;
							if ( !last && !skipToNextPacket )
								skipToNextPacket = true;
							int nextBit;
							if ( bitsRemaining > 0 )
								nextBit = 0;
							else
								nextBit = hasMore;
							srcBitOffset[iStream] = XmaCopyBitsSkippingPacketHeaders( pStreams[iStream], srcBitOffset[iStream], xmaPacketBuffer,
								dstPosition[iStream], bitCount - bitsRemaining, nextBit, &last, &skipToNextPacket );
							if ( !last )
							{
								if ( !skipToNextPacket )
									skipToNextPacket = true;
								else
								{
									if ( srcBitOffset[iStream] % 16384 )
									{
										srcBitOffset[iStream] &= 0xffffc000;
										srcBitOffset[iStream] += 16384;
									}
									srcBitOffset[iStream] += 32;
									skipToNextPacket = true;
								}
							}
							dstPosition[iStream] += bitCount - bitsRemaining;
						}
					}
					gwrite( file, xmaPacketBuffer, ( dstPosition[iStream] + 7 ) >> 3 );
					bytes += ( dstPosition[iStream] + 7 ) >> 3;
					written += ( dstPosition[iStream] + 7 ) >> 3;
					payloadBytes += ( dstPosition[iStream] + 7 ) >> 3;
					__int64 streamEnd = gtell( file );
					gseek( file, streamPosition );
					unsigned int streamSizeField = payloadBytes;
					streamSizeField += 4;
					streamSizeField <<= 2;
					streamSizeField |= streamFlags;
					unsigned int rawValue = streamSizeField;
					gputm( &streamSizeField, rawValue, 4 );
					gwrite( file, &streamSizeField, 4 );
					gseek( file, streamEnd );
				}
				numSamplesToWrite -= blockSamples;
				currentPosition += blockSamples;
				__int64 endPosition = gtell( file );
				gseek( file, blockPos );
				bytes += 8;
				written += 8;
				if ( !numSamplesToWrite && ( !( sound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) || currentPosition > ramEnd + ( first ? 384 : 0 ) ) )
					bytes |= 0x80000000;
				unsigned int blockHdr[2];
				gputm( blockHdr, bytes, 4 );
				if ( first )
					gputm( &blockHdr[1], blockSamples - 384, 4 );
				else
					gputm( &blockHdr[1], blockSamples, 4 );
				gwrite( file, blockHdr, 8 );
				gseek( file, endPosition );
				++blockCount;
				if ( ( sound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) && currentPosition == ramEnd + ( first ? 384 : 0 ) && numSamplesToWrite )
				{
					char snr[GFILENAME_SIZE];
					char sns[GFILENAME_SIZE];
					AddExtToSndPlayerFile( snr, SIMEXfilename, NULL, "snr" );
					AddExtToSndPlayerFile( sns, SIMEXfilename, NULL, "sns" );
					AddExtToSndPlayerFile( fileName, SIMEXfilename, "H", "snr" );
					gclose( file );
					grename( fileName, snr );
					AddExtToSndPlayerFile( fileName, SIMEXfilename, "S", "sns" );
					gremove( fileName );
					*stream = gwopen( fileName );
					file = *stream;
					if ( !file )
						goto failed;
					streaming = 1;
					*streamOpen = 1;
					written = 0;
				}
				first = false;
			}
			*encoded += encodedSamples;
		}
		if ( streaming )
		{
			int paddedSize = ( ( written + 63 ) / 64 ) << 6;
			int padding = paddedSize - written;
			if ( padding > 0 )
			{
				void *pad = galloc( padding );
				memset( pad, 0, padding );
				gwrite( file, pad, padding );
				written = paddedSize;
				gfree( pad );
			}
			__int64 end = gtell( file );
			gseek( file, blockPos );
			blockLength = bytes;
			blockLength |= 0x80000000;
			char sizeBE[4];
			gputm( sizeBE, blockLength + padding, 4 );
			gwrite( file, sizeBE, 4 );
			gseek( file, end );
		}
	}
	else
	{
		while ( count )
		{
			unsigned int totalDataSize;
			if ( streaming )
			{
				numFrames = (int)( ( maxBlockSize - 8.0f ) / encoder->GetAverageDataRate() * sound->samplerate );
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
			int framesWritten = encoder->Encode( samples, &pEncodedData, numFrames, &encodedBytes, sound );
			if ( sound->samplerep == SIMEX_EAXMA )
				flush = 1;
			if ( framesWritten < 0 )
				goto failed;
			count -= numFrames;
			samplePosition += numFrames;
			if ( encodedBytes > 0 || flush )
			{
				if ( count <= 0 )
				{
					if ( flush )
					{
						int flushed = encoder->Flush( &pFlushedData, &flushBytes );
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
				if ( writeHeader && totalDataSize > 8 )
				{
					unsigned int header[2];
					written += 8;
					blockPos = gtell( file );
					gputm( header, blockLength, 4 );
					gputm( &header[1], framesWritten, 4 );
					gwrite( file, header, 8 );
				}
			}
			*encoded += framesWritten;
			gwrite( file, pEncodedData, encodedBytes );
			if ( count <= 0 && flush )
				gwrite( file, pFlushedData, flushBytes );
		}
		if ( streaming )
		{
			int paddedSize = ( ( written + 63 ) / 64 ) << 6;
			int padding = paddedSize - written;
			if ( padding > 0 )
			{
				void *paddingBuffer = galloc( padding );
				memset( paddingBuffer, 0, padding );
				gwrite( file, paddingBuffer, padding );
				written = paddedSize;
				gfree( paddingBuffer );
				__int64 end = gtell( file );
				gseek( file, blockPos );
				char sizeBE[4];
				gputm( sizeBE, blockLength + padding, 4 );
				gwrite( file, sizeBE, 4 );
				gseek( file, end );
			}
		}
	}
	gfree( samples );
	return written;

failed:
	gfree( samples );
	SIMEXI_setlasterr( "Could not encode SndPlayer samples." );
	return -1;
}

SABOUT *AboutSndPlayer()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = 0;
		about->Unknown000[1] = -1;
		about->Unknown008[0] = -1;
		about->importsamplereps[0] = SIMEX_XAS_INT;
		about->importsamplereps[1] = SIMEX_XAS0_INT;
		about->importsamplereps[2] = SIMEX_EALAYER3_INT;
		about->importsamplereps[3] = SIMEX_EALAYER30_INT;
		about->importsamplereps[4] = SIMEX_S16B_INT;
		about->importsamplereps[5] = SIMEX_EAXMA;
		about->importsamplereps[6] = -1;
		about->Unknown020[0] = 0;
		about->Unknown020[1] = -1;
		about->Unknown028[0] = -1;
		about->exportsamplereps[0] = SIMEX_XAS_INT;
		about->exportsamplereps[1] = SIMEX_S16B_INT;
		about->exportsamplereps[2] = SIMEX_EAXMA;
		about->exportsamplereps[3] = SIMEX_EALAYER3_INT;
		about->exportsamplereps[4] = -1;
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
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int ImportIsSndPlayer( GSTREAM *g )
{
	int score = 50;
	GSTREAM *handle = NULL;
	char fileName[GFILENAME_SIZE];
	char buffer[64];
	SndPlayerHeaderInfo header;

	if ( glen( g ) < 8 )
		return 0;
	if ( strlen( SIMEXfilename ) >= sizeof( fileName ) || strlen( SIMEXfilename ) < 4 )
		return 0;
	strcpy( fileName, SIMEXfilename );
	_strrev( fileName );
	if ( fileName[0] == 'r' && fileName[1] == 'n' && fileName[2] == 's' && fileName[3] == '.' )
		score = 90;
	gread( g, buffer, sizeof( buffer ) );
	if ( ReadSndPlayerFileHeader( &header, buffer ) < 0 )
		return 0;
	if ( header.type == SNDPLAYER_STREAM || header.type == SNDPLAYER_GIGASAMPLE )
	{
		memset( srcSndPlayerSnsName, 0, sizeof( srcSndPlayerSnsName ) );
		ChangeSndPlayerFileExtension( srcSndPlayerSnsName, SIMEXfilename, "sns" );
	}
	if ( header.type == SNDPLAYER_STREAM )
	{
		handle = gopen( srcSndPlayerSnsName );
		if ( !handle )
			score = 0;
		gclose( handle );
	}
	if ( header.type == SNDPLAYER_GIGASAMPLE )
	{
		handle = gopen( srcSndPlayerSnsName );
		if ( !handle && header.ramSamples < header.numSamples )
			score = 0;
		gclose( handle );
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
	gseek( instance->g, 0 );
	if ( glen( instance->g ) < 8 )
	{
		SIMEXI_setlasterr( "Invalid SNR file detected." );
		return 0;
	}
	gread( instance->g, buffer, sizeof( buffer ) );
	if ( ReadSndPlayerFileHeader( &header, buffer ) < 0 )
	{
		SIMEXI_setlasterr( "Couldn't parse the SndPlayer header." );
		return 0;
	}
	source->version = header.version;
	source->gigasampleperiod = (float)( (double)header.ramSamples / header.sampleRate );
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
	else if ( header.codec == SNDPLAYER_EALAYER3 )
		source->samplerep = SIMEX_EALAYER3_INT;
	else if ( header.codec == SNDPLAYER_EALAYER30 )
		source->samplerep = SIMEX_EALAYER30_INT;
	else if ( header.codec == SNDPLAYER_EAXMA )
		source->samplerep = SIMEX_EAXMA;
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
	gseek( instance->g, 0 );
	fileSize = (int)glen( instance->g );
	if ( fileSize < 8 )
	{
		SIMEXI_setlasterr( "Invalid SNR file detected." );
		goto exit;
	}
	buffer = (char *)galloc( fileSize );
	if ( !buffer )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory." );
		goto exit;
	}
	if ( gread( instance->g, buffer, fileSize ) != fileSize )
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
	else if ( pSnd->samplerep == SIMEX_EALAYER3_INT )
		guid = 'EL31';
	else if ( pSnd->samplerep == SIMEX_EALAYER30_INT )
		guid = 'EL30';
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
			gfree( buffer );
			buffer = NULL;
			GSTREAM *stream = gopen( srcSndPlayerSnsName );
			if ( !stream )
			{
				SIMEXI_setlasterr( "Couldn't open SndPlayer stream file." );
				goto exit;
			}
			readBytes = (int)glen( stream );
			if ( readBytes <= 0 )
			{
				SIMEXI_setlasterr( "Invalid SndPlayer stream file detected." );
				gclose( stream );
				goto exit;
			}
			buffer = (char *)galloc( readBytes );
			if ( !buffer )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory." );
				gclose( stream );
				goto exit;
			}
			if ( gread( stream, buffer, readBytes ) != readBytes )
			{
				gclose( stream );
				goto exit;
			}
			gclose( stream );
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
		gfree( buffer );
	SIMEXI_freecompstate( channelstate, SIMEX_MAXCHANNELS );
	if ( pDecoder )
		pDecoder->Release();
	return success;
}

int ImportCloseSndPlayer( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

int ExportOpenSndPlayer( SINSTANCE **instance, GSTREAM *g )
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

int ExportWriteSndPlayer( SINSTANCE *instance, SINFO *info, int element )
{
	SSOUND *pSound;
	int ramWritten;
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
	char snsfilename[GFILENAME_SIZE];
	void *snrData = NULL;
	int flush;
	char snrfilename[GFILENAME_SIZE];
	char tempName[GFILENAME_SIZE];
	int loopBlock;
	int encodedSamples;
	int streaming;
	GSTREAM *stream = NULL;

	totalBytesWritten = 0;
	loopOffset = -1;
	ramSamples = 0;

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
	else if ( pSound->samplerep == SIMEX_EALAYER3_INT )
		pCodec = EncoderHelper::CreateInstance( pSound, 'EL31' );
	else if ( pSound->samplerep == SIMEX_EALAYER30_INT )
	{
		SIMEXI_setlasterr( "Error creating Deprecated EALayer3 encoder." );
		goto exit;
	}

	if ( !pCodec )
	{
		SIMEXI_setlasterr( "Could not create SndPlayer encoder." );
		goto exit;
	}
	AddExtToSndPlayerFile( snrfilename, SIMEXfilename, NULL, "snr" );
	gremove( snrfilename );
	AddExtToSndPlayerFile( snsfilename, SIMEXfilename, NULL, "sns" );
	gremove( snsfilename );
	AddExtToSndPlayerFile( tempName, SIMEXfilename, "H", "snr" );
	gremove( tempName );
	stream = gwopen( tempName );
	if ( !stream )
		goto failed;
	offset = 0;
	encodedSamples = 0;
	loopBlock = 0;
	flush = 0;
	streamOpen = 0;
	ramWritten = 0;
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
			gclose( stream );
			grename( tempName, snrfilename );
			AddExtToSndPlayerFile( tempName, SIMEXfilename, "S", "sns" );
			gremove( tempName );
			stream = gwopen( tempName );
			if ( !stream )
				goto failed;
			streamOpen = 1;
		}
		if ( ( pSound->playloc & SIMEX_PLAYLOC_RAM ) || !pSound->playloc || ( pSound->playloc & SIMEX_PLAYLOC_STREAM ) )
		{
			streaming = pSound->playloc == SIMEX_PLAYLOC_STREAM;
			if ( pSound->loopstart >= 0 )
			{
				if ( offset < pSound->loopstart )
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
			streaming = 1;
			if ( pSound->loopstart >= 0 )
			{
				if ( offset < pSound->loopstart )
				{
					framesToWrite = pSound->loopstart;
					if ( pSound->loopstart > ramSamples )
						loopBlock = 1;
				}
				else
					framesToWrite = pSound->loopend - pSound->loopstart + 1;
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

		startOffset = gtell( stream );
		bytesWritten = ExportWriteSndPlayerHelper( &stream, pSound, pCodec, offset, framesToWrite, streaming, flush, 1,
			&numEncoded, &streamOpen, tempName, &ramSamples );
		if ( bytesWritten < 0 )
			goto failed;
		totalBytesWritten += bytesWritten;
		if ( loopOffset < 0 )
		{
			if ( loopBlock && streaming )
			{
				endPosition = gtell( stream );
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
					int extraBytes = ExportWriteSndPlayerHelper( &stream, pSound, pCodec, offset, 1, streaming, flush,
						addHeader, &extra, &streamOpen, tempName, &ramSamples );
					if ( extraBytes < 0 )
						goto failed;
					++offset;
					bytesWritten += extraBytes;
					totalBytesWritten += extraBytes;
				}
				encodedSamples += extra;
				ramSamples = encodedSamples;
				if ( !addHeader )
				{
					char blockDataSize[4];
					char sampleCount[4];
					endPosition = gtell( stream );
					gseek( stream, startOffset );
					gputm( blockDataSize, bytesWritten, 4 );
					gwrite( stream, blockDataSize, 4 );
					gputm( sampleCount, numEncoded + extra, 4 );
					gwrite( stream, sampleCount, 4 );
					gseek( stream, endPosition );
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
	gseek( stream, 0 );
	if ( !glen( stream ) )
		empty = 1;
	gclose( stream );
	if ( empty )
		gremove( tempName );
	else if ( streamOpen )
		grename( tempName, snsfilename );
	else
		grename( tempName, snrfilename );
	pCodec->Release();
	pCodec = NULL;
	stream = gopen( snrfilename );
	if ( !stream )
		goto failed;
	size = (unsigned int)glen( stream );
	snrData = NULL;
	if ( size > 0 )
	{
		snrData = galloc( size );
		if ( !snrData || gread( stream, snrData, size ) != size )
			goto failed;
	}
	gclose( stream );
	gremove( snrfilename );
	AddExtToSndPlayerFile( tempName, SIMEXfilename, "H", "snr" );
	gremove( tempName );
	stream = gwopen( tempName );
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
		gwrite( stream, snrData, size );
	}
	gclose( stream );
	stream = NULL;
	grename( tempName, snrfilename );
	goto exit;

failed:
	totalBytesWritten = 0;
exit:
	if ( pCodec )
		pCodec->Release();
	if ( stream )
		gclose( stream );
	if ( snrData )
		gfree( snrData );
	SIMEXI_freecompstate( channelState, SIMEX_MAXCHANNELS );
	return totalBytesWritten;
}

static int WriteHeaderSndPlayer( SSOUND *sound, GSTREAM *g, int loopOffset, int ramSamples )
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
	else if ( sound->samplerep == SIMEX_EALAYER3_INT )
		bitPut.PutBits( SNDPLAYER_EALAYER3, 4 );
	else if ( sound->samplerep == SIMEX_EALAYER30_INT )
	{
		SIMEXI_setlasterr( "Error writing SndPlayer header for SND_SR_EALAYER3_INT samplerep." );
		return -1;
	}
	else if ( sound->samplerep == SIMEX_EAXMA )
		bitPut.PutBits( SNDPLAYER_EAXMA, 4 );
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
	if ( !gwrite( g, snrHeader, size ) )
	{
		SIMEXI_setlasterr( "Error writing SndPlayer header." );
		return -1;
	}
	return 0;
}

int ExportCloseSndPlayer( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

}
