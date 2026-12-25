#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/pcm16bigenc.h"
#include "rw/audio/core/xas1enc.h"

namespace rw
{
namespace audio
{
namespace core
{

void EncoderRegistry::RegisterAllEncoders()
{
	RegisterEncoder( Xas1Enc::GetEncoderDesc() );
	RegisterEncoder( Pcm16BigEnc::GetEncoderDesc() );
}

EncoderRegistry *System::GetEncoderRegistry()
{
	if ( !mpEncoderRegistry )
	{
		mpEncoderRegistry = EncoderRegistry::CreateInstance( GetInstance() );
	}
	return mpEncoderRegistry;
}

}
}
}
