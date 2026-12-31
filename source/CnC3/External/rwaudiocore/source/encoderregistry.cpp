#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/encoder.h"

namespace rw
{
namespace audio
{
namespace core
{

EncoderRegistry *EncoderRegistry::CreateInstance( System *pSystem )
{
	EncoderRegistry *pEncoderRegistry;
	pSystem->New( &pEncoderRegistry, 0, 16 );
	if ( !pEncoderRegistry )
	{
		return pEncoderRegistry;
	}
	pEncoderRegistry->mpSystem = pSystem;
	return pEncoderRegistry;
}

void EncoderRegistry::Release()
{
	mpSystem->Delete( this );
}

EncoderRegistry::EncoderHandle EncoderRegistry::GetEncoderHandle( unsigned int guid )
{
	ListNode *pNode = mEncoderDescList.GetHead();
	while ( pNode )
	{
		EncoderDesc *pEncoderDesc = GetEncoderDescFromNode( pNode );
		pNode = pNode->GetNext();
		if ( pEncoderDesc->guid == guid )
		{
			return pEncoderDesc;
		}
	}
	return 0;
}

EncoderRegistry::EncoderHandle EncoderRegistry::RegisterEncoder( EncoderDesc *pEncoderDesc )
{
	ListNode *pNode = mEncoderDescList.GetHead();
	while ( pNode )
	{
		EncoderDesc *pRegisteredEncoderDesc = GetEncoderDescFromNode( pNode );
		pNode = pNode->GetNext();
		if ( pRegisteredEncoderDesc->guid == pEncoderDesc->guid )
		{
			return pRegisteredEncoderDesc;
		}
	}
	mEncoderDescList.Push( ( ListNode * )&pEncoderDesc->listNode );
	return pEncoderDesc;
}

Encoder *EncoderRegistry::EncoderFactory( EncoderHandle handle, int numChannels, int sampleRate, System *pSystem )
{
	EncoderDesc *pEncoderDesc = ( EncoderDesc * )handle;
	Encoder *pEncoder = pEncoderDesc->CreateInstance( numChannels, sampleRate, pSystem );
	if ( !pEncoder )
	{
		return pEncoder;
	}
	pEncoder->SetSystem( pSystem );
	pEncoder->SetChannels( numChannels );
	pEncoder->SetSampleRate( sampleRate );
	return pEncoder;
}

}
}
}
