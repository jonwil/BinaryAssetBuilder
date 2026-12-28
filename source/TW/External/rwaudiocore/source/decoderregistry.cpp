#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoder.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/private/pbase.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderRegistry *DecoderRegistry::CreateInstance( System *pSystem )
{
	DecoderRegistry *pDecoderRegistry;
	pSystem->New( &pDecoderRegistry, 0, 16 );
	if ( !pDecoderRegistry )
	{
		return pDecoderRegistry;
	}
	pDecoderRegistry->mpSystem = pSystem;
	return pDecoderRegistry;
}

void DecoderRegistry::Release()
{
	mpSystem->Delete( this );
}

DecoderRegistry::DecoderHandle DecoderRegistry::GetDecoderHandle( unsigned int guid )
{
	ListNode *pNode = mDecoderDescList.GetHead();
	while ( pNode )
	{
		DecoderDesc *pDecoderDesc = GetDecoderDescFromNode( pNode );
		pNode = pNode->GetNext();
		if ( pDecoderDesc->guid == guid )
		{
			return pDecoderDesc;
		}
	}
	return 0;
}

DecoderRegistry::DecoderHandle DecoderRegistry::RegisterDecoder( DecoderDesc *pDecoderDesc )
{
	ListNode *pNode = mDecoderDescList.GetHead();
	while ( pNode )
	{
		DecoderDesc *pRegisteredDecoderDesc = GetDecoderDescFromNode( pNode );
		pNode = pNode->GetNext();
		if ( pRegisteredDecoderDesc->guid == pDecoderDesc->guid )
		{
			return pRegisteredDecoderDesc;
		}
	}
	mDecoderDescList.Push( ( ListNode * )&pDecoderDesc->listNode );
	return pDecoderDesc;
}

Decoder *DecoderRegistry::DecoderFactory( DecoderHandle handle, unsigned int numChannels, unsigned int maxRequests, System *pSystem )
{
	if ( !handle || !pSystem || !numChannels || !maxRequests || maxRequests > 255 )
		return 0;
	DecoderDesc *pDescriptor = ( DecoderDesc * )handle;
	unsigned int decoderAlignment;
	unsigned int decoderInstanceSize = pDescriptor->pGetSize( numChannels, &decoderAlignment );
	unsigned int fullSize = decoderInstanceSize;
	unsigned int requestDescArraySize = maxRequests * sizeof( Decoder::RequestDesc );
	LinearAllocAddSize( &fullSize, requestDescArraySize, 8 );
	bool isBlockBased = pDescriptor->maxBlockSize != 0;
	unsigned int largestAlignment = decoderAlignment;
	if ( isBlockBased )
	{
		unsigned int sampleBufferAlignment;
		unsigned int sampleBufferInstanceSize = SampleBuffer::GetSize( numChannels, 2, pDescriptor->maxBlockSize, &sampleBufferAlignment, pSystem );
		LinearAllocAddSize( &fullSize, sampleBufferInstanceSize, sampleBufferAlignment );
		largestAlignment = decoderAlignment > sampleBufferAlignment ? decoderAlignment : sampleBufferAlignment;
	}

	Decoder *pDecoder;
	System::GetInstance()->New( &pDecoder, fullSize, largestAlignment );
	if ( !pDecoder )
	{
		return 0;
	}
	pDecoder->mpReleaseEvent = pDescriptor->pReleaseEvent;
	pDecoder->mSampleBufferStorage = 0;
	pDecoder->SetChannels( numChannels );
	pDecoder->SetSystem( pSystem );
	if ( !pDescriptor->pCreateInstanceEvent( pDecoder ) )
	{
		goto Error;
	}
	pDecoder->mpDecoder = pDecoder;
	pDecoder->mpDecodeEvent = pDescriptor->pDecodeEvent;
	pDecoder->mGuid = pDescriptor->guid;
	pDecoder->mInstanceSize = fullSize;
	pDecoder->mDecodedSamplesAvailable = 0;
	pDecoder->mDecodeSlotSamplesDecoded = 0;
	pDecoder->mFeedSlot = 0;
	pDecoder->mPrepareSlot = 0;
	pDecoder->mDecodeSlot = 0;
	pDecoder->mMaxSlots = ( unsigned char )maxRequests;
	pDecoder->mIsBlockBased = isBlockBased;

	unsigned int allocAddress = ( unsigned int )pDecoder + decoderInstanceSize;
	unsigned int requestDescBase;
	LinearAlloc( &requestDescBase, &allocAddress, requestDescArraySize, 8 );
	pDecoder->mRequestDescOffset = requestDescBase - ( unsigned int )pDecoder;
	if ( isBlockBased )
	{
		unsigned int sampleBufferAlignment;
		unsigned int sampleBufferInstanceSize = SampleBuffer::GetSize( numChannels, 2, pDescriptor->maxBlockSize, &sampleBufferAlignment, pSystem );
		unsigned int sampleBufferBase;
		LinearAlloc( &sampleBufferBase, &allocAddress, sampleBufferInstanceSize, sampleBufferAlignment );
		pDecoder->mSampleBufferOffset = ( unsigned short )( sampleBufferBase - ( unsigned int )pDecoder );
		unsigned int storageSize = pDescriptor->maxBlockSize * numChannels * sizeof( float );
		pDecoder->mSampleBufferStorage = pSystem->Alloc( storageSize, "Decoder block storage", 128 );
		if ( !pDecoder->mSampleBufferStorage )
		{
			goto Error;
		}
		SampleBuffer::CreateInstance( numChannels, 2, pDescriptor->maxBlockSize, ( void * )sampleBufferBase, pDecoder->mSampleBufferStorage, pSystem );
	}

	Decoder::RequestDesc *pRequestDescs = ( Decoder::RequestDesc * )( ( unsigned int )pDecoder + pDecoder->mRequestDescOffset );
	for ( int i = 0; i < pDecoder->mMaxSlots; i++ )
	{
		Decoder::RequestDesc *pRequestDesc = &pRequestDescs[i];
		pRequestDesc->pSrc = 0;
		pRequestDesc->numSamples = 0;
	}
	return pDecoder;

Error:
	pDecoder->Release();
	return 0;
}

}
}
}
