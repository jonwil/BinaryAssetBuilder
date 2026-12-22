#pragma once

#include "rw/audio/core/private/mpegcommon.h"

namespace rw
{
namespace audio
{
namespace core
{

struct HuffEntry
{
	unsigned char value;
	unsigned char length;
};

struct HuffTable
{
	unsigned short tableSize;
	short *pEntries;
};

struct HuffCountTable
{
	const HuffEntry *pEntries;
	unsigned short maxCodeBits;
	unsigned short maxCodeShifter;
};

struct SBI
{
	short l[23];
	unsigned char s[14];
};

struct AntiAliasCoefficients
{
	float cs[8];
	float ca[8];
};

struct GranuleInfo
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

struct Layer3ScaleFactors
{
	short longBlock[23];
	short shortBlock[3][13];
};

struct Layer3SideInfo
{
	unsigned int mainDataBegin;
	struct
	{
		unsigned char scfsi[4];
	} ch[2];
};

struct Layer3Temp
{
	Layer3SideInfo sideInfo;
};

extern const HuffEntry gHuffTableCount0[64];
extern const HuffEntry gHuffTableCount1[16];
void ReorderForVectoring( float xr[], float out[][18][4] );
void FrequencyInversionX4SSE( float xr[][18][4] );
void ReorderForFPolySynthSSE( float xr[][18][4], float out[][32] );
void FrequencyInversionX4( float xr[][18][4] );
void ReorderForS16PolySynth( float xr[][18][4], short out[][32] );
void ReorderForFPolySynth( float xr[][18][4], float out[][32] );

extern const float gTwoToNegativeQuarterPower[256];
extern const float sToPowerOf4over3CoefficientsTable[9][4];

class CMpegLayer3Base : public CMpegBase
{
public:
	CMpegLayer3Base();
	virtual ~CMpegLayer3Base();

	static const unsigned short SAMPLES_PER_GRANULE = 576;

protected:
	typedef float PrevBlockX4[8][18][4];

	HuffTable mHuffTables[32];

	static const unsigned char sHuffTableLinearBits[];
	static HuffCountTable sHuffCountTables[];
	static const char slen[2][16];
	static const SBI sfBandIndex[9];
	static const AntiAliasCoefficients sAntiAliasCoefficients;
	static const float sToPowerOf4over3Coefficients0To31[32];

	void SToPowerOf4over3( int count, short *pIn, float *pOut );
	void I_Stereo_K_Values( unsigned int is_pos, unsigned int io_type, unsigned int i, float k[][576] );
	void Dequantize( unsigned int ch, unsigned int gr, float xr[] );
	void Stereo( int gr, float xr[][32][18] );
	void Reorder( unsigned int ch, unsigned int gr, float xr[], float ro[] );
	void AntiAlias( unsigned int ch, unsigned int gr, float xr[] );
	void Hybrid( int ch, int gr, float xr[][18][4] );
	int AllocateHybrid( int numChannels );

	Layer3Temp *mpTemp;
	GranuleInfo mGranuleInfo[2][2];
	Layer3ScaleFactors mScaleFactors[2];
	const float *mpTwoToNegativeQuarterPower;
	const float *mpLoadedTwoToNegativeQuarterPower;
	short *mpLoadedTableSelect[3];
	PrevBlockX4 *mpPrevBlockX4;
	PrevBlockX4 *mpLoadedPrevBlockX4;

	typedef float K[2][576];

	unsigned int *mpIs_pos;
	float *mpIs_rat_io;
	K *mpK;
	int mFrameStart;
	unsigned short mTwoToNegativeQuarterPowerTableSize;

	void HuffmanTableSetup();
};

}
}
}
