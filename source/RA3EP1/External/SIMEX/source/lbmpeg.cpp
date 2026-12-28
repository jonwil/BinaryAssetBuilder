#include <excpt.h>
#include <string.h>

#include "coda.h"

namespace SIMEX
{

int MPEGuse_MMX;

static const short tabsel_123[2][3][16] =
{
	{
		{ 0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, 0 },
		{ 0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 0 },
		{ 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0 }
	},
	{
		{ 0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256, 0 },
		{ 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0 },
		{ 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0 }
	}
};

const unsigned short CMpegBase::sSampleRateTable[] = { 44100, 48000, 32000, 22050, 24000, 16000, 11025, 12000, 8000 };

void CMpegBase::Seek( void *pData )
{
	mBufPtr = ( unsigned char * )pData;
	mBufPtrBase = mBufPtr;
	mBufPtrNext = mBufPtr;
	mShiftReg = 0;
	mShiftRegBits = 0;
}

CMpegBase::~CMpegBase()
{
	if ( mOpened )
	{
		Close();
	}
}

CMpegBase::CMpegBase()
{
	mOpened = 0;
	mHeader = 0;
}

void CMpegBase::OpenSynth()
{
	if ( MPEGuse_MMX )
	{
		mpPolySynthHistoryS = ( PolySynthHistoryS * )CODANew( mChannels * sizeof( PolySynthHistoryS ) );
		memset( mpPolySynthHistoryS, 0, mChannels * sizeof( PolySynthHistoryS ) );
	}
	else
	{
		mpPolySynthHistoryF = ( PolySynthHistoryF * )CODANew( mChannels * sizeof( PolySynthHistoryF ) );
		memset( mpPolySynthHistoryF, 0, mChannels * sizeof( PolySynthHistoryF ) );
	}
}

void CMpegBase::CloseSynth()
{
	CODADelete( mpPolySynthHistoryF );
}

int CMpegBase::ProcessHeader( unsigned int header )
{
	if ( ( header & 0xffe00000 ) != 0xffe00000 )
	{
		return -1;
	}

	mVersion = ( header >> 19 ) & 1;
	mLayer = 4 - ( ( header >> 17 ) & 3 );
	mErrorProt = ( header >> 16 ) & 1;
	mBitRateIdx = ( header >> 12 ) & 0xf;
	mPadding = ( header >> 9 ) & 1;
	mMode = ( header >> 6 ) & 3;
	mModeExt = ( header >> 4 ) & 3;
	mCopyright = ( header >> 3 ) & 1;
	mOriginal = ( header >> 2 ) & 1;

	if ( mLayer > 3 || ( ( header >> 10 ) & 3 ) == 3 || mBitRateIdx == 15 )
		return -1;
	if ( header & 0x100000 )
	{
		mLSF = mVersion ? 0 : 1;
		mMPEG25 = 0;
	}
	else
	{
		mLSF = 1;
		mMPEG25 = 1;
	}

	if ( mMPEG25 )
	{
		mSampFreqIdx = ( ( header >> 10 ) & 3 ) + 6;
	}
	else
	{
		mSampFreqIdx = ( ( header >> 10 ) & 3 ) + mLSF * 3;
		sfreq = ( ( header >> 10 ) & 3 ) + ( mLSF ? 0 : 3 );
	}

	mChannels = ( mMode != 3 ) + 1;
	mSampFreq = sSampleRateTable[mSampFreqIdx];
	Real_mSampFreq = mSampFreq;

	if ( !mBitRateIdx )
	{
		return -1;
	}

	mBitRate = tabsel_123[mLSF][mLayer - 1][mBitRateIdx];
	if ( mLayer == 1 )
	{
		cFrameSize = mBitRate * 12000 / Real_mSampFreq;
		cFrameSize = ( ( cFrameSize + mPadding ) << 2 ) - 4;
	}
	else
	{
		cFrameSize = mBitRate * 144000 / Real_mSampFreq;
		if ( mLayer == 3 && mLSF )
		{
			cFrameSize >>= 1;
		}
		if ( mPadding )
		{
			cFrameSize++;
		}
		cFrameSize -= 4;
	}
	return 0;
}

int CMpegBase::DecodeHeader()
{
	unsigned int header;

	mBufPtr = mBufPtrNext;
	mShiftReg = 0;
	mShiftRegBits = 0;
	if ( !mBufPtr )
	{
		header = mHeader;
	}
	else
	{
		header = ( mBufPtr[0] << 24 ) | ( mBufPtr[1] << 16 ) | ( mBufPtr[2] << 8 ) | mBufPtr[3];
	}
	if ( ProcessHeader( header ) == -1 )
	{
		return -1;
	}
	mBufPtr += 4;
	mBufPtrNext = mBufPtr + cFrameSize;
	return 0;
}

int CMpegBase::GetHeader()
{
	unsigned int header;

	if ( !mBufPtr )
	{
		header = mHeader;
	}
	else
	{
		header = ( mBufPtr[0] << 24 ) | ( mBufPtr[1] << 16 ) | ( mBufPtr[2] << 8 ) | mBufPtr[3];
	}
	if ( ProcessHeader( header ) == -1 )
	{
		return -1;
	}
	return 0;
}

int CMpegBase::OpenLayer()
{
	if ( mLayer == 1 )
		mFrameSize = 384 * sizeof( short ) * mChannels;
	else
	{
		mFrameSize = 1152 * sizeof( short ) * mChannels;
		if ( mLayer == 3 && mLSF )
			mFrameSize >>= 1;
	}
	mBandOffset[0] = 1;
	mBandOffset[1] = 1;
	return 0;
}

int CMpegBase::CloseLayer()
{
	return 0;
}

int CMpegBase::Open( void *pData, int size )
{
	if ( mOpened )
	{
		Close();
	}
	mOpened = 1;
	mBufPtr = ( unsigned char * )pData;
	mBufPtrBase = mBufPtr;
	if ( !mBufPtr )
	{
		return -1;
	}
	if ( GetHeader() )
	{
		return -1;
	}
	OpenSynth();
	OpenLayer();
	Reset();
	return 0;
}

void CMpegBase::Reset()
{
	mBufPtrNext = mBufPtr;
	mShiftReg = 0;
	mShiftRegBits = 0;
}

int CMpegBase::Close()
{
	if ( !mOpened )
	{
		return 0;
	}
	mHeader = 0;
	mOpened = 0;
	CloseLayer();
	CloseSynth();
	return 0;
}

static bool IsMMXProcessor()
{
	volatile bool retval = true;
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
		MPEGuse_MMX = IsMMXProcessor();
	}
};

static CMpegBase_DecodeMethod dummy;
}
