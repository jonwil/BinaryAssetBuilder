#include "rw/audio/core/decoders/decpcm8unsigned.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Pcm8UnsignedDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, GUID, 0 };

DecoderDesc *Pcm8UnsignedDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Pcm8UnsignedDec::CreateInstanceEvent( Decoder *pDecoder )
{
	Pcm8UnsignedDec *pThis = ( Pcm8UnsignedDec * )pDecoder;
	pThis->Reset();
	return true;
}

}
}
}
