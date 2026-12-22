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

inline unsigned int GetCpuTicks()
{
	__asm rdtsc
}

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

}
}
}
