#include "rw/audio/core/private/helper_lbmpeg_ealayer3.h"
#include "rw/audio/core/private/pbase.h"
#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

short HELPER_CMpegBase::GetBitsSafely( int numBits )
{
	if ( numBits == 0 )
	{
		return 0;
	}
	else
	{
		return ( short )GetBits( numBits );
	}
}

unsigned int HELPER_CMpegBase::GetBitPos()
{
	return ( mBufPtr - mBufPtrBase ) * 8 - mShiftRegBits;
}

void HELPER_CMpegBase::RewindBits( int numBits )
{
	mShiftRegBits += numBits;
	mBufPtr -= ( unsigned int )mShiftRegBits >> 3;
	mShiftRegBits &= 7;
	if ( mShiftRegBits )
	{
		mShiftReg = mBufPtr[-1] << ( 32 - mShiftRegBits );
	}
}

HELPER_CEALayer3::HELPER_CEALayer3()
{
	mpDecodedFrame = 0;
}

HELPER_CEALayer3::~HELPER_CEALayer3()
{
	if ( mpDecodedFrame )
	{
		System::GetInstance()->Free( mpDecodedFrame );
	}
}

bool HELPER_CEALayer3::GetSideInfo( unsigned int gr )
{
	int ch;
	if ( !mLSF )
	{
		if ( gr == 1 )
		{
			LoadBitRegister();
			for ( ch = 0; ch < mChannels; ++ch )
			{
				unsigned char *scfsi = mpTemp->sideInfo.ch[ch].scfsi;
				scfsi[0] = mShiftReg >> 31;
				scfsi[1] = ( mShiftReg >> 30 ) & 1;
				scfsi[2] = ( mShiftReg >> 29 ) & 1;
				scfsi[3] = ( mShiftReg >> 28 ) & 1;
				mShiftReg <<= 4;
				mShiftRegBits -= 4;
			}
		}
		for ( ch = 0; ch < mChannels; ++ch )
		{
			HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
			gi->part2And3Length = ( unsigned short )GetBits( 12 );
			LoadBitRegister();
			gi->bigValues = mShiftReg >> 23;
			gi->globalGain = ( mShiftReg >> 15 ) & 255;
			gi->scaleFacCompress = ( unsigned char )( ( mShiftReg >> 11 ) & 15 );
			gi->windowSwitchingFlag = ( mShiftReg >> 10 ) & 1;
			mShiftReg <<= 22;
			mShiftRegBits -= 22;
			LoadBitRegister();
			if ( gi->windowSwitchingFlag )
			{
				gi->blockType = mShiftReg >> 30;
				gi->mixedBlockFlag = ( mShiftReg >> 29 ) & 1;
				gi->tableSelect[0] = ( mShiftReg >> 24 ) & 31;
				gi->tableSelect[1] = ( mShiftReg >> 19 ) & 31;
				gi->subBlockGain[0] = ( mShiftReg >> 16 ) & 7;
				gi->subBlockGain[1] = ( mShiftReg >> 13 ) & 7;
				gi->subBlockGain[2] = ( mShiftReg >> 10 ) & 7;
				if ( !gi->blockType )
				{
					return false;
				}
				else if ( gi->blockType == 2 && !gi->mixedBlockFlag )
				{
					gi->region0Count = 8;
				}
				else
				{
					gi->region0Count = 7;
				}
				gi->region1Count = 20 - gi->region0Count;
			}
			else
			{
				gi->tableSelect[0] = mShiftReg >> 27;
				gi->tableSelect[1] = ( mShiftReg >> 22 ) & 31;
				gi->tableSelect[2] = ( mShiftReg >> 17 ) & 31;
				gi->region0Count = ( mShiftReg >> 13 ) & 15;
				gi->region1Count = ( mShiftReg >> 10 ) & 7;
				gi->blockType = 0;
			}
			gi->preFlag = ( mShiftReg >> 9 ) & 1;
			gi->scaleFacScale = ( mShiftReg >> 8 ) & 1;
			gi->count1TableSelect = ( mShiftReg >> 7 ) & 1;
			mShiftReg <<= 25;
			mShiftRegBits -= 25;
		}
	}
	else
	{
		for ( ch = 0; ch < mChannels; ++ch )
		{
			HELPER_GranuleInfo *gi = &mGranuleInfo[ch][0];
			gi->part2And3Length = ( unsigned short )GetBits( 12 );
			gi->bigValues = ( unsigned short )GetBits( 9 );
			gi->globalGain = ( unsigned char )GetBits( 8 );
			gi->scaleFacCompress = ( unsigned short )GetBits( 9 );
			gi->windowSwitchingFlag = ( unsigned char )GetBits( 1 );
			if ( gi->windowSwitchingFlag )
			{
				gi->blockType = ( unsigned char )GetBits( 2 );
				gi->mixedBlockFlag = ( unsigned char )GetBits( 1 );
				gi->tableSelect[0] = ( unsigned char )GetBits( 5 );
				gi->tableSelect[1] = ( unsigned char )GetBits( 5 );
				gi->subBlockGain[0] = ( unsigned char )GetBits( 3 );
				gi->subBlockGain[1] = ( unsigned char )GetBits( 3 );
				gi->subBlockGain[2] = ( unsigned char )GetBits( 3 );
				if ( !gi->blockType )
				{
					return false;
				}
				else if ( gi->blockType == 2 && !gi->mixedBlockFlag )
				{
					// SDK bug: the short block leaves region1Count unchanged.
					gi->region0Count = 8;
				}
				else
				{
					gi->region0Count = 7;
					gi->region1Count = 20 - gi->region0Count;
				}
			}
			else
			{
				gi->tableSelect[0] = ( unsigned char )GetBits( 5 );
				gi->tableSelect[1] = ( unsigned char )GetBits( 5 );
				gi->tableSelect[2] = ( unsigned char )GetBits( 5 );
				gi->region0Count = ( unsigned char )GetBits( 4 );
				gi->region1Count = ( unsigned char )GetBits( 3 );
				gi->blockType = 0;
			}
			gi->scaleFacScale = GetBits( 1 );
			gi->count1TableSelect = ( unsigned char )GetBits( 1 );
		}
	}
	return true;
}

