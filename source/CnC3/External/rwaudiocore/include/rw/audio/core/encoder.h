#pragma once

#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

class Encoder
{
public:
	enum BitRateManagement
	{
		BITRATEMANAGEMENT_USINGVBR = 0,
		BITRATEMANAGEMENT_USINGCBR = 1
	};

	virtual int Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes ) = 0;
	virtual int Flush( unsigned char *pDst, int *pNumBytes ) = 0;
	virtual int GetDataRateOverhead();
	float GetAverageDataRate();
	int GetEncodeMemoryRequired( int numSamples );
	void SetVbrQuality( float vbrQuality );

	void SetCbrRate( int cbrRate )
	{
		mCbrRate = cbrRate;
		mBitRateManagement = BITRATEMANAGEMENT_USINGCBR;
	}

	virtual void Release();

	System *GetSystem()
	{
		return mpSystem;
	}

	int GetChannels()
	{
		return mNumChannels;
	}

	int GetSampleRate()
	{
		return mSampleRate;
	}

protected:
	virtual ~Encoder() {}

	float mAverageDataRate;
	float mVbrQuality;
	int mCbrRate;

private:
	friend class EncoderRegistry;

	void SetSystem( System *pSystem )
	{
		mpSystem = pSystem;
	}

	void SetChannels( int numChannels )
	{
		mNumChannels = ( unsigned char )numChannels;
	}

	void SetSampleRate( int sampleRate )
	{
		mSampleRate = sampleRate;
	}

	System *mpSystem;
	int mSampleRate;
	unsigned char mNumChannels;
	unsigned char mBitRateManagement;
};

}
}
}
