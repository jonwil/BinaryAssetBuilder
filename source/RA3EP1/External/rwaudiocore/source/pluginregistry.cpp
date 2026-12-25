#include "rw/audio/core/pluginregistry.h"

namespace rw
{
namespace audio
{
namespace core
{

void PlugInRegistry::Release()
{
	mpSystem->Delete( this );
}

}
}
}
