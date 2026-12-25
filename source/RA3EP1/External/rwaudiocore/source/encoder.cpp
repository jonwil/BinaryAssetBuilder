#include "rw/audio/core/encoder.h"

namespace rw
{
namespace audio
{
namespace core
{

void Encoder::Release()
{
	mpSystem->Delete( this );
}

int Encoder::GetDataRateOverhead()
{
	return mNumChannels * 10240;
}

}
}
}
