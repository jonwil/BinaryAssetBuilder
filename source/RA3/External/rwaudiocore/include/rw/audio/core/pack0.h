#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class Pack0
{
public:
	static int PackUInt32( void *pDst, unsigned int value );

private:
	static const unsigned int UNSIGNED_RANGE_1 = 0xc0;
	static const unsigned int UNSIGNED_RANGE_2 = UNSIGNED_RANGE_1 + 0x3000;
	static const unsigned int UNSIGNED_RANGE_3 = UNSIGNED_RANGE_2 + 0xc0000;
	static const unsigned int UNSIGNED_RANGE_4 = UNSIGNED_RANGE_3 + 0x3000000;
};

}
}
}
