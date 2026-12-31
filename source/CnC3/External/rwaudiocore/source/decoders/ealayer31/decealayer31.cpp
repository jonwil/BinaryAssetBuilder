#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/private/ealayer3core.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc EaLayer31Dec::sDecoderDesc = { GetSize, CreateInstanceEvent, ReleaseEvent, DecodeEvent, 0, 'EL31', EALAYER3_BLOCKSAMPLES };

DecoderDesc *EaLayer31Dec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

unsigned int EaLayer31Dec::GetSize( unsigned int numChannels, unsigned int *pAlignment )
{
	*pAlignment = 16;
	unsigned int size = sizeof( EaLayer31Dec );
	unsigned int numInstances = ( numChannels + 1 ) / 2;
	LinearAllocAddSize( &size, numInstances * sizeof( EALayer3Core * ), 1 );
	return size;
}

bool EaLayer31Dec::CreateInstanceEvent( Decoder *pDecoder )
{
	EaLayer31Dec *pThis = ( EaLayer31Dec * )pDecoder;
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
		pThis->mppEaLayer3Core[i] = new ( pThis->mppEaLayer3Core[i] ) EALayer3Core( numChannels );
	}
	pThis->mNewFeed = false;
	pThis->mLatency = MPEG_AUDIO_LAYER_LATENCY[3];
	return true;
}

void EaLayer31Dec::ReleaseEvent( Decoder *pDecoder )
{
	EaLayer31Dec *pThis = ( EaLayer31Dec * )pDecoder;
	if ( pThis->mppEaLayer3Core[0] )
	{
		for ( int i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i )
		{
			pThis->mppEaLayer3Core[i]->~EALayer3Core();
		}
		pThis->GetSystem()->Free( pThis->mppEaLayer3Core[0] );
	}
}

}
}
}
