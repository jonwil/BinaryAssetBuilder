#pragma once

#include "rw/audio/core/util.h"

namespace rw
{
namespace audio
{
namespace core
{

class CpuCycleAverager
{
public:
	CpuCycleAverager() : mSlotSwitcher( 0 )
	{
	}

	void OverRide( float cycles )
	{
		cycles *= 1.0f / CPU_CLOCK_MULTIPLIER;
		mAverage = cycles;
		mHistory[0] = cycles;
		mHistory[1] = cycles;
	}

private:
	float mAverage;
	float mHistory[2];
	int mSlotSwitcher;
};

}
}
}
