#pragma once

namespace EA
{
namespace Endian
{

inline unsigned short big_endian( const unsigned short x )
{
	return ( ( x & 0xFF ) << 8 ) | ( ( x >> 8 ) & 0xFF );
}

unsigned int big_endian( const unsigned int x );

}
}
