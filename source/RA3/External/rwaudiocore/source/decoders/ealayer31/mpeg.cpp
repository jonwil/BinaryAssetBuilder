#include "rw/audio/core/private/mpegcommon.h"
#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

CMpegBase::CMpegBase()
{
	mResetSynthRequired = 0;
	mOpened = 0;
	mHeader = 0;
	mpPolySynthHistoryF = 0;
	mpPolySynthHistoryS = 0;
	mpLoadedPolySynthHistoryF = 0;
	mpLoadedPolySynthHistoryS = 0;
}

CMpegBase::~CMpegBase()
{
	FreeSynth();
}

int CMpegBase::AllocateSynth( int numChannels )
{
	unsigned int floatSize;
	floatSize = numChannels * sizeof( PolySynthHistoryF );
	mpPolySynthHistoryF = ( PolySynthHistoryF * )System::GetInstance()->Alloc( floatSize, "PolySynthHistoryF", 16 );
	if ( !mpPolySynthHistoryF )
	{
		return -1;
	}
	MemSet( mpPolySynthHistoryF, 0, floatSize );
	return 0;
}

void CMpegBase::FreeSynth()
{
	if ( mpPolySynthHistoryF )
	{
		System::GetInstance()->Free( mpPolySynthHistoryF );
	}
}

}
}
}
