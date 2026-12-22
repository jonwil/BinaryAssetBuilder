#include "rw/audio/core/decoders/declayer3.h"
#include "rw/audio/core/scalesamples.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc Layer3Dec::sDecoderDesc = { GetSize, CreateInstanceEvent, ReleaseEvent, DecodeEvent, 0, 'MP30', LAYER3_BLOCKSAMPLES };

unsigned int Layer3Dec::GetSize( unsigned int numChannels, unsigned int *pAlignment )
{
	*pAlignment = 16;
	return sizeof( Layer3Dec );
}

Layer3Dec::Layer3Dec( int numChannels )
{
	int result = AllocateSynth( numChannels );
	result = AllocateHybrid( numChannels );
}

DecoderDesc *Layer3Dec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool Layer3Dec::CreateInstanceEvent( Decoder *pDecoder )
{
	Layer3Dec *pThis = ( Layer3Dec * )pDecoder;
	pThis->mRemainingSamples = 0;
	pThis->mpEncodedSample = 0;
	int numChannels = pThis->GetChannels();
	new ( pThis ) Layer3Dec( numChannels );
	return true;
}

void Layer3Dec::ReleaseEvent( Decoder *pDecoder )
{
	Layer3Dec *pThis = ( Layer3Dec * )pDecoder;
	pThis->~Layer3Dec();
}

int Layer3Dec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	Layer3Dec *pThis = ( Layer3Dec * )pDecoder;
	if ( pThis->mRemainingSamples <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->Reset();
		}
		pThis->mpEncodedSample = ( unsigned char * )pRequestDesc->pSrc;
		pThis->mRemainingSamples = pRequestDesc->numSamples;
		pThis->Open( pThis->mpEncodedSample, 0 );
	}
	else
	{
		pThis->Seek( pThis->mpEncodedSample );
	}

	if ( pThis->Decode( pThis->mFrameBuf ) < 0 )
	{
		return 0;
	}
	for ( unsigned int channel = 0; channel < pThis->GetChannels(); ++channel )
	{
		float *pSamples = pSampleBuffer->LockChannel( channel );
		MemCpy( pSamples, &pThis->mFrameBuf[channel * pThis->mFrameSamples], pThis->mFrameSamples * sizeof( float ) );
		ScaleSamples( pSamples, 1.0f / 32768.0f, pThis->mFrameSamples );
	}
	pThis->mpEncodedSample += pThis->cFrameSize + 4;
	pThis->mRemainingSamples -= pThis->mFrameSamples;
	return pThis->mFrameSamples;
}

void Bit_Reserve::reset()
{
	mInPtr = 0;
	mOutPtr = 0;
	mCached = 0;
}

unsigned int Bit_Reserve::hsstell() const
{
	return mOutPtr * 8 - mCached;
}

unsigned int Bit_Reserve::hgetbits( unsigned int numBits )
{
	unsigned int bits = 0;
	while ( numBits > 0 )
	{
		if ( !mCached )
		{
			mCacheData = mBuffer[mOutPtr++ & ( BUFFER_SIZE - 1 )] << 24;
			mCached = 8;
		}
		if ( numBits < mCached )
		{
			bits = ( bits << numBits ) | ( mCacheData >> ( 32 - numBits ) );
			mCacheData <<= numBits;
			mCached -= numBits;
			break;
		}
		else
		{
			bits = ( bits << mCached ) | ( mCacheData >> ( 32 - mCached ) );
			numBits -= mCached;
			mCached = 0;
		}
	}
	return bits;
}

unsigned int Bit_Reserve::hget1bit()
{
	if ( !mCached )
	{
		mCacheData = mBuffer[mOutPtr++ & ( BUFFER_SIZE - 1 )] << 24;
		mCached = 8;
	}
	unsigned int bit = mCacheData >> 31;
	mCacheData <<= 1;
	--mCached;
	return bit;
}

void Bit_Reserve::hputbuf( int value )
{
	mBuffer[mInPtr] = ( unsigned char )value;
	mInPtr = ( mInPtr + 1 ) & ( BUFFER_SIZE - 1 );
}

