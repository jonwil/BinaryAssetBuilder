#include "rw/audio/core/pack0.h"

namespace rw
{
namespace audio
{
namespace core
{

int Pack0::PackUInt32( void *pDst, unsigned int value )
{
	unsigned char *pBytes = ( unsigned char * )pDst;
	if ( value < UNSIGNED_RANGE_1 )
	{
		pBytes[0] = ( unsigned char )value;
		return 1;
	}
	if ( value < UNSIGNED_RANGE_2 )
	{
		value = ( value - UNSIGNED_RANGE_1 ) | 0xc000;
		pBytes[0] = ( unsigned char )( value >> 8 );
		pBytes[1] = ( unsigned char )value;
		return 2;
	}
	if ( value < UNSIGNED_RANGE_3 )
	{
		value = ( value - UNSIGNED_RANGE_2 ) | 0xf00000;
		pBytes[0] = ( unsigned char )( value >> 16 );
		pBytes[1] = ( unsigned char )( value >> 8 );
		pBytes[2] = ( unsigned char )value;
		return 3;
	}
	if ( value < UNSIGNED_RANGE_4 )
	{
		value = ( value - UNSIGNED_RANGE_3 ) | 0xfc000000;
		pBytes[0] = ( unsigned char )( value >> 24 );
		pBytes[1] = ( unsigned char )( value >> 16 );
		pBytes[2] = ( unsigned char )( value >> 8 );
		pBytes[3] = ( unsigned char )value;
		return 4;
	}
	pBytes[0] = 0xff;
	pBytes[1] = ( unsigned char )( value >> 24 );
	pBytes[2] = ( unsigned char )( value >> 16 );
	pBytes[3] = ( unsigned char )( value >> 8 );
	pBytes[4] = ( unsigned char )value;
	return 5;
}

}
}
}
