#pragma once

namespace Simex
{

extern int ( *gprintf )( const char *format, ... );

class Allocator
{
public:
	static void *Alloc( int size );
	static int Free( void *memptr );
};

}
