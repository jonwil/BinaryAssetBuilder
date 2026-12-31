#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class BitGetter
{
public:
	BitGetter() {}
	~BitGetter() {}

	void SetBitBuffer( void *pBuffer )
	{
		mpBitBuffer = (unsigned char *)pBuffer;
		mBitPosition = 0;
	}

	unsigned int GetBitPosition() { return mBitPosition; }

	unsigned int GetBits( unsigned int numBits )
	{
		unsigned int bits = 0;
		while ( numBits > 0 )
		{
			unsigned int byteIndex = mBitPosition >> 3;
			unsigned int bitIndex = mBitPosition % 8;
			unsigned int bitCount = 8 - bitIndex;
			if ( bitCount > numBits )
				bitCount = numBits;
			bits = ( bits << bitCount ) | ( ( mpBitBuffer[byteIndex] >> ( 8 - bitIndex - bitCount ) ) & ( ( 1 << bitCount ) - 1 ) );
			mBitPosition += bitCount;
			numBits -= bitCount;
		}
		return bits;
	}

private:
	unsigned char *mpBitBuffer;
	unsigned int mBitPosition;
};

}
}
}
