#include <string.h>

#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

void Voice::ReleaseImmediate( bool isCreating )
{
	for ( int i = 0; i < mNumPlugIns; i++ )
	{
		if ( mpPlugIns[i] )
		{
			mpPlugIns[i]->ReleaseEvent();
			mpPlugIns[i]->~PlugIn();
		}
	}
	if ( !isCreating && !RemoveActiveVoice() )
	{
		mpSystem->mExpelledVoiceList.Remove( &mExpelNode );
	}
	mpSystem->Delete( this );
}

void Voice::ExpelImmediate( ExpelReason reason )
{
	if ( mState != STATE_EXPELLED )
	{
		mState = STATE_EXPELLED;
		mExpelReason = reason;
		mCpuCycleAverager.OverRide( 0.0f );
		mCpuTicks = 0;
		for ( unsigned int i = 0; i < mNumPlugIns; ++i )
		{
			mpPlugIns[i]->mCpuTicks = 0;
		}
		RemoveActiveVoice();
		mpSystem->mExpelledVoiceList.Push( &mExpelNode );
	}
}

bool Voice::RemoveActiveVoice()
{
	for ( int i = 0; i < mpSystem->mNumActiveVoices; i++ )
	{
		if ( mpSystem->mpVoiceListNodes[i].pVoice == this )
		{
			mpSystem->mNumActiveVoices--;
			memmove( &mpSystem->mpVoiceListNodes[i], &mpSystem->mpVoiceListNodes[i + 1], ( mpSystem->mNumActiveVoices - i ) * sizeof( VoiceListNode ) );
			return true;
		}
	}
	return false;
}

}
}
}