void Bit_Reserve::rewindNbits( int numBits )
{
	mCached += numBits;
	mOutPtr -= mCached >> 3;
	mCached &= 7;
	if ( mCached )
	{
		mCacheData = mBuffer[( mOutPtr - 1 ) & ( BUFFER_SIZE - 1 )] << ( 32 - mCached );
	}
}

void Bit_Reserve::rewindNbytes( int numBytes )
{
	mOutPtr -= numBytes;
	if ( mCached )
	{
		mCacheData = mBuffer[( mOutPtr - 1 ) & ( BUFFER_SIZE - 1 )] << ( 32 - mCached );
	}
}

int Layer3Dec::Open( void *pData, int size )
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
	ResetSynth();
	OpenLayer();
	Reset();
	return 0;
}

bool Layer3Dec::GetSideInfo()
{
	int ch, gr;
	if ( !mLSF )
	{
		mpTemp->sideInfo.mainDataBegin = GetBits( 9 );
		if ( mChannels == 1 )
		{
			GetBits( 5 );
		}
		else
		{
			GetBits( 3 );
		}
		for ( ch = 0; ch < mChannels; ++ch )
		{
			mpTemp->sideInfo.ch[ch].scfsi[0] = ( unsigned char )GetBits( 1 );
			mpTemp->sideInfo.ch[ch].scfsi[1] = ( unsigned char )GetBits( 1 );
			mpTemp->sideInfo.ch[ch].scfsi[2] = ( unsigned char )GetBits( 1 );
			mpTemp->sideInfo.ch[ch].scfsi[3] = ( unsigned char )GetBits( 1 );
		}

		for ( gr = 0; gr < 2; ++gr )
		{
			for ( ch = 0; ch < mChannels; ++ch )
			{
				GranuleInfo *gi = &mGranuleInfo[ch][gr];
				gi->part2And3Length = ( unsigned short )GetBits( 12 );
				gi->bigValues = ( unsigned short )GetBits( 9 );
				gi->globalGain = ( unsigned char )GetBits( 8 );
				gi->scaleFacCompress = ( unsigned short )GetBits( 4 );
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
					gi->tableSelect[0] = ( unsigned char )GetBits( 5 );
					gi->tableSelect[1] = ( unsigned char )GetBits( 5 );
					gi->tableSelect[2] = ( unsigned char )GetBits( 5 );
					gi->region0Count = ( unsigned char )GetBits( 4 );
					gi->region1Count = ( unsigned char )GetBits( 3 );
					gi->blockType = 0;
					gi->mixedBlockFlag = 0;
				}
				gi->preFlag = ( unsigned char )GetBits( 1 );
				gi->scaleFacScale = GetBits( 1 );
				gi->count1TableSelect = ( unsigned char )GetBits( 1 );
			}
		}
	}
	else
	{
		mpTemp->sideInfo.mainDataBegin = GetBits( 8 );
		if ( mChannels == 1 )
		{
			GetBits( 1 );
		}
		else
		{
			GetBits( 2 );
		}
		for ( ch = 0; ch < mChannels; ++ch )
		{
			GranuleInfo *gi = &mGranuleInfo[ch][0];
			int i;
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
				gi->mixedBlockFlag = 0;
			}
			gi->scaleFacScale = GetBits( 1 );
			gi->count1TableSelect = ( unsigned char )GetBits( 1 );
		}
	}
	return true;
}

