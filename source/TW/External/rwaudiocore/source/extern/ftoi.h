#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class FToI
{
public:
	static __forceinline int Fast( float value )
	{
		int rounded;
		__asm
		{
			fld		value
			fistp	rounded
		}
		return rounded;
	}
};

}
}
}
