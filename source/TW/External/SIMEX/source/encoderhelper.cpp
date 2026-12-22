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
	encoder = new ( encoder ) EncoderHelper();
	System *pSystem = System::GetInstance();
	pSystem->Lock();
	// SDK bug: the allocation is not checked before the encoder is used.
	encoder->mpEncoderRegistry = pSystem->GetEncoderRegistry();
	EncoderRegistry::EncoderHandle encoderHandle = encoder->mpEncoderRegistry->GetEncoderHandle( guid );
	encoder->mpEncoder = encoder->mpEncoderRegistry->EncoderExtendedFactory( encoderHandle, snd->channels, snd->samplerate, pSystem );
	pSystem->Unlock();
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
	int bufferSize = mpEncoder->GetEncodeMemoryRequired( numSamples );
	if ( mBufferSize < bufferSize )
	{
		if ( mBufferSize )
			gfree( mpBuffer );
		mpBuffer = (unsigned char *)galloc( bufferSize );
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