void HELPER_CEALayer3::GetScaleFactors( int ch, int gr )
{
	HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
	int slen0 = slen[0][gi->scaleFacCompress];
	int slen1 = slen[1][gi->scaleFacCompress];
	HELPER_Layer3ScaleFactors *scaleFac = &mScaleFactors[ch];
	int sfb, window;

	if ( gi->windowSwitchingFlag && gi->blockType == 2 )
	{
		if ( gi->mixedBlockFlag )
		{
			for ( sfb = 0; sfb < 8; ++sfb )
			{
				scaleFac->longBlock[sfb] = GetBitsSafely( slen0 );
			}
			for ( sfb = 3; sfb < 6; ++sfb )
			{
				for ( window = 0; window < 3; ++window )
				{
					scaleFac->shortBlock[window][sfb] = GetBitsSafely( slen0 );
				}
			}
			for ( sfb = 6; sfb < 12; ++sfb )
			{
				for ( window = 0; window < 3; ++window )
				{
					scaleFac->shortBlock[window][sfb] = GetBitsSafely( slen1 );
				}
			}
			scaleFac->shortBlock[0][12] = 0;
			scaleFac->shortBlock[1][12] = 0;
			scaleFac->shortBlock[2][12] = 0;
		}
		else
		{
			scaleFac->shortBlock[0][0] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[1][0] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[2][0] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[0][1] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[1][1] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[2][1] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[0][2] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[1][2] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[2][2] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[0][3] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[1][3] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[2][3] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[0][4] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[1][4] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[2][4] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[0][5] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[1][5] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[2][5] = GetBitsSafely( slen0 );
			scaleFac->shortBlock[0][6] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[1][6] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[2][6] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[0][7] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[1][7] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[2][7] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[0][8] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[1][8] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[2][8] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[0][9] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[1][9] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[2][9] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[0][10] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[1][10] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[2][10] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[0][11] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[1][11] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[2][11] = GetBitsSafely( slen1 );
			scaleFac->shortBlock[0][12] = 0;
			scaleFac->shortBlock[1][12] = 0;
			scaleFac->shortBlock[2][12] = 0;
		}
	}
	else
	{
		unsigned char *scfsi = mpTemp->sideInfo.ch[ch].scfsi;
		if ( !scfsi[0] || !gr )
		{
			scaleFac->longBlock[0] = GetBitsSafely( slen0 );
			scaleFac->longBlock[1] = GetBitsSafely( slen0 );
			scaleFac->longBlock[2] = GetBitsSafely( slen0 );
			scaleFac->longBlock[3] = GetBitsSafely( slen0 );
			scaleFac->longBlock[4] = GetBitsSafely( slen0 );
			scaleFac->longBlock[5] = GetBitsSafely( slen0 );
		}
		if ( !scfsi[1] || !gr )
		{
			scaleFac->longBlock[6] = GetBitsSafely( slen0 );
			scaleFac->longBlock[7] = GetBitsSafely( slen0 );
			scaleFac->longBlock[8] = GetBitsSafely( slen0 );
			scaleFac->longBlock[9] = GetBitsSafely( slen0 );
			scaleFac->longBlock[10] = GetBitsSafely( slen0 );
		}
		if ( !scfsi[2] || !gr )
		{
			scaleFac->longBlock[11] = GetBitsSafely( slen1 );
			scaleFac->longBlock[12] = GetBitsSafely( slen1 );
			scaleFac->longBlock[13] = GetBitsSafely( slen1 );
			scaleFac->longBlock[14] = GetBitsSafely( slen1 );
			scaleFac->longBlock[15] = GetBitsSafely( slen1 );
		}
		if ( !scfsi[3] || !gr )
		{
			scaleFac->longBlock[16] = GetBitsSafely( slen1 );
			scaleFac->longBlock[17] = GetBitsSafely( slen1 );
			scaleFac->longBlock[18] = GetBitsSafely( slen1 );
			scaleFac->longBlock[19] = GetBitsSafely( slen1 );
			scaleFac->longBlock[20] = GetBitsSafely( slen1 );
		}
		scaleFac->longBlock[21] = 0;
		scaleFac->longBlock[22] = 0;
	}
}

