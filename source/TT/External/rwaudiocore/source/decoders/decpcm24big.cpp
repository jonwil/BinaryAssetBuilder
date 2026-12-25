#include "rw/audio/core/decoders/decpcm24big.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Pcm24BigDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, GUID, 0 };

DecoderDesc *Pcm24BigDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Pcm24BigDec::CreateInstanceEvent( Decoder *pDecoder )
{
	Pcm24BigDec *pThis = ( Pcm24BigDec * )pDecoder;
	pThis->Reset();
	return true;
}

}
}
}
