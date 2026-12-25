#pragma once

namespace Endian
{

void ByteSwapInt16( short &val )
{
	short swapped = ( ( val & 0xFF ) << 8 ) | ( ( val >> 8 ) & 0xFF );
	val = swapped;
}

void ByteSwapInt32( int &val )
{
	int swapped = ( ( val & 0xFF ) << 24 ) | ( ( val & 0xFF00 ) << 8 ) | ( ( val & 0xFF0000 ) >> 8 ) | ( ( val >> 24 ) & 0xFF );
	val = swapped;
}

}
