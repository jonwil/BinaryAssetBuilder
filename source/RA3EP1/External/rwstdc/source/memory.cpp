#include <rw/core/stdc/memory.h>

namespace rw
{
namespace core
{
namespace stdc
{

void MemFill8( void *dst, unsigned char value, unsigned int size )
{
	unsigned int v = value;

	MemFill32( dst, ( v << 24 ) + ( v << 16 ) + ( v << 8 ) + v, size );
}

}
}
}