void HELPER_CEALayer3::GetLsfScaleData( int ch, int gr, unsigned char scaleData[] )
{
	unsigned int new_slen[4] = { 0 };
	int mode_ext = mModeExt;
	int blockNumber = 0;
	HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
	unsigned int scalefac_comp = gi->scaleFacCompress;
	unsigned int intensity;
	int blockType;
	int pos;

	if ( gi->blockType == 2 )
	{
		if ( gi->mixedBlockFlag == 0 )
		{
			blockType = 1;
		}
		else if ( gi->mixedBlockFlag == 1 )
		{
			blockType = 2;
		}
		else
		{
			blockType = 0;
		}
	}
	else
	{
		blockType = 0;
	}

	if ( ( mode_ext != 1 && mode_ext != 3 ) || ch != 1 )
	{
		if ( scalefac_comp < 400 )
		{
			new_slen[0] = ( scalefac_comp >> 4 ) / 5;
			new_slen[1] = ( scalefac_comp >> 4 ) % 5;
			new_slen[2] = ( scalefac_comp & 15 ) >> 2;
			new_slen[3] = scalefac_comp & 3;
			gi->preFlag = 0;
			blockNumber = 0;
		}
		else if ( scalefac_comp < 500 )
		{
			new_slen[0] = ( ( scalefac_comp - 400 ) >> 2 ) / 5;
			new_slen[1] = ( ( scalefac_comp - 400 ) >> 2 ) % 5;
			new_slen[2] = ( scalefac_comp - 400 ) & 3;
			new_slen[3] = 0;
			gi->preFlag = 0;
			blockNumber = 1;
		}
		else if ( scalefac_comp < 512 )
		{
			new_slen[0] = ( scalefac_comp - 500 ) / 3;
			new_slen[1] = ( scalefac_comp - 500 ) % 3;
			new_slen[2] = 0;
			new_slen[3] = 0;
			gi->preFlag = 1;
			blockNumber = 2;
		}
	}

	if ( ( mode_ext == 1 || mode_ext == 3 ) && ch == 1 )
	{
		intensity = scalefac_comp >> 1;
		if ( intensity < 180 )
		{
			new_slen[0] = intensity / 36;
			new_slen[1] = ( intensity % 36 ) / 6;
			new_slen[2] = ( intensity % 36 ) % 6;
			new_slen[3] = 0;
			gi->preFlag = 0;
			blockNumber = 3;
		}
		else if ( intensity < 244 )
		{
			new_slen[0] = ( ( intensity - 180 ) & 63 ) >> 4;
			new_slen[1] = ( ( intensity - 180 ) & 15 ) >> 2;
			new_slen[2] = ( intensity - 180 ) & 3;
			new_slen[3] = 0;
			gi->preFlag = 0;
			blockNumber = 4;
		}
		else if ( intensity < 255 )
		{
			new_slen[0] = ( intensity - 244 ) / 3;
			new_slen[1] = ( intensity - 244 ) % 3;
			new_slen[2] = 0;
			new_slen[3] = 0;
			gi->preFlag = 0;
			blockNumber = 5;
		}
	}

	for ( unsigned int i = 0; i < 45; ++i )
	{
		scaleData[i] = 0;
	}
	pos = 0;
	for ( unsigned int j = 0; j < 4; ++j )
	{
		for ( unsigned int k = 0; k < sNumSfbBlock[blockNumber][blockType][j]; ++k )
		{
			scaleData[pos++] = ( unsigned char )GetBitsSafely( new_slen[j] );
		}
	}
}

