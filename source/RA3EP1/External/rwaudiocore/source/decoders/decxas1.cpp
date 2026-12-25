#include "rw/audio/core/decoders/decxas1.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Xas1Dec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, GUID, SAMPLES_PER_GROUP };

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
