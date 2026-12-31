#pragma once

#include "rw/audio/core/private/helper_lbmpeg.h"

namespace rw
{
namespace audio
{
namespace core
{

struct HELPER_HuffEntry
{
	unsigned char value;
	unsigned char length;
};

struct HELPER_HuffTable
{
	const short *pEntries;
};

struct HELPER_HuffCountTable
{
	const HELPER_HuffEntry *pEntries;
	unsigned short maxCodeBits;
	unsigned short maxCodeShifter;
};

struct HELPER_SBI
{
	short l[23];
	unsigned char s[14];
};

struct HELPER_AntiAliasCoefficients
{
	float cs[8];
	float ca[8];
};

struct HELPER_GranuleInfo
{
	unsigned short part2And3Length;
	unsigned short bigValues;
	unsigned short scaleFacCompress;
	unsigned char globalGain;
	unsigned char windowSwitchingFlag;
	unsigned char blockType;
	unsigned char mixedBlockFlag;
	unsigned char region0Count;
	unsigned char region1Count;
	unsigned char tableSelect[3];
	unsigned char count1TableSelect;
	unsigned char subBlockGain[3];
	unsigned char preFlag;
	unsigned int scaleFacScale;
};

struct HELPER_Layer3ScaleFactors
{
	short longBlock[23];
	short shortBlock[3][13];
};

struct HELPER_Layer3SideInfo
{
	unsigned int mainDataBegin;
	struct
	{
		unsigned char scfsi[4];
	} ch[2];
};

struct HELPER_Layer3Temp
{
	HELPER_Layer3SideInfo sideInfo;
};

extern const HELPER_HuffEntry HELPER_gHuffTableCount0[64];
extern const HELPER_HuffEntry HELPER_gHuffTableCount1[16];
void HELPER_ReorderForVectoring( float xr[], float out[][18][4] );
void HELPER_FrequencyInversionX4( float xr[][18][4] );
void HELPER_ReorderForS16PolySynth( float xr[][18][4], short out[][32] );
void HELPER_ReorderForFPolySynth( float xr[][18][4], float out[][32] );

class HELPER_CMpegLayer3Base : public HELPER_CMpegBase
{
public:
	HELPER_CMpegLayer3Base();
	virtual ~HELPER_CMpegLayer3Base();

	static const unsigned short SAMPLES_PER_GRANULE = 576;

protected:
	typedef float PrevBlockX4[8][18][4];

	static const HELPER_HuffTable sHuffTables[32];

	static const unsigned char sHuffTableLinearBits[];
	static const HELPER_HuffCountTable sHuffCountTables[];
	static const char slen[2][16];
	static const HELPER_SBI sfBandIndex[6];
	static const HELPER_AntiAliasCoefficients sAntiAliasCoefficients;
	static const float sToPowerOf4over3Coefficients0To31[32];

	void SToPowerOf4over3( int count, short *pIn, float *pOut );
	void i_stereo_k_values( unsigned int is_pos, unsigned int io_type, unsigned int i, float k[][576] );
	void Dequantize( unsigned int ch, unsigned int gr, float xr[] );
	void Stereo( int gr, float xr[][32][18] );
	void Reorder( unsigned int ch, unsigned int gr, float xr[], float ro[] );
	void AntiAlias( unsigned int ch, unsigned int gr, float xr[] );
	void Hybrid( int ch, int gr, float xr[][18][4] );

	static const float sTwoToNegativeQuarterPower[256];
	static const float *spTwoToNegativeQuarterPower2;
	const float *sToPowerOf4over3Coefficients[9];

	HELPER_Layer3Temp *mpTemp;
	HELPER_GranuleInfo mGranuleInfo[2][2];
	HELPER_Layer3ScaleFactors mScaleFactors[2];
	PrevBlockX4 *mpPrevBlockX4;
	int mFrameStart;
};

}
}
}
