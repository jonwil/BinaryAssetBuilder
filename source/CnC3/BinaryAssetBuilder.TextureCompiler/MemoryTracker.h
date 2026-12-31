#pragma once

#include <stdlib.h>

namespace Memory
{

struct AllocInfo
{
	unsigned char Unknown000[1048];
};

extern unsigned int NumAllocs;
extern AllocInfo *Head;
extern AllocInfo *Tail;
extern unsigned int kPreGuard[2];
extern unsigned int kPostGuard[2];

}

#define MT_NEW_ARRAY( type ) new type
#define MT_DELETE_ARRAY( pointer ) delete [] pointer
#define MT_ALLOC( size ) ::malloc( size )
#define MT_REALLOC( pointer, size ) ::realloc( pointer, size )
#define MT_FREE( pointer ) ::free( pointer )
