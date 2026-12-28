#include "rw/audio/core/decoderextended.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/encoderextended.h"
#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/util.h"

namespace rw
{
namespace audio
{
namespace core
{

const int BLOCK_SIZE = 1024;

DecoderExtended *DecoderExtended::CreateInstance( System *pSystem, unsigned int numChannels )
{
	unsigned int fullSize = sizeof( DecoderExtended );
	unsigned int sampleBufferAlignment;
	unsigned int sampleBufferInstanceSize = SampleBuffer::GetSize( numChannels, numChannels, BLOCK_SIZE, &sampleBufferAlignment, pSystem );
	LinearAllocAddSize( &fullSize, sampleBufferInstanceSize, sampleBufferAlignment );
	unsigned int storageSize = numChannels * BLOCK_SIZE * sizeof( float );
	unsigned int alignment = sampleBufferAlignment;
	if ( alignment <= 128 )
	{
		alignment = 128;
	}
	LinearAllocAddSize( &fullSize, storageSize, 128 );

	DecoderExtended *pInstance;
	pSystem->New( &pInstance, fullSize, alignment );
	if ( !pInstance )
		return 0;
	unsigned int allocAddress = ( unsigned int )pInstance + sizeof( DecoderExtended );
	LinearAlloc( &pInstance->mpSampleBuffer, &allocAddress, sampleBufferInstanceSize, sampleBufferAlignment );
	LinearAlloc( &pInstance->mpSampleBufferStorage, &allocAddress, storageSize, 128 );
	SampleBuffer::CreateInstance( numChannels, numChannels, BLOCK_SIZE, pInstance->mpSampleBuffer, pInstance->mpSampleBufferStorage, pSystem );
	return pInstance;
}

void DecoderExtended::Release()
{
	System *pSystem = mpDecoder->GetSystem();
	mpDecoder->Release();
	pSystem->Delete( this );
}

Decoder::RequestHandle DecoderExtended::Feed( void *pSrc, int numSamples, Decoder::FeedType feedType )
{
	return mpDecoder->Feed( pSrc, numSamples, feedType, 0, 0, 0 );
}

int DecoderExtended::Decode( float *ppDst[], int numSamples )
{
	int samplesRemaining = numSamples;
	unsigned int numChannels = mpDecoder->GetChannels();
	int numSamplesDecoded = 0;
	while ( samplesRemaining > 0 )
	{
		int numSamplesToDecode = samplesRemaining < BLOCK_SIZE ? samplesRemaining : BLOCK_SIZE;
		int samplesReturned = mpDecoder->Decode( mpSampleBuffer, numSamplesToDecode );
		for ( unsigned int i = 0; i < numChannels; i++ )
		{
			float *pSrc = mpSampleBuffer->LockChannel( i );
			MemCpy( ppDst[i] + numSamplesDecoded, pSrc, samplesReturned * sizeof( float ) );
		}
		samplesRemaining -= samplesReturned;
		numSamplesDecoded += samplesReturned;
		if ( samplesReturned < numSamplesToDecode )
		{
			break;
		}
	}
	return numSamplesDecoded;
}

int DecoderExtended::Decode( float *pDst, int numSamples )
{
	int samplesRemaining = numSamples;
	unsigned int numChannels = mpDecoder->GetChannels();
	int samplesDecoded = 0;
	while ( samplesRemaining > 0 )
	{
		int numSamplesToDecode = samplesRemaining < BLOCK_SIZE ? samplesRemaining : BLOCK_SIZE;
		int samplesReturned = mpDecoder->Decode( mpSampleBuffer, numSamplesToDecode );
		for ( unsigned int i = 0; i < numChannels; i++ )
		{
			float *pSrc = mpSampleBuffer->LockChannel( i );
			for ( int j = 0; j < samplesReturned; j++ )
			{
				pDst[j * numChannels + i] = pSrc[j];
			}
		}
		samplesRemaining -= samplesReturned;
		pDst += samplesReturned * numChannels;
		samplesDecoded += samplesReturned;
		if ( samplesReturned < numSamplesToDecode )
		{
			break;
		}
	}
	return samplesDecoded;
}

int DecoderExtended::Decode( short *pDst, int numSamples )
{
	int samplesRemaining = numSamples;
	unsigned int numChannels = mpDecoder->GetChannels();
	int samplesDecoded = 0;
	while ( samplesRemaining > 0 )
	{
		int numSamplesToDecode = samplesRemaining < BLOCK_SIZE ? samplesRemaining : BLOCK_SIZE;
		int samplesReturned = mpDecoder->Decode( mpSampleBuffer, numSamplesToDecode );
		if ( samplesReturned <= 0 )
		{
			break;
		}
		for ( unsigned int i = 0; i < numChannels; i++ )
		{
			float *pSrc = mpSampleBuffer->LockChannel( i );
			for ( int j = 0; j < samplesReturned; j++ )
			{
				float sample = pSrc[j] * 32768.0f;
				short result;
				if ( sample > 32767.0f )
				{
					result = 32767;
				}
				else if ( sample < -32768.0f )
				{
					result = -32768;
				}
				else
				{
					result = ( short )sample;
				}
				pDst[j * numChannels + i] = result;
			}
		}
		samplesRemaining -= samplesReturned;
		pDst += samplesReturned * numChannels;
		samplesDecoded += samplesReturned;
		if ( samplesReturned < numSamplesToDecode )
		{
			break;
		}
	}
	return samplesDecoded;
}

int DecoderExtended::Decode( short *ppDst[], int numSamples )
{
	int numSamplesToDecode;
	int numSamplesDecoded = 0;
	int samplesReturned;
	while ( numSamples > 0 )
	{
		numSamplesToDecode = numSamples < BLOCK_SIZE ? numSamples : BLOCK_SIZE;
		samplesReturned = mpDecoder->Decode( mpSampleBuffer, numSamplesToDecode );
		if ( samplesReturned <= 0 )
		{
			break;
		}
		for ( unsigned int i = 0; i < mpDecoder->GetChannels(); i++ )
		{
			float *pSrc = mpSampleBuffer->LockChannel( i );
			TranslateF32ToS16( pSrc, ppDst[i] + numSamplesDecoded, samplesReturned );
		}
		numSamplesDecoded += samplesReturned;
		numSamples -= samplesReturned;
		if ( samplesReturned < numSamplesToDecode )
		{
			break;
		}
	}
	return numSamplesDecoded;
}

void DecoderExtended::TranslateF32ToS16( void *pSrc, void *pDst, int numSamples )
{
	float *pF32 = ( float * )pSrc;
	short *pS16 = ( short * )pDst;
	for ( int i = 0; i < numSamples; i++ )
	{
		float sample = pF32[i] * 32768.0f;
		if ( sample > 32767.0f )
		{
			pS16[i] = 32767;
		}
		else if ( sample < -32768.0f )
		{
			pS16[i] = -32768;
		}
		else
		{
			pS16[i] = ( short )sample;
		}
	}
}

DecoderExtended *DecoderRegistry::DecoderExtendedFactory( DecoderHandle handle, unsigned int numChannels, unsigned int maxRequests, System *pSystem )
{
	if ( !handle || !pSystem || numChannels <= 0 )
		return 0;
	DecoderRegistry *pDecoderRegistry;
	Decoder *pDecoder;
	DecoderExtended *pDecoderExtended = DecoderExtended::CreateInstance( pSystem, numChannels );
	if ( !pDecoderExtended )
	{
		goto Error;
	}
	pDecoderRegistry = pSystem->GetDecoderRegistry();
	if ( !pDecoderRegistry )
	{
		goto Error;
	}
	pDecoder = pDecoderRegistry->DecoderFactory( handle, numChannels, maxRequests, pSystem );
	if ( !pDecoder )
	{
		goto Error;
	}
	pDecoderExtended->SetDecoder( pDecoder );
	return pDecoderExtended;

Error:
	if ( pDecoderExtended )
	{
		pSystem->Delete( pDecoderExtended );
	}
	return 0;
}

EncoderExtended *EncoderRegistry::EncoderExtendedFactory( EncoderHandle handle, int numChannels, int sampleRate, System *pSystem )
{
	if ( !handle || !pSystem || numChannels <= 0 )
		return 0;
	EncoderExtended *pEncoderExtended = EncoderExtended::CreateInstance( pSystem );
	if ( !pEncoderExtended )
	{
		return pEncoderExtended;
	}
	EncoderDesc *pEncoderDesc = ( EncoderDesc * )handle;
	pEncoderExtended->SetEncoder( pEncoderDesc->CreateInstance( numChannels, sampleRate, pSystem ) );
	if ( !pEncoderExtended->GetEncoder() )
	{
		pSystem->Delete( pEncoderExtended );
		return 0;
	}
	pEncoderExtended->GetEncoder()->SetSystem( pSystem );
	pEncoderExtended->GetEncoder()->SetChannels( numChannels );
	pEncoderExtended->GetEncoder()->SetSampleRate( sampleRate );
	pEncoderExtended->GetEncoder()->SetEncoderDesc( pEncoderDesc );
	return pEncoderExtended;
}

}
}
}
