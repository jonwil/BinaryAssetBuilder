#pragma once

#include <new>

// For memory that nothing can go on without. The exception ends the asset with an error, a null pointer would end the program.
inline void *CheckMemory( void *memory )
{
	if ( !memory )
		throw std::bad_alloc();
	return memory;
}
