#include "rw/audio/core/decoders/decpcm16big.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Pcm16BigDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, GUID, 0 };

DecoderDesc *Pcm16BigDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Pcm16BigDec::CreateInstanceEvent( Decoder *pDecoder )
{
	Pcm16BigDec *pThis = ( Pcm16BigDec * )pDecoder;
	pThis->Reset();
	return true;
}

}
}
}
