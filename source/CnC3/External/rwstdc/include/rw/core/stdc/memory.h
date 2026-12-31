#pragma once

namespace rw
{
namespace core
{
namespace stdc
{

void MemMove( void *dst, const void *src, unsigned int size );
void MemFill8( void *dst, unsigned char value, unsigned int size );
void MemFill16( void *dst, unsigned short value, unsigned int size );
void MemClear( void *dst, unsigned int size );
void MemFillSpecific( void *dst, const void *value, unsigned int size, unsigned int valueSize );
int MemCompare( const void *a, const void *b, unsigned int size );
void MemCopy( void *dst, const void *src, unsigned int size );
void MemFill32( void *dst, unsigned int value, unsigned int size );

}
}
}
