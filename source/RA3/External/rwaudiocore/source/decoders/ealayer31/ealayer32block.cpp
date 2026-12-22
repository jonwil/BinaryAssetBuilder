#include "ealayer32block.h"
#include <endian.h>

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

}
}
}
