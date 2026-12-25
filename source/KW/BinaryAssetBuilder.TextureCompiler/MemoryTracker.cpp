#include "MemoryTracker.h"

namespace Memory
{

unsigned int NumAllocs;
AllocInfo *Head;
AllocInfo *Tail;
unsigned int kPreGuard[2];
unsigned int kPostGuard[2];

}
