#include "rw/audio/core/decoders/decpcm8signed.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Pcm8SignedDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, GUID, 0 };

DecoderDesc *Pcm8SignedDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Pcm8SignedDec::CreateInstanceEvent( Decoder *pDecoder )
{
	Pcm8SignedDec *pThis = ( Pcm8SignedDec * )pDecoder;
	pThis->Reset();
	return true;
}

}
}
}
