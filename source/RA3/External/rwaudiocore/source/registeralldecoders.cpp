#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/decoders/decealayer32.h"
#include "rw/audio/core/decoders/decealayer3.h"
#include "rw/audio/core/decoders/declayer3.h"
#include "rw/audio/core/decoders/decpcm16big.h"
#include "rw/audio/core/decoders/decpcm16little.h"
#include "rw/audio/core/decoders/decpcm24big.h"
#include "rw/audio/core/decoders/decpcm24little.h"
#include "rw/audio/core/decoders/decpcm8signed.h"
#include "rw/audio/core/decoders/decpcm8unsigned.h"
#include "rw/audio/core/decoders/decxas.h"
#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/private/decpcmfloatnative.h"

namespace rw
{
namespace audio
{
namespace core
{

void DecoderRegistry::RegisterAllDecoders()
{
	RegisterDecoder( EaLayer31Dec::GetDecoderDesc() );
	RegisterDecoder( EaLayer32PcmDec::GetDecoderDesc() );
	RegisterDecoder( EaLayer32SpikeDec::GetDecoderDesc() );
	RegisterDecoder( EaLayer3Dec::GetDecoderDesc() );
	RegisterDecoder( Layer3Dec::GetDecoderDesc() );
	RegisterDecoder( Pcm16BigDec::GetDecoderDesc() );
	RegisterDecoder( Pcm16LittleDec::GetDecoderDesc() );
	RegisterDecoder( Pcm24BigDec::GetDecoderDesc() );
	RegisterDecoder( Pcm24LittleDec::GetDecoderDesc() );
	RegisterDecoder( Pcm8SignedDec::GetDecoderDesc() );
	RegisterDecoder( Pcm8UnsignedDec::GetDecoderDesc() );
	RegisterDecoder( XasDec::GetDecoderDesc() );
	RegisterDecoder( Xas1Dec::GetDecoderDesc() );
	RegisterDecoder( PcmFloatNativeDec::GetDecoderDesc() );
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
