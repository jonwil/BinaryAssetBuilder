#include <endian.h>
#include "rw/audio/core/encoders/encpcm16big.h"

namespace rw
{
namespace audio
{
namespace core
{

EncoderDesc Pcm16BigEnc::sEncoderDesc = { 'P6B0', CreateInstance, 0, 0, 0, 1, 0 };

EncoderDesc *Pcm16BigEnc::GetEncoderDesc()
{
	return &sEncoderDesc;
}

Encoder *Pcm16BigEnc::CreateInstance( int numChannels, int sampleRate, System *pSystem )
{
	Pcm16BigEnc *pThis;
	pSystem->New( &pThis, 0, 16 );
	if ( !pThis )
	{
		goto Error;
	}
	pThis->mAverageDataRate = sampleRate * numChannels * 2.0f;
	pThis->mVbrQuality = 0.0f;
	pThis->mCbrRate = 4000;
	return pThis;

Error:
	return 0;
}

int Pcm16BigEnc::Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	short *pOut = ( short * )pDst;
	int totalSamples = GetChannels() * numSamples;
	for ( int i = 0; i < totalSamples; i++ )
	{
		short sample = ( short )( *pSrc++ * 32767.0f );
		ENDIAN::ToBig( *pOut++, sample );
	}
	*pNumBytes = totalSamples * 2;
	if ( pNumSeekBytes )
	{
		*pNumSeekBytes = 0;
	}
	return numSamples;
}

int Pcm16BigEnc::Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	*pNumBytes = 0;
	if ( pNumSeekBytes )
	{
		*pNumSeekBytes = 0;
	}
	return 0;
}

}
}
}
