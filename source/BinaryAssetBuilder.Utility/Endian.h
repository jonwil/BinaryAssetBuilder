#pragma once

namespace EA
{
namespace Endian
{

inline unsigned int big_endian( const unsigned int x )
{
	return ( ( x & 0xFF ) << 24 ) | ( ( x & 0xFF00 ) << 8 ) | ( ( x >> 8 ) & 0xFF00 ) | ( ( x >> 24 ) & 0xFF );
}

inline unsigned short big_endian( const unsigned short x )
{
	return ( ( x & 0xFF ) << 8 ) | ( ( x >> 8 ) & 0xFF );
}

}
}