void HELPER_CEALayer3::GetLsfScaleFactors( int ch, int gr )
{
	unsigned char scalefacBuffer[54];
	unsigned int sfb, win;
	int pos = 0;
	HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
	HELPER_Layer3ScaleFactors *sf = &mScaleFactors[ch];
	GetLsfScaleData( ch, gr, scalefacBuffer );
	if ( gi->windowSwitchingFlag && gi->blockType == 2 )
	{
		if ( gi->mixedBlockFlag )
		{
			for ( sfb = 0; sfb < 8; ++sfb )
			{
				sf->longBlock[sfb] = scalefacBuffer[pos++];
			}
			for ( sfb = 3; sfb < 12; ++sfb )
			{
				for ( win = 0; win < 3; ++win )
				{
					sf->shortBlock[win][sfb] = scalefacBuffer[pos++];
				}
			}
			for ( win = 0; win < 3; ++win )
			{
				sf->shortBlock[win][12] = 0;
			}
		}
		else
		{
			for ( sfb = 0; sfb < 12; ++sfb )
			{
				for ( win = 0; win < 3; ++win )
				{
					sf->shortBlock[win][sfb] = scalefacBuffer[pos++];
				}
			}
			sf->shortBlock[0][12] = 0;
			sf->shortBlock[1][12] = 0;
			sf->shortBlock[2][12] = 0;
		}
	}
	else
	{
		for ( sfb = 0; sfb < 21; ++sfb )
		{
			sf->longBlock[sfb] = scalefacBuffer[pos++];
		}
		sf->longBlock[21] = 0;
		sf->longBlock[22] = 0;
	}
}