void Layer3Dec::GetScaleFactors( unsigned int ch, unsigned int gr )
{
	GranuleInfo *gi = &mGranuleInfo[ch][gr];
	int scalefac_compress = gi->scaleFacCompress;
	unsigned int slen0 = slen[0][scalefac_compress];
	unsigned int slen1 = slen[1][scalefac_compress];
	Layer3ScaleFactors *scaleFac = &mScaleFactors[ch];
	int sfb, window;

	if ( gi->windowSwitchingFlag && gi->blockType == 2 )
	{
		if ( gi->mixedBlockFlag )
		{
			for ( sfb = 0; sfb < 8; ++sfb )
			{
				scaleFac->longBlock[sfb] = ( short )br.hgetbits( slen[0][gi->scaleFacCompress] );
			}
			for ( sfb = 3; sfb < 6; ++sfb )
			{
				for ( window = 0; window < 3; ++window )
				{
					scaleFac->shortBlock[window][sfb] = ( short )br.hgetbits( slen[0][gi->scaleFacCompress] );
				}
			}
			for ( sfb = 6; sfb < 12; ++sfb )
			{
				for ( window = 0; window < 3; ++window )
				{
					scaleFac->shortBlock[window][sfb] = ( short )br.hgetbits( slen[1][gi->scaleFacCompress] );
				}
			}
			sfb = 12;
			for ( window = 0; window < 3; ++window )
			{
				scaleFac->shortBlock[window][sfb] = 0;
			}
		}
		else
		{
			scaleFac->shortBlock[0][0] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[1][0] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[2][0] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[0][1] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[1][1] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[2][1] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[0][2] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[1][2] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[2][2] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[0][3] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[1][3] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[2][3] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[0][4] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[1][4] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[2][4] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[0][5] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[1][5] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[2][5] = ( short )br.hgetbits( slen0 );
			scaleFac->shortBlock[0][6] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[1][6] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[2][6] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[0][7] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[1][7] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[2][7] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[0][8] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[1][8] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[2][8] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[0][9] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[1][9] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[2][9] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[0][10] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[1][10] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[2][10] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[0][11] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[1][11] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[2][11] = ( short )br.hgetbits( slen1 );
			scaleFac->shortBlock[0][12] = 0;
			scaleFac->shortBlock[1][12] = 0;
			scaleFac->shortBlock[2][12] = 0;
		}
	}
	else
	{
		if ( !mpTemp->sideInfo.ch[ch].scfsi[0] || !gr )
		{
			scaleFac->longBlock[0] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[1] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[2] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[3] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[4] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[5] = ( short )br.hgetbits( slen0 );
		}
		if ( !mpTemp->sideInfo.ch[ch].scfsi[1] || !gr )
		{
			scaleFac->longBlock[6] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[7] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[8] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[9] = ( short )br.hgetbits( slen0 );
			scaleFac->longBlock[10] = ( short )br.hgetbits( slen0 );
		}
		if ( !mpTemp->sideInfo.ch[ch].scfsi[2] || !gr )
		{
			scaleFac->longBlock[11] = ( short )br.hgetbits( slen1 );
			scaleFac->longBlock[12] = ( short )br.hgetbits( slen1 );
			scaleFac->longBlock[13] = ( short )br.hgetbits( slen1 );
			scaleFac->longBlock[14] = ( short )br.hgetbits( slen1 );
			scaleFac->longBlock[15] = ( short )br.hgetbits( slen1 );
		}
		if ( !mpTemp->sideInfo.ch[ch].scfsi[3] || !gr )
		{
			scaleFac->longBlock[16] = ( short )br.hgetbits( slen1 );
			scaleFac->longBlock[17] = ( short )br.hgetbits( slen1 );
			scaleFac->longBlock[18] = ( short )br.hgetbits( slen1 );
			scaleFac->longBlock[19] = ( short )br.hgetbits( slen1 );
			scaleFac->longBlock[20] = ( short )br.hgetbits( slen1 );
		}
		scaleFac->longBlock[21] = 0;
		scaleFac->longBlock[22] = 0;
	}
}

void Layer3Dec::GetLsfScaleData( int ch, int gr, unsigned char scaleData[] )
{
	unsigned int new_slen[4] = { 0 };
	int mode_ext = mModeExt;
	int blockNumber = 0;
	GranuleInfo *gi = &mGranuleInfo[ch][gr];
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
			scaleData[pos++] = ( unsigned char )( new_slen[j] == 0 ? 0 : br.hgetbits( new_slen[j] ) );
		}
	}
}

