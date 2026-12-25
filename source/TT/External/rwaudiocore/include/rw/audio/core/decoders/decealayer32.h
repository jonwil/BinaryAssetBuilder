#pragma once

#include "rw/audio/core/decoders/decealayer31.h"

namespace rw
{
namespace audio
{
namespace core
{

class EaLayer32PcmDec : public EaLayer3DecBase
{
public:
	static const unsigned int GUID = 'L32P';
	static DecoderDesc *GetDecoderDesc();

private:
	static DecoderDesc sDecoderDesc;
	static bool CreateInstanceEvent( Decoder *pDecoder );
};

class EaLayer32SpikeDec : public EaLayer3DecBase
{
public:
	static const unsigned int GUID = 'L32S';
	static DecoderDesc *GetDecoderDesc();

private:
	static DecoderDesc sDecoderDesc;
	static bool CreateInstanceEvent( Decoder *pDecoder );
};

}
}
}