void HELPER_CEALayer3::DecodeHuffman( int ch, int gr, float xr[], int part2Start )
{
	HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
	int end = part2Start + gi->part2And3Length;
	int count = 0;
	const int batchSize = 32;
	__declspec( align( 16 ) ) short indices[batchSize];
	__declspec( align( 16 ) ) short values[batchSize];
	__declspec( align( 16 ) ) float powers[batchSize];

	int region1Start, region2Start;
	if ( gi->windowSwitchingFlag && gi->blockType == 2 )
	{
		region1Start = 36;
		region2Start = SAMPLES_PER_GRANULE;
	}
	else
	{
		region1Start = sfBandIndex[sfreq].l[gi->region0Count + 1];
		region2Start = sfBandIndex[sfreq].l[gi->region0Count + gi->region1Count + 2];
	}

	short index = 0;
	int bigValues = gi->bigValues * 2;
	float gain = sTwoToNegativeQuarterPower[( gi->globalGain - 255 ) * -1];
	float negativeGain = -gain;
	int bitPos;

	for ( int i = 0; i < bigValues; i += 2 )
	{
		int table;
		if ( i < region1Start )
		{
			table = gi->tableSelect[0];
		}
		else if ( i < region2Start )
		{
			table = gi->tableSelect[1];
		}
		else
		{
			table = gi->tableSelect[2];
		}
		const HELPER_HuffTable *pTable = &sHuffTables[table];
		int linbits = sHuffTableLinearBits[table];
		if ( pTable->pEntries )
		{
			bitPos = GetBitPos();
			while ( mShiftRegBits < 24 && bitPos + mShiftRegBits < end )
			{
				mShiftReg |= *mBufPtr << ( 24 - mShiftRegBits );
				++mBufPtr;
				mShiftRegBits += 8;
			}
			const short *p = pTable->pEntries;
			int y;
			while ( ( y = *p++ ) < 0 )
			{
				if ( ( int )mShiftReg < 0 )
				{
					p -= y;
				}
				--mShiftRegBits;
				mShiftReg <<= 1;
			}
			int x = y >> 4;
			y &= 15;
			if ( x == 15 && linbits )
			{
				x += GetBits( linbits );
			}
			if ( x )
			{
				if ( ( int )mShiftReg < 0 )
				{
					xr[index] = negativeGain;
				}
				else
				{
					xr[index] = gain;
				}
				if ( x < 32 )
				{
					xr[index] *= sToPowerOf4over3Coefficients0To31[x];
				}
				else
				{
					indices[count] = index;
					values[count++] = ( short )x;
					if ( count >= batchSize )
					{
						SToPowerOf4over3( count, values, powers );
						for ( int j = 0; j < count; ++j )
						{
							xr[indices[j]] *= powers[j];
						}
						count = 0;
					}
				}
				--mShiftRegBits;
				mShiftReg <<= 1;
			}
			else
			{
				xr[index] = 0.0f;
			}
			if ( y == 15 && linbits )
			{
				y += GetBits( linbits );
			}
			if ( y )
			{
				if ( ( int )mShiftReg < 0 )
				{
					xr[index + 1] = negativeGain;
				}
				else
				{
					xr[index + 1] = gain;
				}
				if ( y < 32 )
				{
					xr[index + 1] *= sToPowerOf4over3Coefficients0To31[y];
				}
				else
				{
					indices[count] = index + 1;
					values[count++] = ( short )y;
					if ( count >= batchSize )
					{
						SToPowerOf4over3( count, values, powers );
						for ( int j = 0; j < count; ++j )
						{
							xr[indices[j]] *= powers[j];
						}
						count = 0;
					}
				}
				--mShiftRegBits;
				mShiftReg <<= 1;
			}
			else
			{
				xr[index + 1] = 0.0f;
			}
		}
		else
		{
			xr[index] = 0.0f;
			xr[index + 1] = 0.0f;
		}
		index += 2;
	}

	SToPowerOf4over3( count, values, powers );
	for ( int j = 0; j < count; ++j )
	{
		xr[indices[j]] *= powers[j];
	}

	const HELPER_HuffCountTable *pCountTable = &sHuffCountTables[gi->count1TableSelect];
	bitPos = GetBitPos();
	while ( bitPos < end && index < SAMPLES_PER_GRANULE )
	{
		while ( mShiftRegBits < 24 && bitPos + mShiftRegBits < end )
		{
			mShiftReg |= *mBufPtr << ( 24 - mShiftRegBits );
			++mBufPtr;
			mShiftRegBits += 8;
		}
		const HELPER_HuffEntry *entry = &pCountTable->pEntries[mShiftReg >> pCountTable->maxCodeShifter];
		mShiftRegBits -= entry->length;
		mShiftReg <<= entry->length;
		if ( entry->value & 8 )
		{
			if ( ( int )mShiftReg < 0 )
			{
				xr[index] = negativeGain;
			}
			else
			{
				xr[index] = gain;
			}
			mShiftReg <<= 1;
			--mShiftRegBits;
		}
		else
		{
			xr[index] = 0.0f;
		}
		if ( entry->value & 4 )
		{
			if ( ( int )mShiftReg < 0 )
			{
				xr[index + 1] = negativeGain;
			}
			else
			{
				xr[index + 1] = gain;
			}
			mShiftReg <<= 1;
			--mShiftRegBits;
		}
		else
		{
			xr[index + 1] = 0.0f;
		}
		if ( entry->value & 2 )
		{
			if ( ( int )mShiftReg < 0 )
			{
				xr[index + 2] = negativeGain;
			}
			else
			{
				xr[index + 2] = gain;
			}
			mShiftReg <<= 1;
			--mShiftRegBits;
		}
		else
		{
			xr[index + 2] = 0.0f;
		}
		if ( entry->value & 1 )
		{
			if ( ( int )mShiftReg < 0 )
			{
				xr[index + 3] = negativeGain;
			}
			else
			{
				xr[index + 3] = gain;
			}
			mShiftReg <<= 1;
			--mShiftRegBits;
		}
		else
		{
			xr[index + 3] = 0.0f;
		}
		index += 4;
		bitPos = GetBitPos();
	}

	if ( bitPos > end )
	{
		RewindBits( bitPos - end );
		index -= 4;
	}
	bitPos = GetBitPos();
	if ( bitPos < end )
	{
		GetBits( end - bitPos );
	}
	if ( index < SAMPLES_PER_GRANULE )
	{
		MemSet( &xr[index], 0, ( SAMPLES_PER_GRANULE - index ) * sizeof( float ) );
	}
}

