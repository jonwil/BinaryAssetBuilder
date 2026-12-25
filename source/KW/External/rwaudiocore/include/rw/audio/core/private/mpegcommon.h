#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class CMpegBase
{
public:
	CMpegBase();
	virtual ~CMpegBase();

	int ProcessHeader( unsigned int header );
	int Close();
	void Seek( void *pData );

	int Real_mSampFreq;
	int mSampFreq;
	int mBitRate;
	int cFrameSize;
	unsigned short mFrameSamples;
	unsigned char mLayer;
	unsigned char mOpened;
	unsigned char mChannels;
	unsigned int mHeader;

protected:
	void Reset();
	int DecodeHeader();
	int AllocateSynth( int numChannels );
	void FreeSynth();
	void ResetSynth();
	void PolySynth( int channel, float *pOut, float *pIn );
	void PolySynthMMX( int channel, float *pOut, short *pIn );

	unsigned char *mBufPtr;
	unsigned char *mBufPtrBase;
	unsigned char *mBufPtrNext;
	unsigned int mShiftReg;
	int mShiftRegBits;
	int mUseMMX;
	int mResetSynthRequired;

	static const unsigned short sSampleRateTable[];

	unsigned char mBandOffset[2];
	unsigned char mMPEG25;
	unsigned char mLSF;
	unsigned char sfreq;
	unsigned char max_gr;
	unsigned char mVersion;
	unsigned char mErrorProt;
	unsigned char mBitRateIdx;
	unsigned char mSampFreqIdx;
	unsigned char mPadding;
	unsigned char mMode;
	unsigned char mModeExt;
	unsigned char mCopyright;
	unsigned char mOriginal;

	static const unsigned char sNumSfbBlock[6][3][4];

	void LoadBitRegister()
	{
		while ( mShiftRegBits <= 24 )
		{
			mShiftReg |= *mBufPtr << ( 24 - mShiftRegBits );
			mBufPtr++;
			mShiftRegBits += 8;
		}
	}

	unsigned int GetBits( int numBits )
	{
		while ( mShiftRegBits < numBits )
		{
			mShiftReg |= *mBufPtr << ( 24 - mShiftRegBits );
			mBufPtr++;
			mShiftRegBits += 8;
		}
		unsigned int bits = mShiftReg >> ( 32 - numBits );
		mShiftReg <<= numBits;
		mShiftRegBits -= numBits;
		return bits;
	}

	int GetHeader();

	typedef float PolySynthHistoryF[2][288];
	typedef short PolySynthHistoryS[2][288];

	union
	{
		PolySynthHistoryF *mpPolySynthHistoryF;
		PolySynthHistoryS *mpPolySynthHistoryS;
	};
	union
	{
		PolySynthHistoryF *mpLoadedPolySynthHistoryF;
		PolySynthHistoryS *mpLoadedPolySynthHistoryS;
	};
};

}
}
}
