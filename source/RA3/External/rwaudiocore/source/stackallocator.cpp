#include "rw/audio/core/system.h"
#include "rw/audio/core/stackallocator.h"

namespace rw
{
namespace audio
{
namespace core
{

StackAllocator gStackAllocator;

System::System()
{
	mpStackAllocator = new( &gStackAllocator ) StackAllocator();
}

}
}
}
