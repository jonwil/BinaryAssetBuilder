#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/private/ealayer3core.h"
#include "rw/audio/core/decoders/decealayer32.h"
#include <string.h>

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc EaLayer31Dec::sDecoderDesc = { GetSize, CreateInstanceEvent, ReleaseEvent, DecodeEvent, 0, GUID, EALAYER3_BLOCKSAMPLES };

DecoderDesc *EaLayer31Dec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

DecoderDesc EaLayer32PcmDec::sDecoderDesc = { GetSize, CreateInstanceEvent, ReleaseEvent, DecodeEvent, 0, GUID, EALAYER3_BLOCKSAMPLES };

DecoderDesc *EaLayer32PcmDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

DecoderDesc EaLayer32SpikeDec::sDecoderDesc = { GetSize, CreateInstanceEvent, ReleaseEvent, DecodeEvent, 0, GUID, EALAYER3_BLOCKSAMPLES };

DecoderDesc *EaLayer32SpikeDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

unsigned int EaLayer3DecBase::GetSize( unsigned int numChannels, unsigned int *pAlignment )
{
	*pAlignment = 16;
	unsigned int size = sizeof( EaLayer3DecBase );
	unsigned int numInstances = ( numChannels + 1 ) / 2;
	LinearAllocAddSize( &size, numInstances * sizeof( EALayer3Core * ), 1 );
	return size;
}

bool EaLayer3DecBase::CreateInstance( Decoder *pDecoder, char version )
{
	EaLayer3DecBase *pThis = ( EaLayer3DecBase * )pDecoder;
	pThis->mVersion = version;
	pThis->mRemainingSamples = 0;
	pThis->mpEncodedSample = 0;
	pThis->mTotalChannels = pThis->GetChannels();
	pThis->mNumEaLayer3CoreInstances = ( pThis->mTotalChannels + 1 ) / 2;
	void *pMemory = pThis + 1;
	LinearAlloc( &pThis->mppEaLayer3Core, &pMemory, pThis->mNumEaLayer3CoreInstances * sizeof( EALayer3Core * ), 1 );

	unsigned int instanceSize = sizeof( EALayer3Core );
	unsigned int requiredSize = 0;
	for ( int i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i )
	{
		LinearAllocAddSize( &requiredSize, instanceSize, 16 );
	}
	void *pAlloc = pThis->GetSystem()->Alloc( requiredSize, "EALayer3Core Instances", 16 );
	for ( int i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i )
	{
		int numChannels;
		if ( i == pThis->mTotalChannels / 2 )
		{
			numChannels = 1;
		}
		else
		{
			numChannels = 2;
		}
		LinearAlloc( &pThis->mppEaLayer3Core[i], &pAlloc, instanceSize, 16 );
		memset( pThis->mppEaLayer3Core[i], 0, instanceSize );
		pThis->mppEaLayer3Core[i] = new ( pThis->mppEaLayer3Core[i] ) EALayer3Core( numChannels );
		pThis->mppEaLayer3Core[i]->SetSystem( pThis->GetSystem() );
	}
	pThis->mSkipSamples = 0;
	pThis->mNewFeed = false;
	pThis->mLatency = MPEG_AUDIO_LAYER_LATENCY[3];
	return true;
}

void EaLayer3DecBase::ReleaseEvent( Decoder *pDecoder )
{
	EaLayer3DecBase *pThis = ( EaLayer3DecBase * )pDecoder;
	if ( pThis->mppEaLayer3Core[0] )
	{
		for ( int i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i )
		{
			pThis->mppEaLayer3Core[i]->~EALayer3Core();
		}
		pThis->GetSystem()->Free( pThis->mppEaLayer3Core[0] );
	}
}

bool EaLayer31Dec::CreateInstanceEvent( Decoder *pDecoder )
{
	return CreateInstance( pDecoder, USE_EALAYER31 );
}

bool EaLayer32PcmDec::CreateInstanceEvent( Decoder *pDecoder )
{
	return CreateInstance( pDecoder, USE_EALAYER32PCM );
}

bool EaLayer32SpikeDec::CreateInstanceEvent( Decoder *pDecoder )
{
	return CreateInstance( pDecoder, USE_EALAYER32SPIKE );
}

}
}
}
