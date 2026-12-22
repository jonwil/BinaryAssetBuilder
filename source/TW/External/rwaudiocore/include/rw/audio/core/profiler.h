#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class System;

class Profiler
{
public:
	virtual void Release();

private:
	double mNextTick;
	float mCurrentCpu;
	unsigned int mCyclesPerSecond;
	unsigned int mStartCycleSecond;
	unsigned int mStartCycle;
	unsigned int mLastCycle;
	unsigned int mPeakCycles;
	int mFirstVal;
	int mWrapCount;
	System *mpSystem;
};

}
}
}
