#include "rw/audio/core/encoder.h"

namespace rw
{
namespace audio
{
namespace core
{

void Encoder::Release()
{
	mpSystem->Delete( this );
}

int Encoder::GetDataRateOverhead()
{
	return mNumChannels * 10240;
}

float Encoder::GetAverageDataRate()
{
	return mAverageDataRate;
}

int Encoder::GetEncodeMemoryRequired( int numSamples )
{
	return ( int )( numSamples * mAverageDataRate / mSampleRate ) + GetDataRateOverhead();
}

void Encoder::SetVbrQuality( float vbrQuality )
{
	mVbrQuality = vbrQuality;
	mBitRateManagement = BITRATEMANAGEMENT_USINGVBR;
}

}
}
}
