#include "rw/audio/core/decoders/decpcm24little.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Pcm24LittleDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, GUID, 0 };

DecoderDesc *Pcm24LittleDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Pcm24LittleDec::CreateInstanceEvent( Decoder *pDecoder )
{
	Pcm24LittleDec *pThis = ( Pcm24LittleDec * )pDecoder;
	pThis->Reset();
	return true;
}

}
}
}
