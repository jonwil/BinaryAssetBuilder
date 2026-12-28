#include "rw/audio/core/encoderextended.h"

namespace rw
{
namespace audio
{
namespace core
{

const int MAX_CHANNELS = 64;
const int BLOCK_SIZE = 256;

EncoderExtended *EncoderExtended::CreateInstance( System *pSystem )
{
	EncoderExtended *pEncoderExtended;
	pSystem->New( &pEncoderExtended, 0, 16 );
	if ( !pEncoderExtended )
	{
		return 0;
	}
	return pEncoderExtended;
}

void EncoderExtended::Release()
{
	System *pSystem = mpEncoder->GetSystem();
	mpEncoder->Release();
	pSystem->Delete( this );
}

int EncoderExtended::GetDataRateOverhead()
{
	return mpEncoder->GetDataRateOverhead();
}

float EncoderExtended::GetAverageDataRate()
{
	return mpEncoder->GetAverageDataRate();
}

int EncoderExtended::GetEncodeMemoryRequired( int numSamples )
{
	return mpEncoder->GetEncodeMemoryRequired( numSamples + BLOCK_SIZE );
}

int EncoderExtended::GetSeekMemoryRequired( int numSamples )
{
	return mpEncoder->GetSeekMemoryRequired( numSamples + BLOCK_SIZE );
}

bool EncoderExtended::IsSeekable()
{
	return mpEncoder->IsSeekable();
}

void EncoderExtended::SetLoopInfo( int loopStart, int loopEnd )
{
	mpEncoder->SetLoopInfo( loopStart, loopEnd );
}

bool EncoderExtended::IsLoopInfoRequired()
{
	return mpEncoder->IsLoopInfoRequired();
}

void EncoderExtended::SetIsChunked( bool isChunked )
{
	mpEncoder->SetIsChunked( isChunked );
}

void EncoderExtended::SetVbrQuality( float vbrQuality )
{
	mpEncoder->SetVbrQuality( vbrQuality );
}

void EncoderExtended::SetCbrRate( int cbrRate )
{
	mpEncoder->SetCbrRate( cbrRate );
}

int EncoderExtended::Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	return mpEncoder->Encode( pSrc, pDst, numSamples, pNumBytes, pSeekData, pNumSeekBytes );
}

int EncoderExtended::Encode( short *ppSrc[], unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	int encoded = 0;
	short *pSrcChannels[MAX_CHANNELS];
	float tempBuffer[MAX_CHANNELS * BLOCK_SIZE];
	int numSamplesToEncode;
	int numBytes;
	int numSeekBytes;
	int ignoredSeekBytes;
	if ( !pNumSeekBytes )
		pNumSeekBytes = &ignoredSeekBytes;
	if ( mpEncoder->GetChannels() > MAX_CHANNELS )
		return -1;
	for ( int i = 0; i < mpEncoder->GetChannels(); i++ )
	{
		pSrcChannels[i] = ppSrc[i];
	}
	*pNumBytes = 0;
	*pNumSeekBytes = 0;
	while ( numSamples > 0 )
	{
		numSamplesToEncode = numSamples < BLOCK_SIZE ? numSamples : BLOCK_SIZE;
		TranslateS16ToF32( pSrcChannels, tempBuffer, mpEncoder->GetChannels(), numSamplesToEncode );
		numBytes = 0;
		numSeekBytes = 0;
		int count = mpEncoder->Encode( tempBuffer, pDst, numSamplesToEncode, &numBytes, pSeekData, &numSeekBytes );
		if ( count < 0 )
			return -1;
		encoded += count;
		*pNumBytes += numBytes;
		pDst += numBytes;
		*pNumSeekBytes += numSeekBytes;
		if ( pSeekData )
			pSeekData = ( char * )pSeekData + numSeekBytes;
		numSamples -= BLOCK_SIZE;
	}
	return encoded;
}

void EncoderExtended::TranslateS16ToF32( short *ppSrc[], float *pDst, int numChannels, int numSamples )
{
	int i;
	int j;
	for ( i = 0; i < numSamples; i++ )
	{
		for ( j = 0; j < numChannels; j++ )
		{
			*pDst = *ppSrc[j] * ( 1.0f / 32768.0f );
			pDst++;
			ppSrc[j]++;
		}
	}
	for ( i = numSamples; i < BLOCK_SIZE; i++ )
	{
		for ( j = 0; j < numChannels; j++ )
		{
			*pDst = ppSrc[j][-1] * ( 1.0f / 32768.0f );
			pDst++;
		}
	}
}

int EncoderExtended::Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	return mpEncoder->Flush( pDst, pNumBytes, pSeekData, pNumSeekBytes );
}

}
}
}
