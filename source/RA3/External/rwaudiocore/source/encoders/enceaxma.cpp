#include "rw/audio/core/encoders/enceaxma.h"
#include "rw/audio/core/ftoi.h"
#include "rw/audio/core/pack0.h"
#include <endian.h>
#include <string.h>
#include <stdlib.h>
#include <xmaencoder.h>

namespace rw
{
namespace audio
{
namespace core
{

EncoderDesc EaXmaEnc::sEncoderDesc = { GUID, CreateInstance, 0, ENCODER_LATENCY, 0, 1, 0 };

EncoderDesc *EaXmaEnc::GetEncoderDesc()
{
	return &sEncoderDesc;
}

void EaXmaEnc::Reset()
{
	if ( mpStoredSrcArray )
	{
		for ( unsigned int i = 0; i < mNumStreams; ++i )
		{
			short *pBuffer = mpStoredSrcArray[i];
			if ( pBuffer )
			{
				GetSystem()->Free( pBuffer );
				mpStoredSrcArray[i] = 0;
			}
		}
	}
	mStoredCapacity = 0;
	mStoredSamples = 0;
}

void EaXmaEnc::DeInterleaveToShort( short *pDst, float *pSrc, int channels, int numChannels, int numSamples )
{
	if ( channels == 1 )
	{
		short *pOutput = pDst;
		float *pInput = pSrc;
		for ( int i = 0; i < numSamples; ++i )
		{
			pOutput[0] = ( short )FToI::Fast( pInput[0] * 32767.0f );
			pInput += numChannels;
			pOutput += 1;
		}
	}
	else if ( channels == 2 )
	{
		short *pOutput = pDst;
		float *pInput = pSrc;
		for ( int i = 0; i < numSamples; ++i )
		{
			pOutput[0] = ( short )FToI::Fast( pInput[0] * 32767.0f );
			pOutput[1] = ( short )FToI::Fast( pInput[1] * 32767.0f );
			pInput += numChannels;
			pOutput += 2;
		}
	}
}

int EaXmaEnc::GetSeekMemoryRequired( int numSamples )
{
	return numSamples * 40 / 1024 + 1024;
}

void EaXmaEnc::Release()
{
	Reset();
	if ( mpStoredSrcArray )
	{
		GetSystem()->Free( mpStoredSrcArray );
		mpStoredSrcArray = 0;
	}
	Encoder::Release();
}

bool EaXmaEnc::EnsureSpace( unsigned int numSamples )
{
	unsigned int available = mStoredCapacity - mStoredSamples;
	unsigned int newSamples = AlignUp( numSamples, PACKET_SIZE );
	if ( available < numSamples )
	{
		unsigned int capacity = mStoredCapacity;
		if ( capacity < 10 * 1024 * 1024 )
		{
			capacity = 2 * mStoredCapacity + newSamples;
		}
		else
		{
			capacity += capacity / 4 + newSamples;
		}
		int channelsLeft = GetChannels();
		for ( unsigned int i = 0; i < mNumStreams; ++i )
		{
			int channels = channelsLeft < 2 ? channelsLeft : 2;
			short *pBuf = ( short * )GetSystem()->Alloc( channels * capacity * sizeof( short ), 0, 16 );
			if ( !pBuf )
			{
				return false;
			}
			if ( mpStoredSrcArray[i] )
			{
				memcpy( pBuf, mpStoredSrcArray[i], mStoredSamples * channels * sizeof( short ) );
				GetSystem()->Free( mpStoredSrcArray[i] );
			}
			mpStoredSrcArray[i] = pBuf;
			channelsLeft -= channels;
		}
		mStoredCapacity = capacity;
	}
	return true;
}

int EaXmaEnc::Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	if ( pNumSeekBytes )
	{
		*pNumSeekBytes = 0;
	}
	if ( !EnsureSpace( numSamples ) )
	{
		return 0;
	}
	int numChannels = GetChannels();
	int channelsLeft = numChannels;
	for ( unsigned int i = 0; i < mNumStreams; ++i )
	{
		int channels = channelsLeft < 2 ? channelsLeft : 2;
		DeInterleaveToShort( mpStoredSrcArray[i] + mStoredSamples * channels, pSrc, channels, numChannels, numSamples );
		channelsLeft -= channels;
		pSrc += 2;
	}
	mStoredSamples += numSamples;
	*pNumBytes = 0;
	return 0;
}

Encoder *EaXmaEnc::CreateInstance( int numChannels, int sampleRate, System *pSystem )
{
	EaXmaEnc *pThis;
	pSystem->New( &pThis, 0, 16 );
	if ( !pThis )
	{
		return 0;
	}
	pThis->mNumStreams = ( numChannels + 1 ) / 2;
	pThis->mStoredCapacity = 0;
	pThis->mStoredSamples = 0;
	pThis->mBlockSize = 0;
	pThis->mAverageDataRate = ( float )( numChannels * 192000 );
	pThis->mVbrQuality = 0.5f;
	pThis->mCbrRate = 0;
	pThis->mpStoredSrcArray = ( short ** )pSystem->Alloc( pThis->mNumStreams * sizeof( short * ), 0, 16 );
	if ( pThis->mpStoredSrcArray )
	{
		for ( unsigned int i = 0; i < pThis->mNumStreams; ++i )
		{
			pThis->mpStoredSrcArray[i] = 0;
		}
		return pThis;
	}
	pSystem->Free( pThis );
	return 0;
}

int EaXmaEnc::WriteBlock( unsigned char *pDst, unsigned char *pSrc, int size, unsigned int sampleRateIndex )
{
	unsigned char *pWrite = pDst;
	unsigned char *pEnd = pSrc + size;
	for ( unsigned int stream = 0; stream < mNumStreams; ++stream )
	{
		unsigned char *pPacket = pSrc + stream * PACKET_SIZE;
		unsigned char *pLast;
		unsigned char *pHeader = pWrite;
		pWrite += sizeof( unsigned int );
		do
		{
			pLast = pPacket;
			memcpy( pWrite, pPacket, PACKET_SIZE );
			unsigned int header;
			ENDIAN::FromBig( header, ( unsigned int * )pWrite );
			header &= 0xffffff00;
			ENDIAN::ToBig( *( unsigned int * )pWrite, header );
			unsigned int skip;
			ENDIAN::FromBig( skip, ( unsigned int * )pPacket );
			skip &= 0xff;
			pPacket += ( skip + 1 ) * PACKET_SIZE;
			pWrite += PACKET_SIZE;
		}
		while ( pPacket < pEnd );

		unsigned char *pPad = pLast + PACKET_SIZE - 1;
		int padding = 0;
		while ( *pPad == 0xff )
		{
			--pPad;
			++padding;
		}
		pWrite -= padding;
		unsigned int streamHeader = ( pWrite - pHeader ) << 2;
		streamHeader |= sampleRateIndex;
		ENDIAN::ToBig( *( unsigned int * )pHeader, streamHeader );
	}
	return pWrite - pDst;
}

int EaXmaEnc::EncodeStreams( unsigned char *pDst )
{
	unsigned int size = mNumStreams * sizeof( XMAENCODERSTREAM );
	XMAENCODERSTREAM *pStreams = ( XMAENCODERSTREAM * )GetSystem()->Alloc( size, 0, 16 );
	if ( !pStreams )
		return 0;
	memset( pStreams, 0, size );
	int channelsLeft = GetChannels();
	for ( unsigned int i = 0; i < mNumStreams; ++i )
	{
		int channels = channelsLeft < 2 ? channelsLeft : 2;
		XMAENCODERSTREAM &stream = pStreams[i];
		stream.pBuffer = mpStoredSrcArray[i];
		stream.BufferSize = mStoredSamples * channels * sizeof( short );
		stream.LoopStart = 0;
		stream.LoopLength = 0;
		stream.SpeakerAssignment[0] = 0;
		stream.SpeakerAssignment[1] = 0;
		WAVEFORMATEXTENSIBLE &format = stream.Format;
		format.Format.wBitsPerSample = 16;
		format.Samples.wValidBitsPerSample = 16;
		static const ::GUID pcm = { 1, 0, 0x10, { 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71 } };
		memcpy( &format.SubFormat, &pcm, sizeof( pcm ) );
		format.Format.wFormatTag = WAVE_FORMAT_PCM;
		format.Format.nChannels = ( WORD )channels;
		format.Format.cbSize = sizeof( WAVEFORMATEXTENSIBLE ) - sizeof( WAVEFORMATEX );
		format.Format.nSamplesPerSec = GetSampleRate();
		format.Format.nBlockAlign = ( WORD )( channels * sizeof( short ) );
		format.Format.nAvgBytesPerSec = format.Format.nBlockAlign * GetSampleRate();
		format.dwChannelMask = 4;
		channelsLeft -= channels;
	}

	unsigned int quality = ( unsigned int )( mVbrQuality * 100.0f );
	quality = quality > 0 ? quality : 1;
	mBlockSize = 160 * 1024;
	if ( mIsChunked )
	{
		mBlockSize = mNumStreams * PACKET_SIZE;
	}

	void *pEncodedBuffer = 0;
	DWORD encodedSize = 0;
	XMA2WAVEFORMAT *pEncodedFormat = 0;
	DWORD formatSize = 0;
	DWORD *pSeekTable = 0;
	DWORD seekTableSize = 0;
	HRESULT result = XMA2InMemoryEncoder( mNumStreams, pStreams, quality, XMAENCODER_NOFILTER, mBlockSize / 1024,
		&pEncodedBuffer, &encodedSize, &pEncodedFormat, &formatSize, &pSeekTable, &seekTableSize );
	if ( FAILED( result ) || !pEncodedBuffer || !encodedSize )
	{
		free( pEncodedBuffer );
		free( pEncodedFormat );
		free( pSeekTable );
		GetSystem()->Free( pStreams );
		return 0;
	}

	int bytes = 0;
	unsigned int blockSize = encodedSize;
	if ( mIsChunked && mBlockSize < encodedSize )
	{
		blockSize = mBlockSize;
	}
	unsigned char *pBlock = ( unsigned char * )pEncodedBuffer;
	unsigned char *pEnd = pBlock + encodedSize;
	unsigned int rate = pStreams->Format.Format.nSamplesPerSec;
	unsigned int sampleRateIndex;
	if ( rate <= 24000 )
	{
		sampleRateIndex = 0;
	}
	else if ( rate <= 32000 )
	{
		sampleRateIndex = 1;
	}
	else if ( rate <= 44100 )
	{
		sampleRateIndex = 2;
	}
	else
	{
		sampleRateIndex = 3;
	}
	while ( pBlock < pEnd )
	{
		int written = WriteBlock( pDst, pBlock, blockSize, sampleRateIndex );
		pBlock += blockSize;
		bytes += written;
		pDst += written;
	}
	free( pEncodedBuffer );
	free( pEncodedFormat );
	free( pSeekTable );
	GetSystem()->Free( pStreams );
	return bytes;
}

static const int PACKET_BITS = 2048 * 8;
static const int HEADER_BITS = 32;
static const int DATA_BITS = PACKET_BITS - HEADER_BITS;
static const int FRAME_SIZE_BITS = 15;

void ReadBits( int *pValue, unsigned char *pData, int bitOffset, int bits )
{
	if ( bits > 0 )
	{
		int index = bitOffset / 8;
		unsigned int word = pData[index];
		word = ( word << 8 ) | pData[index + 1];
		word = ( word << 8 ) | pData[index + 2];
		word <<= 8;
		word <<= bitOffset % 8;
		*pValue = ( *pValue << bits ) | ( word >> ( 32 - bits ) );
	}
}

bool ReadFrame( unsigned char *pPacket, int bitOffset, int *pFrameSize )
{
	*pFrameSize = 0;
	int nextBits = 0;
	if ( bitOffset > DATA_BITS - FRAME_SIZE_BITS )
	{
		nextBits = bitOffset - ( DATA_BITS - FRAME_SIZE_BITS );
	}
	int bits = FRAME_SIZE_BITS - nextBits;
	ReadBits( pFrameSize, pPacket, bitOffset + HEADER_BITS, bits );
	ReadBits( pFrameSize, pPacket, bitOffset + bits + 2 * HEADER_BITS, nextBits );

	int shift = -( bitOffset + *pFrameSize ) & 7;
	signed char *pEnd = ( signed char * )pPacket + ( bitOffset + *pFrameSize + HEADER_BITS - 1 ) / 8;
	if ( bitOffset + *pFrameSize > DATA_BITS )
	{
		pEnd += HEADER_BITS / 8;
	}
	bool more = ( ( *pEnd >> shift ) & 1 ) == 1;
	return more;
}

__forceinline int GetFirstFrameOffset( unsigned char *pPacket )
{
	int header;
	ENDIAN::FromBig( header, ( int * )pPacket );
	header = ( header >> 11 ) & 0x7fff;
	if ( header >= DATA_BITS )
	{
		header = -1;
	}
	return header;
}

int CreateStreamSeekData( unsigned char *pSrc, int maxFrames, unsigned char *pDst, unsigned int *pStreamSize, int *pSeekSize )
{
	unsigned int streamSize;
	ENDIAN::FromBig( streamSize, ( unsigned int * )pSrc );
	streamSize >>= 2;
	*pStreamSize = streamSize;
	unsigned char *pPacket = pSrc + sizeof( unsigned int );
	int offset = GetFirstFrameOffset( pPacket );
	unsigned char *pSeekData = pDst;
	int frames = 0;
	int packetFrames = 0;
	*pSeekSize = 0;
	bool more = true;
NextBlock:
	do
	{
		if ( offset >= 0 )
		{
			int frameSize;
			more = ReadFrame( pPacket, offset, &frameSize );
			offset += frameSize;
			++frames;
			++packetFrames;
			if ( offset >= DATA_BITS || ( packetFrames > 0 && !more ) )
			{
				pPacket += 2048;
				offset -= DATA_BITS;
				int bytes = Pack0::PackUInt32( pSeekData, packetFrames );
				*pSeekSize += bytes;
				pSeekData += bytes;
				packetFrames = 0;
				if ( !more && pPacket < pSrc + streamSize && frames < maxFrames )
				{
					packetFrames = 0;
					offset = GetFirstFrameOffset( pPacket );
					more = true;
					goto NextBlock;
				}
			}
		}
		else
		{
			pPacket += 2048;
			offset = 0;
			packetFrames = 0;
			int bytes = Pack0::PackUInt32( pSeekData, packetFrames );
			*pSeekSize += bytes;
			pSeekData += bytes;
			if ( pSrc + streamSize <= pPacket )
			{
				break;
			}
		}
	}
	while ( more );
	return frames;
}

int EaXmaEnc::CreateSeekData( unsigned char *pSeekData, unsigned char *pSrc, int maxFrames, int *pSamples, int *pSize, int *pSeekSize )
{
	unsigned int offset = mNumStreams * sizeof( unsigned int );
	unsigned char *pStream = pSrc;
	unsigned char *pHeader = pSeekData;
	unsigned char *pData = pSeekData + offset;
	int totalSize = 0;
	int frames = 0;
	for ( unsigned int i = 0; i < mNumStreams; ++i )
	{
		unsigned int streamSize;
		int seekSize;
		frames = CreateStreamSeekData( pStream, maxFrames, pData, &streamSize, &seekSize );
		ENDIAN::ToBig( *( unsigned int * )pHeader, offset );
		totalSize += streamSize;
		offset += seekSize;
		pStream += streamSize;
		pData = pSeekData + offset;
		pHeader += 4;
	}
	if ( pSize )
	{
		*pSize = totalSize;
	}
	if ( pSamples )
	{
		*pSamples = frames * SAMPLES_PER_FRAME;
	}
	if ( pSeekSize )
	{
		*pSeekSize = offset;
	}
	return frames;
}

int EaXmaEnc::Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	struct ChunkInfo
	{
		ChunkInfo *pNext;
		unsigned char *pData;
		int samples;
		int bytes;
		int seekSize;
	};