int HELPER_CEALayer3::ProcessHeader( unsigned int header )
{
	int version = ( header >> 6 ) & 3;
	int sampleRateIndex = ( header >> 4 ) & 3;
	mMode = ( header >> 2 ) & 3;
	mModeExt = header & 3;
	mVersion = version & 1;
	mLayer = 3;
	mLSF = version == 3 ? 0 : 1;
	mMPEG25 = version == 0 ? 1 : 0;
	if ( mMPEG25 )
	{
		mSampFreqIdx = sampleRateIndex + 6;
	}
	else
	{
		mSampFreqIdx = sampleRateIndex + 3 * mLSF;
		sfreq = sampleRateIndex + ( mLSF ? 0 : 3 );
	}
	mChannels = mMode == 3 ? 1 : 2;
	mSampFreq = sSampleRateTable[mSampFreqIdx];
	Real_mSampFreq = mSampFreq;
	return 0;
}

int HELPER_CEALayer3::Open( void *pData, int size )
{
	if ( mOpened )
	{
		Close();
	}
	mOpened = 1;
	mBufPtr = ( unsigned char * )pData;
	mBufPtrBase = mBufPtr;
	if ( ProcessHeader( *mBufPtr ) == -1 )
	{
		return -1;
	}
	if ( OpenSynth() < 0 )
	{
		return -1;
	}
	if ( !mpDecodedFrame )
	{
		mFrameSamples = SAMPLES_PER_GRANULE;
		mpDecodedFrame = ( float * )System::GetInstance()->Alloc( mFrameSamples * sizeof( float ) * mChannels, "EaLayer3DecodedFrame", 16 );
		if ( !mpDecodedFrame )
		{
			return -1;
		}
	}
	mBandOffset[0] = 1;
	mBandOffset[1] = 1;
	Reset();
	return 0;
}

int HELPER_CEALayer3::DecodeMono( float *pSamples )
{
	struct HELPER_TempMemory
	{
		int temp2304Bytes[2][576];
	};
	HELPER_TempMemory scratchMemory;
	HELPER_Layer3Temp info;
	float *xr, *ro;
	int sb;

	HELPER_TempMemory *pTempData = &scratchMemory;
	mpTemp = &info;
	xr = ( float * )pTempData->temp2304Bytes[0];
	ro = ( float * )pTempData->temp2304Bytes[1];
	unsigned int gr = GetBits( 1 );
	GetSideInfo( gr );
	int part2_start = GetBitPos();
	if ( mVersion == 1 )
	{
		GetScaleFactors( 0, gr );
	}
	else
	{
		GetLsfScaleFactors( 0, gr );
	}
	DecodeHuffman( 0, gr, xr, part2_start );
	Dequantize( 0, gr, xr );
	HELPER_GranuleInfo *gi = &mGranuleInfo[0][gr];
	if ( gi->windowSwitchingFlag && gi->blockType == 2 )
	{
		Reorder( 0, gr, xr, ro );
		float *swap = xr;
		xr = ro;
		ro = swap;
	}
	AntiAlias( 0, gr, xr );
	HELPER_ReorderForVectoring( xr, ( float ( * )[18][4] )ro );
	Hybrid( 0, gr, ( float ( * )[18][4] )ro );
	HELPER_FrequencyInversionX4( ( float ( * )[18][4] )ro );
	if ( !HELPER_MPEGuse_MMX )
	{
		HELPER_ReorderForFPolySynth( ( float ( * )[18][4] )ro, ( float ( * )[32] )xr );
		float ( *samples )[32] = ( float ( * )[32] )xr;
		for ( sb = 0; sb < 18; ++sb )
		{
			PolySynth( 0, pSamples, samples[sb] );
			pSamples += 32;
		}
	}
	else
	{
		HELPER_ReorderForS16PolySynth( ( float ( * )[18][4] )ro, ( short ( * )[32] )xr );
		short ( *samples )[32] = ( short ( * )[32] )xr;
		for ( sb = 0; sb < 18; ++sb )
		{
			PolySynthMMX( 0, pSamples, samples[sb] );
			pSamples += 32;
		}
		__asm emms
	}

	{
		int bits;
		if ( ( bits = GetBitPos() & 7 ) != 0 )
		{
			GetBits( 8 - bits );
		}
	}
	cFrameSize = GetBitPos() >> 3;
	return 0;
}

