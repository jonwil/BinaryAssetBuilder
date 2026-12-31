#pragma once

#include <rw/core/stdc/memory.h>

namespace rw
{
namespace audio
{
namespace core
{

const float PI = 3.1415926535f;
const float CPU_CLOCK_MULTIPLIER = 1.0f;
const float DECIBEL_MIN = -1000.0f;
const float CENTS_MIN = -100000.0f;
const float PITCHLINEARTOCENTSCONST = 3986.3137f;

inline void *MemSet( void *dst, int value, unsigned int size )
{
	rw::core::stdc::MemFill8( dst, ( unsigned char )value, size );
	void *result = dst;
	return result;
}

inline void *MemCpy( void *dst, void *src, unsigned int size )
{
	rw::core::stdc::MemCopy( dst, src, size );
	return dst;
}

template <typename T> inline T AlignUp( T value, unsigned int alignment )
{
	unsigned int mask = alignment - 1;
	return ( T )( ( ( unsigned int )value + mask ) & ~mask );
}

template <typename T> inline T AlignDown( T value, unsigned int alignment )
{
	unsigned int mask = alignment - 1;
	return ( T )( ( unsigned int )value & ~mask );
}

inline void LinearAllocAddSize( unsigned int *pSize, unsigned int size, unsigned int alignment )
{
	*pSize = AlignUp( *pSize, alignment );
	*pSize += size;
}

template <typename T, typename U> inline void LinearAlloc( T *pObject, U *pAddress, unsigned int size, unsigned int alignment )
{
	*pObject = ( T )AlignUp( *pAddress, alignment );
	*pAddress = ( U )( ( unsigned int )*pObject + size );
}

inline unsigned int GetCpuCycle()
{
	__asm rdtsc
}

class CpuCycleCounter
{
public:
	void Reset()
	{
		mCpuCycles = 0;
		mStarted = false;
	}

	void Start()
	{
		mCpuCycleStart = GetCpuCycle();
		mStarted = true;
	}

	void Stop()
	{
		mCpuCycles += GetCpuCycle() - mCpuCycleStart;
		mStarted = false;
	}

	unsigned int GetCycles()
	{
		return mCpuCycles;
	}

private:
	unsigned int mCpuCycles;
	unsigned int mCpuCycleStart;
	bool mStarted;
};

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

	void Average( float cycles )
	{
		mHistory[mSlotSwitcher] = cycles;
		mSlotSwitcher ^= 1;
		mAverage = ( mHistory[0] + mHistory[1] ) * 0.5f;
	}

	float GetAverage()
	{
		return mAverage * CPU_CLOCK_MULTIPLIER;
	}

private:
	float mAverage;
	float mHistory[2];
	int mSlotSwitcher;
};

}
}
}
