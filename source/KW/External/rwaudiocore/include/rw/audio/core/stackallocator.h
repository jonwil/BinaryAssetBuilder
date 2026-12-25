#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class System;

class StackAllocator
{
private:
	System *mpSystem;
	unsigned int mpUpperLimit;
	unsigned int mpLowerLimit;
	unsigned int mpTop;
};

extern StackAllocator gStackAllocator;

}
}
}
