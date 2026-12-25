#include "rw/audio/core/private/ealayer3core.h"

namespace rw
{
namespace audio
{
namespace core
{

EALayer3Core::EALayer3Core( int numChannels )
{
	int result = AllocateSynth( numChannels );
	result = AllocateHybrid( numChannels );
}

EALayer3Core::~EALayer3Core()
{
}

}
}
}
