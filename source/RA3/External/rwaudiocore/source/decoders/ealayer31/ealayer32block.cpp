#include "ealayer32block.h"
#include <endian.h>
#include <string.h>

namespace rw
{
namespace audio
{
namespace core
{

int EaLayer32Block::GetUsableSamples()
{
	int samples = MAX_BLOCK_SIZE_SAMPLES;
	switch ( mBlockOffsetMode )
	{
	case BLOCKOFFSETMODE_IGNORE:
		samples -= mOffsetSamples;
	case BLOCKOFFSETMODE_PRESERVE:
		if ( !mGranuleOffset )
		{
			samples = mPcmSamples;
		}
		break;
	case BLOCKOFFSETMODE_MUTE:
		if ( !mGranuleOffset )
		{
			samples = mPcmSamples * 2;
		}
		break;
	}
	return samples;
}

int EaLayer32Block::Read( void *pData )
{
	unsigned char *pHeader = ( unsigned char * )pData;
	short header;
	ENDIAN::FromBig( header, ( short * )pHeader );
	mNumChannels = ( ( header >> 14 ) & 1 ) + 1;
	int blockSize = header & 0xfff;
	if ( header & 0x8000 )
	{
		int extra;
		ENDIAN::FromBig( extra, ( int * )( pHeader + HEADER_PEEK_BLOCK_SIZE_BYTES ) );
		mBlockOffsetMode = ( BlockOffsetMode )( ( extra >> 30 ) & 3 );
		mOffsetSamples = ( extra >> 20 ) & 0x3ff;
		mPcmSamples = ( extra >> 10 ) & 0x3ff;
		mGranuleSize = extra & 0x3ff;
		mGranuleOffset = 0;
		if ( mGranuleSize > 0 )
		{
			mGranuleOffset = 6;
		}
		mPcmDataOffset = 6 + mGranuleSize;
	}
	else
	{
		mPcmDataOffset = 0;
		mPcmSamples = 0;
		mOffsetSamples = 0;
		mBlockOffsetMode = BLOCKOFFSETMODE_IGNORE;
		mGranuleSize = blockSize - HEADER_PEEK_BLOCK_SIZE_BYTES;
		mGranuleOffset = HEADER_PEEK_BLOCK_SIZE_BYTES;
	}
	return blockSize;
}

int EaLayer32Block::Write(void* pOutputBuffer, void* pGranule, int granuleSize, float* pPcmData0, float* pPcmData1, int pcmSamples, int numChannels, BlockOffsetMode blockOffsetMode, int offsetSamples, System* pSystem)
{
	int headerSize = 2;
	int headerFlag = 0;
	int channelFlag = ((numChannels - 1) & 1) << 14;

	if (pcmSamples != 0 || offsetSamples != 0)
	{
		headerSize = 6;
		headerFlag = 0x8000;
	}

	int pcmDataSize = pcmSamples * numChannels * static_cast<int>(sizeof(short));
	int blockSize = headerSize + granuleSize + pcmDataSize;
	unsigned char* pWrite = reinterpret_cast<unsigned char*>(pOutputBuffer);
	short headerField = static_cast<short>(headerFlag | channelFlag | blockSize);
	ENDIAN::FromBig(*reinterpret_cast<short*>(pWrite), headerField);
	pWrite += sizeof(headerField);

	if (headerFlag != 0)
	{
		int extHeader = (blockOffsetMode << 30) | (offsetSamples << 20) | (pcmSamples << 10) | granuleSize;
		ENDIAN::FromBig(*reinterpret_cast<int*>(pWrite), extHeader);
		pWrite += sizeof(extHeader);
	}

	if (0 < granuleSize)
	{
		memcpy(reinterpret_cast<void*>(pWrite), pGranule, static_cast<size_t>(granuleSize));
		pWrite += granuleSize;
	}

	for (int i = 0; i < pcmSamples; i++)
	{
		short value0 = static_cast<short>(pPcmData0[i]);
		short* pDst0 = reinterpret_cast<short*>(pWrite);
		ENDIAN::FromBig(*pDst0, value0);
		pWrite += sizeof(short);

		if (numChannels == 2)
		{
			short value1 = static_cast<short>(pPcmData1[i]);
			short* pDst1 = reinterpret_cast<short*>(pWrite);
			ENDIAN::FromBig(*pDst1, value1);
			pWrite += sizeof(short);
		}
	}

	return blockSize;
}

int EaLayer32Block::CalcSize(int granuleSize, int pcmSamples, int numChannels, int offsetSamples)
{
	int headerSize = 2;

	if (pcmSamples != 0 || offsetSamples != 0)
	{
		headerSize = 2 + 4;
	}

	int pcmDataSize = pcmSamples * numChannels * static_cast<int>(sizeof(short));
	int blockSize = headerSize + granuleSize + pcmDataSize;
	return blockSize;
}

}
}
}
