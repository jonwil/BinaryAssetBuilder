#pragma once

#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

class Encoder;
class EncoderExtended;

struct EncoderDesc
{
	unsigned int guid;
	Encoder *( *CreateInstance )( int numChannels, int sampleRate, System *pSystem );
	void *listNode;
	unsigned short maxLatency;
	unsigned char seekDataVersion;
	unsigned char isSeekable;
	unsigned char isLoopInfoRequired;
};

class EncoderRegistry
{
public:
	typedef void *EncoderHandle;

	void RegisterAllEncoders();
	EncoderHandle GetEncoderHandle( unsigned int guid );
	Encoder *EncoderFactory( EncoderHandle handle, int numChannels, int sampleRate, System *pSystem );
	EncoderExtended *EncoderExtendedFactory( EncoderHandle handle, int numChannels, int sampleRate, System *pSystem );
	EncoderHandle RegisterEncoder( EncoderDesc *pEncoderDesc );

private:
	friend class System;

	static EncoderDesc *GetEncoderDescFromNode( ListNode *pNode )
	{
		return ( EncoderDesc * )( ( char * )pNode - offsetof( EncoderDesc, listNode ) );
	}

	static EncoderRegistry *CreateInstance( System *pSystem );
	void Release();

	ListQueue mEncoderDescList;
	System *mpSystem;
};

}
}
}
