#include "rw/audio/core/private/mpegcommon.h"
#include "rw/audio/core/system.h"
#include <excpt.h>

namespace rw
{
namespace audio
{
namespace core
{

static int UseMMX;

CMpegBase::CMpegBase()
{
	mUseMMX = UseMMX;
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
	unsigned int shortSize;
	unsigned int floatSize;
	if ( mUseMMX )
	{
		shortSize = numChannels * sizeof( PolySynthHistoryS );
		mpPolySynthHistoryS = ( PolySynthHistoryS * )System::GetInstance()->Alloc( shortSize, "PolySynthHistoryS", 16 );
		if ( !mpPolySynthHistoryS )
		{
			return -1;
		}
		MemSet( mpPolySynthHistoryS, 0, shortSize );
	}
	else
	{
		floatSize = numChannels * sizeof( PolySynthHistoryF );
		mpPolySynthHistoryF = ( PolySynthHistoryF * )System::GetInstance()->Alloc( floatSize, "PolySynthHistoryF", 16 );
		if ( !mpPolySynthHistoryF )
		{
			return -1;
		}
		MemSet( mpPolySynthHistoryF, 0, floatSize );
	}
	return 0;
}

void CMpegBase::FreeSynth()
{
	if ( mpPolySynthHistoryF )
	{
		System::GetInstance()->Free( mpPolySynthHistoryF );
	}
}

static bool IsMMXProcessor()
{
	bool retval = true;
	unsigned int RegEDX = 0;
	__try
	{
		__asm
		{
			mov		eax, 1
			xor		edx, edx
			xor		ecx, ecx
			xor		ebx, ebx
			cpuid
			mov		RegEDX, edx
		}
	}
	__except ( EXCEPTION_EXECUTE_HANDLER )
	{
		retval = false;
	}
	if ( !retval )
	{
		return false;
	}
	if ( RegEDX & 0x800000 )
	{
		__try
		{
			__asm emms
		}
		__except ( EXCEPTION_EXECUTE_HANDLER )
		{
			retval = false;
		}
	}
	else
	{
		return false;
	}
	return retval;
}

class CMpegBase_DecodeMethod
{
public:
	CMpegBase_DecodeMethod()
	{
		UseMMX = IsMMXProcessor();
	}
};

static CMpegBase_DecodeMethod dummy;

}
}
}
