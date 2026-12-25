#include "rw/audio/core/decoders/declayer3.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Layer3Dec::sDecoderDesc = { GetSize, CreateInstanceEvent, ReleaseEvent, DecodeEvent, 0, 'MP30', LAYER3_BLOCKSAMPLES };

unsigned int Layer3Dec::GetSize( unsigned int numChannels, unsigned int *pAlignment )
{
	*pAlignment = 16;
	return sizeof( Layer3Dec );
}

Layer3Dec::Layer3Dec( int numChannels )
{
	int result = AllocateSynth( numChannels );
	result = AllocateHybrid( numChannels );
}

DecoderDesc *Layer3Dec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Layer3Dec::CreateInstanceEvent( Decoder *pDecoder )
{
	Layer3Dec *pThis = ( Layer3Dec * )pDecoder;
	pThis->mRemainingSamples = 0;
	pThis->mpEncodedSample = 0;
	int numChannels = pThis->GetChannels();
	new ( pThis ) Layer3Dec( numChannels );
	return true;
}

void Layer3Dec::ReleaseEvent( Decoder *pDecoder )
{
	Layer3Dec *pThis = ( Layer3Dec * )pDecoder;
	pThis->~Layer3Dec();
}

}
}
}
