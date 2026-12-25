#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class System;

enum BlockOffsetMode
{
	BLOCKOFFSETMODE_IGNORE = 0,
	BLOCKOFFSETMODE_PRESERVE,
	BLOCKOFFSETMODE_MUTE,
	BLOCKOFFSETMODE_MAX
};

class EaLayer32Block
{
public:
	static const int MAX_BLOCK_SIZE_SAMPLES = 576;
	static const int MAX_BLOCK_SIZE_BYTES = 3 * 1024;
	static const int HEADER_PEEK_BLOCK_SIZE_BYTES = 2;

	static int ReadBlockSize( void *pData )
	{
		unsigned char *pHeader = ( unsigned char * )pData;
		return ( ( pHeader[0] << 8 ) | pHeader[1] ) & 0xfff;
	}

	static int CalcSize(int granuleSize, int pcmSamples, int numChannels, int offsetSamples);
	static int Write(void* pOutputBuffer, void* pGranule, int granuleSize, float* pPcmData0, float* pPcmData1, int pcmSamples, int numChannels, BlockOffsetMode blockOffsetMode, int offsetSamples, System* pSystem);

	int Read( void *pData );
	int GetUsableSamples();

	int GetPcmSamples()
	{
		return mPcmSamples;
	}

	int GetPcmDataOffset()
	{
		return mPcmDataOffset;
	}

	int GetOffsetSamples()
	{
		return mOffsetSamples;
	}

	BlockOffsetMode GetBlockOffsetMode()
	{
		return mBlockOffsetMode;
	}

	int GetGranuleOffset()
	{
		return mGranuleOffset;
	}

private:
	System *mpSystem;
	int mGranuleOffset;
	int mGranuleSize;
	int mPcmDataOffset;
	int mPcmSamples;
	int mNumChannels;
	int mOffsetSamples;
	BlockOffsetMode mBlockOffsetMode;
};

}
}
}
