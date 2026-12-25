#include "rw/audio/core/private/decpcmfloatnative.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc PcmFloatNativeDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, GUID, 0 };

DecoderDesc *PcmFloatNativeDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool PcmFloatNativeDec::CreateInstanceEvent( Decoder *pDecoder )
{
	PcmFloatNativeDec *pThis = ( PcmFloatNativeDec * )pDecoder;
	pThis->Reset();
	return true;
}

}
}
}
