#include <new>
#include <string.h>

#include "encoderhelper.h"
#include "seektable.h"
#include "simexi.h"

namespace Simex
{

using namespace rw::audio::core;

void Buffer::Clear()
{
	if ( mpData )
		Allocator::Free( mpData );
	mpData = NULL;
	mCapacity = 0;
	mSize = 0;
}

void Buffer::Grow( int size )
{
	int capacity = mCapacity;
	if ( !capacity )
		capacity = 256;
	while ( capacity < size )
	{
		capacity *= 2;
		if ( !capacity )
		{
			capacity = size;
			break;
		}
	}
	unsigned char *data = (unsigned char *)Allocator::Alloc( capacity );
	if ( data )
	{
		if ( mSize > 0 )
			memcpy( data, mpData, mSize );
		if ( mpData )
			Allocator::Free( mpData );
		mpData = data;
		mCapacity = capacity;
	}
}

SeekTable::~SeekTable()
{
	mEntries.Clear();
	mSeekData.Clear();
}

void SeekTable::AddEntry( int offset, int numSamples, bool newFeed, void *data, int size )
{
	int *entry = (int *)mEntries.Append( 4 * sizeof( int ) );
	entry[0] = offset;
	entry[1] = size;
	entry[2] = numSamples;
	entry[3] = newFeed ? 1 : 0;
	mEntries.Commit( 4 * sizeof( int ) );
	if ( size > 0 )
	{
		memcpy( mSeekData.Append( size ), data, size );
		mSeekData.Commit( size );
	}
	++mNumEntries;
}

void SeekTable::Write()
{
	unsigned char seekOffset[4];
	unsigned char latency[4];
	FileHandle::Write( mpFile, "", 1 );
	SeekTableEncoder encoder;
	Buffer buffer;
	buffer.Grow( 16384 );
	encoder.Init( mNumEntries, 4, (int *)mEntries.mpData );
	int size = encoder.Encode( buffer );
	unsigned char version = (unsigned char)( ( mVersion & 15 ) | 0x10 );
	FileHandle::Write( mpFile, &version, 1 );
	latency[0] = (unsigned char)( mLatency >> 8 );
	latency[1] = (unsigned char)mLatency;
	FileHandle::Write( mpFile, latency, 2 );
	int padding = ( ( buffer.mSize + 8 + 3 ) & ~3 ) - buffer.mSize - 8;
	unsigned int offset = buffer.mSize + padding + 8;
	if ( !mSeekData.mSize )
		offset = 0;
	seekOffset[0] = (unsigned char)( offset >> 24 );
	seekOffset[1] = (unsigned char)( offset >> 16 );
	seekOffset[2] = (unsigned char)( offset >> 8 );
	seekOffset[3] = (unsigned char)offset;
	FileHandle::Write( mpFile, seekOffset, 4 );
	FileHandle::Write( mpFile, buffer.mpData, size );
	unsigned char pad[4] = { 0, 0, 0, 0 };
	FileHandle::Write( mpFile, pad, padding );
	if ( mSeekData.mSize )
		FileHandle::Write( mpFile, mSeekData.mpData, mSeekData.mSize );
}

EncoderHelper *EncoderHelper::CreateInstance( void *sound, int guid )
{
	SSOUND *snd = (SSOUND *)sound;
	EncoderHelper *encoder = (EncoderHelper *)Allocator::Alloc( sizeof( EncoderHelper ) );
	if ( !encoder )
		return NULL;
	encoder = new ( encoder ) EncoderHelper();
	System *pSystem = System::GetInstance();
	if ( !pSystem )
	{
		Allocator::Free( encoder );
		return NULL;
	}
	pSystem->Lock();
	encoder->mpEncoderRegistry = pSystem->GetEncoderRegistry();
	encoder->mpEncoder = NULL;
	if ( encoder->mpEncoderRegistry )
	{
		EncoderRegistry::EncoderHandle encoderHandle = encoder->mpEncoderRegistry->GetEncoderHandle( guid );
		encoder->mpEncoder = encoder->mpEncoderRegistry->EncoderExtendedFactory( encoderHandle, snd->channels, snd->samplerate, pSystem );
	}
	pSystem->Unlock();
	if ( !encoder->mpEncoder )
	{
		Allocator::Free( encoder );
		return NULL;
	}
	encoder->mpBuffer = NULL;
	encoder->mpFlushBuffer = NULL;
	encoder->mBufferSize = 0;
	encoder->mpSeekBuffer = NULL;
	encoder->mpSeekFlushBuffer = NULL;
	encoder->mSeekBufferSize = 0;
	encoder->mEncoded = false;
	if ( encoder->mpEncoder->IsLoopInfoRequired() && snd->loopend > 0 )
		encoder->mpEncoder->SetLoopInfo( snd->loopstart, snd->loopend );
	return encoder;
}

float EncoderHelper::GetAverageDataRate()
{
	return mpEncoder->GetAverageDataRate();
}

bool EncoderHelper::IsSeekable()
{
	return mpEncoder->IsSeekable();
}

void EncoderHelper::SetIsChunked( bool isChunked )
{
	mpEncoder->SetIsChunked( isChunked );
}

int EncoderHelper::Encode( short *samples[], unsigned char **data, int numSamples, int *numBytes, void *sound,
	unsigned char **seekData, int *numSeekBytes )
{
	mEncoded = false;
	*numBytes = 0;
	*data = NULL;
	*numSeekBytes = 0;
	*seekData = NULL;
	int bufferSize = mpEncoder->GetEncodeMemoryRequired( numSamples );
	if ( mBufferSize < bufferSize )
	{
		if ( mBufferSize )
			Allocator::Free( mpBuffer );
		mpBuffer = (unsigned char *)Allocator::Alloc( bufferSize );
		if ( !mpBuffer )
		{
			mBufferSize = 0;
			return -1;
		}
		mBufferSize = bufferSize;
	}
	int seekBufferSize = mpEncoder->GetSeekMemoryRequired( numSamples );
	if ( mSeekBufferSize < seekBufferSize )
	{
		if ( mSeekBufferSize )
			Allocator::Free( mpSeekBuffer );
		mpSeekBuffer = (unsigned char *)Allocator::Alloc( seekBufferSize );
		if ( !mpSeekBuffer )
		{
			mSeekBufferSize = 0;
			return -1;
		}
		mSeekBufferSize = seekBufferSize;
	}
	SSOUND *snd = (SSOUND *)sound;
	if ( snd->quality >= 0 && snd->quality <= 100 )
	{
		float quality = snd->quality * 0.01f;
		mpEncoder->SetVbrQuality( quality );
	}
	else if ( snd->quality > 100 )
		mpEncoder->SetCbrRate( snd->quality );
	else
		mpEncoder->SetVbrQuality( 0.9f );

	int numEncoded = 0;
	numEncoded = mpEncoder->Encode( samples, mpBuffer, numSamples, numBytes, mpSeekBuffer, numSeekBytes );
	if ( numEncoded < 0 )
		return -1;
	*data = mpBuffer;
	*seekData = mpSeekBuffer;
	mpFlushBuffer = mpBuffer + *numBytes;
	if ( mpSeekBuffer )
		mpSeekFlushBuffer = mpSeekBuffer + *numSeekBytes;
	mEncoded = true;
	return numEncoded;
}

int EncoderHelper::Flush( unsigned char **data, int *numBytes, unsigned char **seekData, int *numSeekBytes )
{
	int encoded = 0;
	if ( mEncoded )
	{
		encoded = mpEncoder->Flush( mpFlushBuffer, numBytes, mpSeekFlushBuffer, numSeekBytes );
		*data = mpFlushBuffer;
		*seekData = mpSeekFlushBuffer;
		mEncoded = false;
	}
	else
	{
		SIMEXI_setlasterr( "EncoderHelper::Flush - Can only be called after some data is encoded." );
		return -1;
	}
	return encoded;
}

void EncoderHelper::Release()
{
	mpEncoder->Release();
	if ( mpBuffer )
		Allocator::Free( mpBuffer );
	if ( mpSeekBuffer )
		Allocator::Free( mpSeekBuffer );
	Allocator::Free( this );
}

}