int HELPER_CEALayer3::DecodeStereo( float *pSamples )
{
	struct HELPER_TempMemory
	{
		int temp2304Bytes[3][576];
	};
	__declspec( align( 16 ) ) HELPER_TempMemory memory;
	HELPER_Layer3Temp layer3Temp;
	float *xr[3];
	int sb;
	unsigned int ch;

	HELPER_TempMemory *pTempData = &memory;
	mpTemp = &layer3Temp;
	xr[0] = ( float * )pTempData->temp2304Bytes[0];
	xr[1] = ( float * )pTempData->temp2304Bytes[1];
	xr[2] = ( float * )pTempData->temp2304Bytes[2];
	unsigned int gr = GetBits( 1 );
	GetSideInfo( gr );
	for ( ch = 0; ch < mChannels; ++ch )
	{
		int part2_start = GetBitPos();
		if ( mVersion == 1 )
		{
			GetScaleFactors( ch, gr );
		}
		else
		{
			GetLsfScaleFactors( ch, gr );
		}
		DecodeHuffman( ch, gr, xr[ch], part2_start );
		Dequantize( ch, gr, xr[ch] );
	}
	Stereo( gr, ( float ( * )[32][18] )xr[0] );
	for ( ch = 0; ch < mChannels; ++ch )
	{
		HELPER_GranuleInfo *gi = &mGranuleInfo[ch][gr];
		if ( gi->windowSwitchingFlag && gi->blockType == 2 )
		{
			Reorder( ch, gr, xr[ch], xr[2] );
		}
		else
		{
			float *swap = xr[ch];
			xr[ch] = xr[2];
			xr[2] = swap;
		}
		AntiAlias( ch, gr, xr[2] );
		HELPER_ReorderForVectoring( xr[2], ( float ( * )[18][4] )xr[ch] );
		Hybrid( ch, gr, ( float ( * )[18][4] )xr[ch] );
		HELPER_FrequencyInversionX4( ( float ( * )[18][4] )xr[ch] );
		if ( !HELPER_MPEGuse_MMX )
		{
			HELPER_ReorderForFPolySynth( ( float ( * )[18][4] )xr[ch], ( float ( * )[32] )xr[2] );
			float ( *samples )[32] = ( float ( * )[32] )xr[2];
			for ( sb = 0; sb < 18; ++sb )
			{
				PolySynth( ch, pSamples, samples[sb] );
				pSamples += 32;
			}
		}
		else
		{
			HELPER_ReorderForS16PolySynth( ( float ( * )[18][4] )xr[ch], ( short ( * )[32] )xr[2] );
			short ( *samples )[32] = ( short ( * )[32] )xr[2];
			for ( sb = 0; sb < 18; ++sb )
			{
				PolySynthMMX( ch, pSamples, samples[sb] );
				pSamples += 32;
			}
			__asm emms
		}
	}

	{
		int bits;
		if ( ( bits = GetBitPos() & 7 ) != 0 )
		{
			GetBits( 8 - bits );
		}
	}
	cFrameSize = GetBitPos() >> 3;
	return 0;
}

int HELPER_CEALayer3::Decode()
{
	mBufPtrBase = mBufPtr;
	ProcessHeader( GetBits( 8 ) );
	int result;
	if ( mChannels == 1 )
	{
		result = DecodeMono( mpDecodedFrame );
	}
	else
	{
		result = DecodeStereo( mpDecodedFrame );
	}
	return result;
}

}
}
}
