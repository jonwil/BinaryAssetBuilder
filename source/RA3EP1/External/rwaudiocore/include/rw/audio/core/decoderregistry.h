#pragma once

#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

class Decoder;
class DecoderExtended;
class SampleBuffer;

struct DecoderDesc
{
	unsigned int ( *pGetSize )( unsigned int numChannels, unsigned int *pAlignment );
	bool ( *pCreateInstanceEvent )( Decoder *pDecoder );
	void ( *pReleaseEvent )( Decoder *pDecoder );
	int ( *pDecodeEvent )( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );
	void *listNode;
	unsigned int guid;
	unsigned short maxBlockSize;
};

class DecoderRegistry
{
public:
	typedef void *DecoderHandle;

	DecoderHandle RegisterDecoder( DecoderDesc *pDecoderDesc );
	void RegisterAllDecoders();
	DecoderHandle GetDecoderHandle( unsigned int guid );
	Decoder *DecoderFactory( DecoderHandle handle, unsigned int numChannels, unsigned int maxRequests, System *pSystem );
	DecoderExtended *DecoderExtendedFactory( DecoderHandle handle, unsigned int numChannels, unsigned int maxRequests, System *pSystem );

private:
	friend class System;

	static DecoderDesc *GetDecoderDescFromNode( ListNode *pNode )
	{
		return ( DecoderDesc * )( ( char * )pNode - offsetof( DecoderDesc, listNode ) );
	}

	static DecoderRegistry *CreateInstance( System *pSystem );
	void Release();

	ListQueue mDecoderDescList;
	System *mpSystem;
};

}
}
}
