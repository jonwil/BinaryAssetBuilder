#pragma once

namespace rw
{
namespace core
{
namespace stdc
{

void MemFill8( void *dst, unsigned char value, unsigned int size );
void MemCopy( void *dst, const void *src, unsigned int size );
void MemFill32( void *dst, unsigned int value, unsigned int size );

}
}
}
