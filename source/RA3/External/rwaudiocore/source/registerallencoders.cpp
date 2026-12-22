#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/encoders/encxas1.h"
#include "rw/audio/core/encoders/encpcm16big.h"
#include "rw/audio/core/encoders/enceaxma.h"
#include "rw/audio/core/encoders/encgcadpcm.h"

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
	RegisterEncoder( EaXmaEnc::GetEncoderDesc() );
	RegisterEncoder( GcadpcmEnc::GetEncoderDesc() );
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
