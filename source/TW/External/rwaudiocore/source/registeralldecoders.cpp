#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/decoders/decealayer3.h"
#include "rw/audio/core/decoders/declayer3.h"
#include "rw/audio/core/xas1dec.h"
#include "rw/audio/core/xasdec.h"
#include "rw/audio/core/pcm16bigdec.h"

namespace rw
{
namespace audio
{
namespace core
{

void DecoderRegistry::RegisterAllDecoders()
{
	RegisterDecoder( EaLayer31Dec::GetDecoderDesc() );
	RegisterDecoder( EaLayer3Dec::GetDecoderDesc() );
	RegisterDecoder( Layer3Dec::GetDecoderDesc() );
	RegisterDecoder( Xas1Dec::GetDecoderDesc() );
	RegisterDecoder( XasDec::GetDecoderDesc() );
	RegisterDecoder( Pcm16BigDec::GetDecoderDesc() );
}

DecoderRegistry *System::GetDecoderRegistry()
{
	if ( !mpDecoderRegistry )
	{
		mpDecoderRegistry = DecoderRegistry::CreateInstance( GetInstance() );
	}
	return mpDecoderRegistry;
}

}
}
}
