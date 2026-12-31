#include <new>
#include <string.h>

#include "encoderhelper.h"
#include "simexi.h"

namespace Simex
{

using namespace rw::audio::core;

EncoderHelper *EncoderHelper::CreateInstance( void *sound, int guid )
{
	SSOUND *snd = (SSOUND *)sound;
	EncoderHelper *encoder = (EncoderHelper *)galloc( sizeof( EncoderHelper ) );
	if ( !encoder )
		return NULL;
	encoder = new ( encoder ) EncoderHelper();
	System *pSystem = System::GetInstance();
	if ( !pSystem )
	{
		gfree( encoder );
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
		gfree( encoder );
		return NULL;
	}
	encoder->mpBuffer = NULL;
	encoder->mpFlushBuffer = NULL;
	encoder->mBufferSize = 0;
	encoder->mEncoded = false;
	return encoder;
}

float EncoderHelper::GetAverageDataRate()
{
	return mpEncoder->GetAverageDataRate();
}

int EncoderHelper::Encode( short *samples[], unsigned char **data, int numSamples, int *numBytes, void *sound )
{
	mEncoded = false;
	*numBytes = 0;
	*data = NULL;
	int bufferSize = mpEncoder->GetEncodeMemoryRequired( numSamples );
	if ( mBufferSize < bufferSize )
	{
		if ( mBufferSize )
			gfree( mpBuffer );
		mpBuffer = (unsigned char *)galloc( bufferSize );
		if ( !mpBuffer )
		{
			mBufferSize = 0;
			return -1;
		}
		mBufferSize = bufferSize;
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
	numEncoded = mpEncoder->Encode( samples, mpBuffer, numSamples, numBytes );
	if ( numEncoded < 0 )
		return -1;
	*data = mpBuffer;
	mpFlushBuffer = mpBuffer + *numBytes;
	mEncoded = true;
	return numEncoded;
}

int EncoderHelper::Flush( unsigned char **data, int *numBytes )
{
	int encoded = 0;
	if ( mEncoded )
	{
		encoded = mpEncoder->Flush( mpFlushBuffer, numBytes );
		*data = mpFlushBuffer;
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
		gfree( mpBuffer );
	gfree( this );
}

}