	while ( true )
	{
		*pNumBytes = EncodeStreams( pDst );
		if ( !*pNumBytes )
		{
			if ( pNumSeekBytes )
				*pNumSeekBytes = 0;
			return 0;
		}
		if ( pSeekData && pNumSeekBytes )
		{
			unsigned char *pBlock = pDst;
			unsigned char *pEnd = pBlock + *pNumBytes;
			*pNumSeekBytes = 0;
			int samplesLeft = mStoredSamples;
			bool first = true;
			int frames = ( mStoredSamples + ENCODER_LATENCY + SAMPLES_PER_FRAME - 1 ) / SAMPLES_PER_FRAME;
			int maxFrames = 0;
			if ( !mIsChunked )
			{
				maxFrames = frames;
			}
			ChunkInfo *pChunk = ( ChunkInfo * )pSeekData;
			ChunkInfo **ppNext = ( ChunkInfo ** )pSeekData;
			int totalFrames = 0;
			while ( pBlock < pEnd )
			{
				*ppNext = pChunk;
				pChunk->pNext = 0;
				pChunk->pData = ( unsigned char * )( pChunk + 1 );
				totalFrames += CreateSeekData( pChunk->pData, pBlock, maxFrames, &pChunk->samples, &pChunk->bytes, &pChunk->seekSize );
				pBlock += pChunk->bytes;
				if ( pChunk->samples <= 10 * SAMPLES_PER_FRAME )
				{
					pChunk->seekSize = 0;
				}
				if ( !pChunk->seekSize )
				{
					pChunk->pData = 0;
				}
				if ( first )
				{
					pChunk->samples -= ENCODER_LATENCY;
					first = false;
				}
				if ( samplesLeft < pChunk->samples )
				{
					pChunk->samples = samplesLeft;
				}
				samplesLeft -= pChunk->samples;
				int size = AlignUp( sizeof( ChunkInfo ) + pChunk->seekSize, 4 );
				ppNext = &pChunk->pNext;
				*pNumSeekBytes += size;
				pChunk = ( ChunkInfo * )( ( unsigned char * )pChunk + size );
			}
			if ( totalFrames == frames )
			{
				break;
			}
			if ( mVbrQuality <= 0.01f )
			{
				*pNumBytes = 0;
				*pNumSeekBytes = 0;
				return 0;
			}
			mVbrQuality -= 0.01f;
		}
		else
		{
			if ( pNumSeekBytes )
			{
				*pNumSeekBytes = 0;
			}
			break;
		}
	}
	int samples = mStoredSamples;
	Reset();
	return samples;
}

}
}
}
