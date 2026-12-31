#pragma once

#include "rw/audio/core/encoder.h"

namespace rw
{
namespace audio
{
namespace core
{

class EncoderExtended
{
public:
	int Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes );
	int Encode( short *ppSrc[], unsigned char *pDst, int numSamples, int *pNumBytes );
	int Flush( unsigned char *pDst, int *pNumBytes );
	int GetDataRateOverhead();
	float GetAverageDataRate();
	int GetEncodeMemoryRequired( int numSamples );
	void SetVbrQuality( float vbrQuality );
	void SetCbrRate( int cbrRate );
	void Release();

protected:
	static void TranslateS16ToF32( short *ppSrc[], float *pDst, int numChannels, int numSamples );

private:
	friend class EncoderRegistry;

	~EncoderExtended() {}

	void SetEncoder( Encoder *pEncoder )
	{
		mpEncoder = pEncoder;
	}

	Encoder *GetEncoder()
	{
		return mpEncoder;
	}

	static EncoderExtended *CreateInstance( System *pSystem );

	Encoder *mpEncoder;
};

}
}
}
