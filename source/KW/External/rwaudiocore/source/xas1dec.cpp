#include "rw/audio/core/xas1dec.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Xas1Dec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, 'Xas1', 128 };

DecoderDesc *Xas1Dec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Xas1Dec::CreateInstanceEvent( Decoder *pDecoder )
{
	Xas1Dec *pThis = ( Xas1Dec * )pDecoder;
	pThis->Reset();
	return true;
}

}
}
}
