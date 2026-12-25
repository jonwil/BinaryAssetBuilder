#pragma once

namespace EA
{
namespace Allocator
{

class ICoreAllocator
{
public:
	virtual ~ICoreAllocator()
	{
	}

	virtual void *Alloc( size_t size, const char *name, unsigned int flags ) = 0;
	virtual void *Alloc( size_t size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset = 0 ) = 0;
	virtual void Free( void *block, size_t size = 0 ) = 0;
};

}
}
