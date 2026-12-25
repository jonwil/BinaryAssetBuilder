#pragma once

#include "rw/audio/core/encoderregistry.h"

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

	virtual int Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes ) = 0;
	virtual int Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes ) = 0;
	virtual int GetDataRateOverhead();
	float GetAverageDataRate()
	{
		return mAverageDataRate;
	}

	int GetEncodeMemoryRequired( int numSamples )
	{
		return ( int )( numSamples * mAverageDataRate / mSampleRate ) + GetDataRateOverhead();
	}

	virtual int GetSeekMemoryRequired( int numSamples )
	{
		return 0;
	}

	int GetSeekDataVersion()
	{
		return mpEncoderDesc->seekDataVersion;
	}

	unsigned short GetMaxLatency()
	{
		return mpEncoderDesc->maxLatency;
	}

	bool IsSeekable()
	{
		return mpEncoderDesc->isSeekable ? true : false;
	}

	void SetVbrQuality( float vbrQuality )
	{
		mVbrQuality = vbrQuality;
		mBitRateManagement = BITRATEMANAGEMENT_USINGVBR;
	}

	void SetCbrRate( int cbrRate )
	{
		mCbrRate = cbrRate;
		mBitRateManagement = BITRATEMANAGEMENT_USINGCBR;
	}

	void SetLoopInfo( int loopStart, int loopEnd )
	{
		mLoopStart = loopStart;
		mLoopEnd = loopEnd;
	}

	bool IsLoopInfoRequired()
	{
		return mpEncoderDesc->isLoopInfoRequired ? true : false;
	}

	void SetIsChunked( bool isChunked )
	{
		mIsChunked = isChunked;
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

private:
	System *mpSystem;
	EncoderDesc *mpEncoderDesc;

protected:
	float mAverageDataRate;
	float mVbrQuality;
	int mCbrRate;
	int mLoopStart;
	int mLoopEnd;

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

	void SetEncoderDesc( EncoderDesc *pEncoderDesc )
	{
		mpEncoderDesc = pEncoderDesc;
	}

	int mSampleRate;
	unsigned char mNumChannels;
	unsigned char mBitRateManagement;

protected:
	bool mIsChunked;
};

}
}
}