void Layer3Dec::GetLsfScaleFactors( int ch, int gr )
{
	unsigned char scalefacBuffer[54];
	unsigned int sfb, win;
	int pos = 0;
	GranuleInfo *gi = &mGranuleInfo[ch][gr];
	Layer3ScaleFactors *sf = &mScaleFactors[ch];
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
			for ( win = 0; win < 3; ++win )
			{
				sf->shortBlock[win][12] = 0;
			}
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

void Layer3Dec::DecodeHuffman( int ch, int gr, float xr[], int part2Start )
{
	GranuleInfo *gi = &mGranuleInfo[ch][gr];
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
	float gain = gTwoToNegativeQuarterPower[( gi->globalGain - 255 ) * -1];
	float negativeGain = -gain;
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
		HuffTable *pTable = &mHuffTables[table];
		unsigned int linbits = sHuffTableLinearBits[table];
		if ( pTable->pEntries )
		{
			short *p = pTable->pEntries;
			int y;
			while ( ( y = *p++ ) < 0 )
			{
				if ( br.hget1bit() )
				{
					p -= y;
				}
			}
			int x = y >> 4;
			y &= 15;

			if ( x == 15 && linbits )
			{
				x += br.hgetbits( linbits );
			}
			if ( x )
			{
				if ( br.hget1bit() )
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
			}
			else
			{
				xr[index] = 0.0f;
			}

			if ( y == 15 && linbits )
			{
				y += br.hgetbits( linbits );
			}
			if ( y )
			{
				if ( br.hget1bit() )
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

	HuffCountTable *pCountTable = &sHuffCountTables[gi->count1TableSelect];
	int bitPos = br.hsstell();
	while ( bitPos < end && index < SAMPLES_PER_GRANULE )
	{
		const HuffEntry *entry = &pCountTable->pEntries[br.hgetbits( pCountTable->maxCodeBits )];
		br.rewindNbits( pCountTable->maxCodeBits - entry->length );
		if ( entry->value & 8 )
		{
			if ( br.hget1bit() )
			{
				xr[index] = negativeGain;
			}
			else
			{
				xr[index] = gain;
			}
		}
		else
		{
			xr[index] = 0.0f;
		}
		if ( entry->value & 4 )
		{
			if ( br.hget1bit() )
			{
				xr[index + 1] = negativeGain;
			}
			else
			{
				xr[index + 1] = gain;
			}
		}
		else
		{
			xr[index + 1] = 0.0f;
		}
		if ( entry->value & 2 )
		{
			if ( br.hget1bit() )
			{
				xr[index + 2] = negativeGain;
			}
			else
			{
				xr[index + 2] = gain;
			}
		}
		else
		{
			xr[index + 2] = 0.0f;
		}
		if ( entry->value & 1 )
		{
			if ( br.hget1bit() )
			{
				xr[index + 3] = negativeGain;
			}
			else
			{
				xr[index + 3] = gain;
			}
		}
		else
		{
			xr[index + 3] = 0.0f;
		}
		index += 4;
		bitPos = br.hsstell();
	}

	if ( bitPos > end )
	{
		br.rewindNbits( bitPos - end );
		index -= 4;
	}
	bitPos = br.hsstell();
	if ( bitPos < end )
	{
		br.hgetbits( end - bitPos );
	}
	if ( index < SAMPLES_PER_GRANULE )
	{
		MemSet( &xr[index], 0, ( SAMPLES_PER_GRANULE - index ) * sizeof( float ) );
	}
}

int Layer3Dec::Decode( float *pOutput )
{
	struct TempMemory
	{
		int temp2304Bytes[3][SAMPLES_PER_GRANULE];
	};
	__declspec( align( 16 ) ) TempMemory tempMemory;
	TempMemory *pMemory = &tempMemory;
	Layer3Temp temp;
	mpTemp = &temp;
	float *pcm[2];
	pcm[0] = pOutput;
	pcm[1] = pOutput + LAYER3_BLOCKSAMPLES;

	if ( DecodeHeader() )
	{
		return -1;
	}
	if ( !mErrorProt )
	{
		GetBits( 16 );
	}
	// SDK bug: decoding continues even if the side information is invalid.
	GetSideInfo();

	int slots;
	if ( !mLSF )
	{
		slots = cFrameSize - ( mMode == 3 ? 17 : 32 ) - ( mErrorProt ? 0 : 2 );
	}
	else
	{
		slots = cFrameSize - ( mMode == 3 ? 9 : 17 ) - ( mErrorProt ? 0 : 2 );
	}
	int i;
	for ( i = 0; i < slots; ++i )
	{
		br.hputbuf( GetBits( 8 ) );
	}

	int mainDataEnd = br.hsstell() >> 3;
	int bits = br.hsstell() & 7;
	if ( bits )
	{
		br.hgetbits( 8 - bits );
		++mainDataEnd;
	}
	int bytesToDiscard = mFrameStart - mainDataEnd - mpTemp->sideInfo.mainDataBegin;
	mFrameStart += slots;
	if ( bytesToDiscard < 0 )
	{
		return -1;
	}
	if ( mainDataEnd > 2048 )
	{
		mFrameStart -= 2048;
		br.rewindNbytes( 2048 );
	}
	for ( ; bytesToDiscard > 0; --bytesToDiscard )
	{
		br.hgetbits( 8 );
	}

	for ( unsigned int gr = 0; gr < max_gr; ++gr )
	{
		float *xr[3];
		xr[0] = ( float * )pMemory->temp2304Bytes[0];
		xr[1] = ( float * )pMemory->temp2304Bytes[1];
		xr[2] = ( float * )pMemory->temp2304Bytes[2];
		mpLoadedTwoToNegativeQuarterPower = mpTwoToNegativeQuarterPower;
		unsigned int ch;
		for ( ch = 0; ch < mChannels; ++ch )
		{
			int part2Start = br.hsstell();
			if ( mVersion == 1 )
			{
				GetScaleFactors( ch, gr );
			}
			else
			{
				GetLsfScaleFactors( ch, gr );
			}

			sHuffCountTables[0].pEntries = gHuffTableCount0;
			sHuffCountTables[0].maxCodeBits = 6;
			sHuffCountTables[0].maxCodeShifter = 26;
			sHuffCountTables[1].pEntries = gHuffTableCount1;
			sHuffCountTables[1].maxCodeBits = 4;
			sHuffCountTables[1].maxCodeShifter = 28;
			DecodeHuffman( ch, gr, xr[ch], part2Start );
			Dequantize( ch, gr, xr[ch] );
		}
		if ( mChannels == 2 )
		{
			unsigned int is_pos[SAMPLES_PER_GRANULE];
			float is_rat_io[SAMPLES_PER_GRANULE];
			K k;
			mpIs_pos = is_pos;
			mpIs_rat_io = is_rat_io;
			mpK = &k;
			Stereo( gr, ( float ( * )[32][18] )xr[0] );
		}

		for ( ch = 0; ch < mChannels; ++ch )
		{
			GranuleInfo *gi = &mGranuleInfo[ch][gr];
			if ( gi->windowSwitchingFlag && gi->blockType == 2 )
			{
				Reorder( ch, gr, xr[ch], xr[2] );
			}
			else
			{
				float *pSwap = xr[ch];
				xr[ch] = xr[2];
				xr[2] = pSwap;
			}

			AntiAlias( ch, gr, xr[2] );
			ReorderForVectoring( xr[2], ( float ( * )[18][4] )xr[ch] );
			mpLoadedPrevBlockX4 = mpPrevBlockX4;
			Hybrid( ch, gr, ( float ( * )[18][4] )xr[ch] );
			if ( mUseMMX )
			{
				mpLoadedPolySynthHistoryS = mpPolySynthHistoryS;
			}
			else
			{
				mpLoadedPolySynthHistoryF = mpPolySynthHistoryF;
			}
			FrequencyInversionX4( ( float ( * )[18][4] )xr[ch] );
			if ( !mUseMMX )
			{
				ReorderForFPolySynth( ( float ( * )[18][4] )xr[ch], ( float ( * )[32] )xr[2] );
				float ( *samples )[32] = ( float ( * )[32] )xr[2];
				for ( i = 0; i < 18; ++i )
				{
					PolySynth( ch, pcm[ch], samples[i] );
					pcm[ch] += 32;
				}
			}
			else
			{
				ReorderForS16PolySynth( ( float ( * )[18][4] )xr[ch], ( short ( * )[32] )xr[2] );
				short ( *samples )[32] = ( short ( * )[32] )xr[2];
				for ( i = 0; i < 18; ++i )
				{
					PolySynthMMX( ch, pcm[ch], samples[i] );
					pcm[ch] += 32;
				}
				__asm emms
			}
		}
	}
	return 0;
}

int Layer3Dec::OpenLayer()
{
	mFrameSamples = LAYER3_BLOCKSAMPLES;
	if ( mLSF )
	{
		mFrameSamples >>= 1;
	}
	mBandOffset[0] = 1;
	mBandOffset[1] = 1;
	max_gr = mLSF ? 1 : 2;
	mFrameStart = 0;
	br.reset();
	return 0;
}

}
}
}
