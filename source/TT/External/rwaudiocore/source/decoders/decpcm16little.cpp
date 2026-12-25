#include "rw/audio/core/decoders/decpcm16little.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Pcm16LittleDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, GUID, 0 };

DecoderDesc *Pcm16LittleDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Pcm16LittleDec::CreateInstanceEvent( Decoder *pDecoder )
{
	Pcm16LittleDec *pThis = ( Pcm16LittleDec * )pDecoder;
	pThis->Reset();
	return true;
}

}
}
}
