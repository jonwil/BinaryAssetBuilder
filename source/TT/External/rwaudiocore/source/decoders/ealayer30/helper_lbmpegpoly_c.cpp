#include "rw/audio/core/private/helper_lbmpeg.h"
#include "rw/audio/core/cpucycleaverager.h"

namespace rw
{
namespace audio
{
namespace core
{

static const float HELPER_cos64_0 = 0.50060302f;
static const float HELPER_cos64_1 = 0.505470932f;
static const float HELPER_cos64_2 = 0.515447319f;
static const float HELPER_cos64_3 = 0.531042576f;
static const float HELPER_cos64_4 = 0.553103924f;
static const float HELPER_cos64_5 = 0.582934976f;
static const float HELPER_cos64_6 = 0.622504115f;
static const float HELPER_cos64_7 = 0.674808323f;
static const float HELPER_cos64_8 = 0.744536281f;
static const float HELPER_cos64_9 = 0.839349627f;
static const float HELPER_cos64_10 = 0.972568214f;
static const float HELPER_cos64_11 = 1.16943991f;
static const float HELPER_cos64_12 = 1.4841646f;
static const float HELPER_cos64_13 = 2.05778098f;
static const float HELPER_cos64_14 = 3.40760851f;
static const float HELPER_cos64_15 = 10.1900082f;
static const float HELPER_cos32_0 = 0.502419293f;
static const float HELPER_cos32_1 = 0.522498608f;
static const float HELPER_cos32_2 = 0.566944063f;
static const float HELPER_cos32_3 = 0.646821797f;
static const float HELPER_cos32_4 = 0.788154602f;
static const float HELPER_cos32_5 = 1.06067765f;
static const float HELPER_cos32_6 = 1.72244716f;
static const float HELPER_cos32_7 = 5.10114861f;
static const float HELPER_cos16_0 = 0.509795606f;
static const float HELPER_cos16_1 = 0.601344883f;
static const float HELPER_cos16_2 = 0.899976194f;
static const float HELPER_cos16_3 = 2.56291556f;
static const float HELPER_cos8_0 = 0.541196108f;
static const float HELPER_cos8_1 = 1.30656302f;
static const float HELPER_cos4_0 = 0.707106769f;

static const float HELPER_decwin[544] =
{
	0.0f, 14.5f, -106.5f, 229.5f, -1018.5f, 2576.5f, -3287.0f, 18744.5f,
	-37519.0f, -18744.5f, -3287.0f, -2576.5f, -1018.5f, -229.5f, -106.5f, -14.5f,
	0.0f, 14.5f, -106.5f, 229.5f, -1018.5f, 2576.5f, -3287.0f, 18744.5f,
	-37519.0f, -18744.5f, -3287.0f, -2576.5f, -1018.5f, -229.5f, -106.5f, -14.5f,
	0.5f, 15.5f, -109.0f, 259.5f, -1000.0f, 2758.5f, -2979.5f, 19668.0f,
	-37496.0f, -17820.0f, -3567.0f, -2394.0f, -1031.5f, -200.5f, -104.0f, -13.0f,
	0.5f, 15.5f, -109.0f, 259.5f, -1000.0f, 2758.5f, -2979.5f, 19668.0f,
	-37496.0f, -17820.0f, -3567.0f, -2394.0f, -1031.5f, -200.5f, -104.0f, -13.0f,
	0.5f, 17.5f, -111.0f, 290.5f, -976.0f, 2939.5f, -2644.0f, 20588.0f,
	-37428.0f, -16895.5f, -3820.0f, -2212.5f, -1040.0f, -173.5f, -101.0f, -12.0f,
	0.5f, 17.5f, -111.0f, 290.5f, -976.0f, 2939.5f, -2644.0f, 20588.0f,
	-37428.0f, -16895.5f, -3820.0f, -2212.5f, -1040.0f, -173.5f, -101.0f, -12.0f,
	0.5f, 19.0f, -112.5f, 322.5f, -946.5f, 3118.5f, -2280.5f, 21503.0f,
	-37315.0f, -15973.5f, -4046.0f, -2031.5f, -1043.5f, -147.0f, -98.0f, -10.5f,
	0.5f, 19.0f, -112.5f, 322.5f, -946.5f, 3118.5f, -2280.5f, 21503.0f,
	-37315.0f, -15973.5f, -4046.0f, -2031.5f, -1043.5f, -147.0f, -98.0f, -10.5f,
	0.5f, 20.5f, -113.5f, 355.5f, -911.0f, 3294.5f, -1888.0f, 22410.5f,
	-37156.5f, -15056.0f, -4246.0f, -1852.5f, -1042.5f, -122.0f, -95.0f, -9.5f,
	0.5f, 20.5f, -113.5f, 355.5f, -911.0f, 3294.5f, -1888.0f, 22410.5f,
	-37156.5f, -15056.0f, -4246.0f, -1852.5f, -1042.5f, -122.0f, -95.0f, -9.5f,
	0.5f, 22.5f, -114.0f, 389.5f, -869.5f, 3467.5f, -1467.5f, 23308.5f,
	-36954.0f, -14144.5f, -4420.0f, -1675.5f, -1037.5f, -98.5f, -91.5f, -8.5f,
	0.5f, 22.5f, -114.0f, 389.5f, -869.5f, 3467.5f, -1467.5f, 23308.5f,
	-36954.0f, -14144.5f, -4420.0f, -1675.5f, -1037.5f, -98.5f, -91.5f, -8.5f,
	0.5f, 24.5f, -114.0f, 424.0f, -822.0f, 3635.5f, -1018.5f, 24195.0f,
	-36707.5f, -13241.0f, -4569.5f, -1502.0f, -1028.5f, -76.5f, -88.0f, -8.0f,
	0.5f, 24.5f, -114.0f, 424.0f, -822.0f, 3635.5f, -1018.5f, 24195.0f,
	-36707.5f, -13241.0f, -4569.5f, -1502.0f, -1028.5f, -76.5f, -88.0f, -8.0f,
	1.0f, 26.5f, -113.5f, 459.5f, -767.5f, 3798.5f, -541.0f, 25068.5f,
	-36417.5f, -12347.0f, -4694.5f, -1331.5f, -1016.0f, -55.5f, -84.5f, -7.0f,
	1.0f, 26.5f, -113.5f, 459.5f, -767.5f, 3798.5f, -541.0f, 25068.5f,
	-36417.5f, -12347.0f, -4694.5f, -1331.5f, -1016.0f, -55.5f, -84.5f, -7.0f,
	1.0f, 29.0f, -112.0f, 495.5f, -707.0f, 3955.0f, -35.0f, 25926.5f,
	-36084.5f, -11464.5f, -4796.0f, -1165.0f, -1000.5f, -36.0f, -80.5f, -6.5f,
	1.0f, 29.0f, -112.0f, 495.5f, -707.0f, 3955.0f, -35.0f, 25926.5f,
	-36084.5f, -11464.5f, -4796.0f, -1165.0f, -1000.5f, -36.0f, -80.5f, -6.5f,
	1.0f, 31.5f, -110.5f, 532.0f, -640.0f, 4104.5f, 499.0f, 26767.0f,
	-35710.0f, -10594.5f, -4875.0f, -1003.0f, -981.0f, -18.0f, -77.0f, -5.5f,
	1.0f, 31.5f, -110.5f, 532.0f, -640.0f, 4104.5f, 499.0f, 26767.0f,
	-35710.0f, -10594.5f, -4875.0f, -1003.0f, -981.0f, -18.0f, -77.0f, -5.5f,
	1.0f, 34.0f, -107.5f, 568.5f, -565.5f, 4245.5f, 1061.0f, 27589.0f,
	-35295.0f, -9739.0f, -4931.5f, -846.0f, -959.5f, -1.0f, -73.5f, -5.0f,
	1.0f, 34.0f, -107.5f, 568.5f, -565.5f, 4245.5f, 1061.0f, 27589.0f,
	-35295.0f, -9739.0f, -4931.5f, -846.0f, -959.5f, -1.0f, -73.5f, -5.0f,
	1.5f, 36.5f, -104.0f, 605.0f, -485.0f, 4377.5f, 1650.0f, 28389.0f,
	-34839.5f, -8899.5f, -4967.5f, -694.0f, -935.0f, 14.5f, -69.5f, -4.5f,
	1.5f, 36.5f, -104.0f, 605.0f, -485.0f, 4377.5f, 1650.0f, 28389.0f,
	-34839.5f, -8899.5f, -4967.5f, -694.0f, -935.0f, 14.5f, -69.5f, -4.5f,
	1.5f, 39.5f, -100.0f, 641.5f, -397.0f, 4499.0f, 2266.5f, 29166.5f,
	-34346.0f, -8077.5f, -4983.0f, -547.5f, -908.5f, 28.5f, -66.0f, -4.0f,
	1.5f, 39.5f, -100.0f, 641.5f, -397.0f, 4499.0f, 2266.5f, 29166.5f,
	-34346.0f, -8077.5f, -4983.0f, -547.5f, -908.5f, 28.5f, -66.0f, -4.0f,
	2.0f, 42.5f, -94.5f, 678.0f, -302.5f, 4609.5f, 2909.0f, 29919.0f,
	-33814.5f, -7274.0f, -4979.5f, -407.0f, -879.5f, 41.5f, -62.5f, -3.5f,
	2.0f, 42.5f, -94.5f, 678.0f, -302.5f, 4609.5f, 2909.0f, 29919.0f,
	-33814.5f, -7274.0f, -4979.5f, -407.0f, -879.5f, 41.5f, -62.5f, -3.5f,
	2.0f, 45.5f, -88.5f, 714.0f, -201.0f, 4708.0f, 3577.0f, 30644.5f,
	-33247.0f, -6490.0f, -4958.0f, -272.5f, -849.0f, 53.0f, -58.5f, -3.5f,
	2.0f, 45.5f, -88.5f, 714.0f, -201.0f, 4708.0f, 3577.0f, 30644.5f,
	-33247.0f, -6490.0f, -4958.0f, -272.5f, -849.0f, 53.0f, -58.5f, -3.5f,
	2.5f, 48.5f, -81.5f, 749.0f, -92.5f, 4792.5f, 4270.0f, 31342.0f,
	-32645.0f, -5727.5f, -4919.0f, -144.0f, -817.0f, 63.5f, -55.5f, -3.0f,
	2.5f, 48.5f, -81.5f, 749.0f, -92.5f, 4792.5f, 4270.0f, 31342.0f,
	-32645.0f, -5727.5f, -4919.0f, -144.0f, -817.0f, 63.5f, -55.5f, -3.0f,
	2.5f, 52.0f, -73.0f, 783.5f, 22.5f, 4863.5f, 4987.5f, 32009.5f,
	-32009.5f, -4987.5f, -4863.5f, -22.5f, -783.5f, 73.0f, -52.0f, -2.5f,
	2.5f, 52.0f, -73.0f, 783.5f, 22.5f, 4863.5f, 4987.5f, 32009.5f,
	-32009.5f, -4987.5f, -4863.5f, -22.5f, -783.5f, 73.0f, -52.0f, -2.5f
};

// SDK bug: simultaneous decodes share the DCT work buffer.
static float bufs[64];

static void HELPER_dct64( float *out0, float *out1, float *samples );

void HELPER_CMpegBase::PolySynth( int channel, float *pOut, float *pIn )
{
	--mBandOffset[channel];
	mBandOffset[channel] &= 15;

	int parity = mBandOffset[channel] & 1;
	int alternateBank = parity ^ 1;
	int bo1 = mBandOffset[channel] + alternateBank;
	float ( *history )[288] = mpPolySynthHistoryF[channel];
	float *b0 = history[alternateBank];

	HELPER_dct64( history[parity] + ( ( mBandOffset[channel] + parity ) & 15 ), b0 + bo1, pIn );

	int count = 16;
	const float *coeff = HELPER_decwin + 16 - bo1;
	int j;

	for ( j = count; j; --j, b0 += 16, coeff += 32, ++pOut )
	{
		float sum = coeff[0] * b0[0];
		sum -= coeff[1] * b0[1];
		sum += coeff[2] * b0[2];
		sum -= coeff[3] * b0[3];
		sum += coeff[4] * b0[4];
		sum -= coeff[5] * b0[5];
		sum += coeff[6] * b0[6];
		sum -= coeff[7] * b0[7];
		sum += coeff[8] * b0[8];
		sum -= coeff[9] * b0[9];
		sum += coeff[10] * b0[10];
		sum -= coeff[11] * b0[11];
		sum += coeff[12] * b0[12];
		sum -= coeff[13] * b0[13];
		sum += coeff[14] * b0[14];
		sum -= coeff[15] * b0[15];
		*pOut = sum;
	}

	{
		float sum = coeff[0] * b0[0];
		sum += coeff[2] * b0[2];
		sum += coeff[4] * b0[4];
		sum += coeff[6] * b0[6];
		sum += coeff[8] * b0[8];
		sum += coeff[10] * b0[10];
		sum += coeff[12] * b0[12];
		sum += coeff[14] * b0[14];
		*pOut = sum;
	}

	b0 -= 16;
	coeff -= 32;
	++pOut;
	coeff += bo1 * 2;
	for ( j = count - 1; j; --j, b0 -= 16, coeff -= 32, ++pOut )
	{
		float sum = -coeff[-1] * b0[0];
		sum -= coeff[-2] * b0[1];
		sum -= coeff[-3] * b0[2];
		sum -= coeff[-4] * b0[3];
		sum -= coeff[-5] * b0[4];
		sum -= coeff[-6] * b0[5];
		sum -= coeff[-7] * b0[6];
		sum -= coeff[-8] * b0[7];
		sum -= coeff[-9] * b0[8];
		sum -= coeff[-10] * b0[9];
		sum -= coeff[-11] * b0[10];
		sum -= coeff[-12] * b0[11];
		sum -= coeff[-13] * b0[12];
		sum -= coeff[-14] * b0[13];
		sum -= coeff[-15] * b0[14];
		sum -= coeff[0] * b0[15];
		*pOut = sum;
	}
}

static void HELPER_dct64( float *out0, float *out1, float *samples )
{
	bufs[0] = samples[0] + samples[31];
	bufs[31] = ( samples[0] - samples[31] ) * HELPER_cos64_0;
	bufs[1] = samples[1] + samples[30];
	bufs[30] = ( samples[1] - samples[30] ) * HELPER_cos64_1;
	bufs[2] = samples[2] + samples[29];
	bufs[29] = ( samples[2] - samples[29] ) * HELPER_cos64_2;
	bufs[3] = samples[3] + samples[28];
	bufs[28] = ( samples[3] - samples[28] ) * HELPER_cos64_3;
	bufs[4] = samples[4] + samples[27];
	bufs[27] = ( samples[4] - samples[27] ) * HELPER_cos64_4;
	bufs[5] = samples[5] + samples[26];
	bufs[26] = ( samples[5] - samples[26] ) * HELPER_cos64_5;
	bufs[6] = samples[6] + samples[25];
	bufs[25] = ( samples[6] - samples[25] ) * HELPER_cos64_6;
	bufs[7] = samples[7] + samples[24];
	bufs[24] = ( samples[7] - samples[24] ) * HELPER_cos64_7;

	bufs[8] = samples[8] + samples[23];
	bufs[23] = ( samples[8] - samples[23] ) * HELPER_cos64_8;
	bufs[9] = samples[9] + samples[22];
	bufs[22] = ( samples[9] - samples[22] ) * HELPER_cos64_9;
	bufs[10] = samples[10] + samples[21];
	bufs[21] = ( samples[10] - samples[21] ) * HELPER_cos64_10;
	bufs[11] = samples[11] + samples[20];
	bufs[20] = ( samples[11] - samples[20] ) * HELPER_cos64_11;
	bufs[12] = samples[12] + samples[19];
	bufs[19] = ( samples[12] - samples[19] ) * HELPER_cos64_12;
	bufs[13] = samples[13] + samples[18];
	bufs[18] = ( samples[13] - samples[18] ) * HELPER_cos64_13;
	bufs[14] = samples[14] + samples[17];
	bufs[17] = ( samples[14] - samples[17] ) * HELPER_cos64_14;
	bufs[15] = samples[15] + samples[16];
	bufs[16] = ( samples[15] - samples[16] ) * HELPER_cos64_15;

	bufs[32] = bufs[0] + bufs[15];
	bufs[47] = ( bufs[0] - bufs[15] ) * HELPER_cos32_0;
	bufs[33] = bufs[1] + bufs[14];
	bufs[46] = ( bufs[1] - bufs[14] ) * HELPER_cos32_1;
	bufs[34] = bufs[2] + bufs[13];
	bufs[45] = ( bufs[2] - bufs[13] ) * HELPER_cos32_2;
	bufs[35] = bufs[3] + bufs[12];
	bufs[44] = ( bufs[3] - bufs[12] ) * HELPER_cos32_3;
	bufs[36] = bufs[4] + bufs[11];
	bufs[43] = ( bufs[4] - bufs[11] ) * HELPER_cos32_4;
	bufs[37] = bufs[5] + bufs[10];
	bufs[42] = ( bufs[5] - bufs[10] ) * HELPER_cos32_5;
	bufs[38] = bufs[6] + bufs[9];
	bufs[41] = ( bufs[6] - bufs[9] ) * HELPER_cos32_6;
	bufs[39] = bufs[7] + bufs[8];
	bufs[40] = ( bufs[7] - bufs[8] ) * HELPER_cos32_7;

	bufs[48] = bufs[16] + bufs[31];
	bufs[63] = ( bufs[31] - bufs[16] ) * HELPER_cos32_0;
	bufs[49] = bufs[17] + bufs[30];
	bufs[62] = ( bufs[30] - bufs[17] ) * HELPER_cos32_1;
	bufs[50] = bufs[18] + bufs[29];
	bufs[61] = ( bufs[29] - bufs[18] ) * HELPER_cos32_2;
	bufs[51] = bufs[19] + bufs[28];
	bufs[60] = ( bufs[28] - bufs[19] ) * HELPER_cos32_3;
	bufs[52] = bufs[20] + bufs[27];
	bufs[59] = ( bufs[27] - bufs[20] ) * HELPER_cos32_4;
	bufs[53] = bufs[21] + bufs[26];
	bufs[58] = ( bufs[26] - bufs[21] ) * HELPER_cos32_5;
	bufs[54] = bufs[22] + bufs[25];
	bufs[57] = ( bufs[25] - bufs[22] ) * HELPER_cos32_6;
	bufs[55] = bufs[23] + bufs[24];
	bufs[56] = ( bufs[24] - bufs[23] ) * HELPER_cos32_7;

	bufs[0] = bufs[32] + bufs[39];
	bufs[7] = ( bufs[32] - bufs[39] ) * HELPER_cos16_0;
	bufs[1] = bufs[33] + bufs[38];
	bufs[6] = ( bufs[33] - bufs[38] ) * HELPER_cos16_1;
	bufs[2] = bufs[34] + bufs[37];
	bufs[5] = ( bufs[34] - bufs[37] ) * HELPER_cos16_2;
	bufs[3] = bufs[35] + bufs[36];
	bufs[4] = ( bufs[35] - bufs[36] ) * HELPER_cos16_3;
	bufs[8] = bufs[40] + bufs[47];
	bufs[15] = ( bufs[47] - bufs[40] ) * HELPER_cos16_0;
	bufs[9] = bufs[41] + bufs[46];
	bufs[14] = ( bufs[46] - bufs[41] ) * HELPER_cos16_1;
	bufs[10] = bufs[42] + bufs[45];
	bufs[13] = ( bufs[45] - bufs[42] ) * HELPER_cos16_2;
	bufs[11] = bufs[43] + bufs[44];
	bufs[12] = ( bufs[44] - bufs[43] ) * HELPER_cos16_3;

	bufs[16] = bufs[48] + bufs[55];
	bufs[23] = ( bufs[48] - bufs[55] ) * HELPER_cos16_0;
	bufs[17] = bufs[49] + bufs[54];
	bufs[22] = ( bufs[49] - bufs[54] ) * HELPER_cos16_1;
	bufs[18] = bufs[50] + bufs[53];
	bufs[21] = ( bufs[50] - bufs[53] ) * HELPER_cos16_2;
	bufs[19] = bufs[51] + bufs[52];
	bufs[20] = ( bufs[51] - bufs[52] ) * HELPER_cos16_3;
	bufs[24] = bufs[56] + bufs[63];
	bufs[31] = ( bufs[63] - bufs[56] ) * HELPER_cos16_0;
	bufs[25] = bufs[57] + bufs[62];
	bufs[30] = ( bufs[62] - bufs[57] ) * HELPER_cos16_1;
	bufs[26] = bufs[58] + bufs[61];
	bufs[29] = ( bufs[61] - bufs[58] ) * HELPER_cos16_2;
	bufs[27] = bufs[59] + bufs[60];
	bufs[28] = ( bufs[60] - bufs[59] ) * HELPER_cos16_3;

	bufs[32] = bufs[0] + bufs[3];
	bufs[35] = ( bufs[0] - bufs[3] ) * HELPER_cos8_0;
	bufs[33] = bufs[1] + bufs[2];
	bufs[34] = ( bufs[1] - bufs[2] ) * HELPER_cos8_1;
	bufs[36] = bufs[4] + bufs[7];
	bufs[39] = ( bufs[7] - bufs[4] ) * HELPER_cos8_0;
	bufs[37] = bufs[5] + bufs[6];
	bufs[38] = ( bufs[6] - bufs[5] ) * HELPER_cos8_1;
	bufs[40] = bufs[8] + bufs[11];
	bufs[43] = ( bufs[8] - bufs[11] ) * HELPER_cos8_0;
	bufs[41] = bufs[9] + bufs[10];
	bufs[42] = ( bufs[9] - bufs[10] ) * HELPER_cos8_1;
	bufs[44] = bufs[12] + bufs[15];
	bufs[47] = ( bufs[15] - bufs[12] ) * HELPER_cos8_0;
	bufs[45] = bufs[13] + bufs[14];
	bufs[46] = ( bufs[14] - bufs[13] ) * HELPER_cos8_1;

	bufs[48] = bufs[16] + bufs[19];
	bufs[51] = ( bufs[16] - bufs[19] ) * HELPER_cos8_0;
	bufs[49] = bufs[17] + bufs[18];
	bufs[50] = ( bufs[17] - bufs[18] ) * HELPER_cos8_1;
	bufs[52] = bufs[20] + bufs[23];
	bufs[55] = ( bufs[23] - bufs[20] ) * HELPER_cos8_0;
	bufs[53] = bufs[21] + bufs[22];
	bufs[54] = ( bufs[22] - bufs[21] ) * HELPER_cos8_1;
	bufs[56] = bufs[24] + bufs[27];
	bufs[59] = ( bufs[24] - bufs[27] ) * HELPER_cos8_0;
	bufs[57] = bufs[25] + bufs[26];
	bufs[58] = ( bufs[25] - bufs[26] ) * HELPER_cos8_1;
	bufs[60] = bufs[28] + bufs[31];
	bufs[63] = ( bufs[31] - bufs[28] ) * HELPER_cos8_0;
	bufs[61] = bufs[29] + bufs[30];
	bufs[62] = ( bufs[30] - bufs[29] ) * HELPER_cos8_1;

	bufs[0] = bufs[32] + bufs[33];
	bufs[1] = ( bufs[32] - bufs[33] ) * HELPER_cos4_0;
	bufs[2] = bufs[34] + bufs[35];
	bufs[3] = ( bufs[35] - bufs[34] ) * HELPER_cos4_0;
	bufs[2] += bufs[3];
	bufs[4] = bufs[36] + bufs[37];
	bufs[5] = ( bufs[36] - bufs[37] ) * HELPER_cos4_0;
	bufs[6] = bufs[38] + bufs[39];
	bufs[7] = ( bufs[39] - bufs[38] ) * HELPER_cos4_0;
	bufs[6] += bufs[7];
	bufs[4] += bufs[6];
	bufs[6] += bufs[5];
	bufs[5] += bufs[7];
	bufs[8] = bufs[40] + bufs[41];
	bufs[9] = ( bufs[40] - bufs[41] ) * HELPER_cos4_0;
	bufs[10] = bufs[42] + bufs[43];

	bufs[11] = ( bufs[43] - bufs[42] ) * HELPER_cos4_0;
	bufs[10] += bufs[11];
	bufs[12] = bufs[44] + bufs[45];
	bufs[13] = ( bufs[44] - bufs[45] ) * HELPER_cos4_0;
	bufs[14] = bufs[46] + bufs[47];
	bufs[15] = ( bufs[47] - bufs[46] ) * HELPER_cos4_0;
	bufs[14] += bufs[15];
	bufs[12] += bufs[14];
	bufs[14] += bufs[13];
	bufs[13] += bufs[15];
	bufs[16] = bufs[48] + bufs[49];
	bufs[17] = ( bufs[48] - bufs[49] ) * HELPER_cos4_0;
	bufs[18] = bufs[50] + bufs[51];
	bufs[19] = ( bufs[51] - bufs[50] ) * HELPER_cos4_0;
	bufs[18] += bufs[19];
	bufs[20] = bufs[52] + bufs[53];

	bufs[21] = ( bufs[52] - bufs[53] ) * HELPER_cos4_0;
	bufs[22] = bufs[54] + bufs[55];
	bufs[23] = ( bufs[55] - bufs[54] ) * HELPER_cos4_0;
	bufs[22] += bufs[23];
	bufs[20] += bufs[22];
	bufs[22] += bufs[21];
	bufs[21] += bufs[23];
	bufs[24] = bufs[56] + bufs[57];
	bufs[25] = ( bufs[56] - bufs[57] ) * HELPER_cos4_0;
	bufs[26] = bufs[58] + bufs[59];
	bufs[27] = ( bufs[59] - bufs[58] ) * HELPER_cos4_0;
	bufs[26] += bufs[27];
	bufs[28] = bufs[60] + bufs[61];
	bufs[29] = ( bufs[60] - bufs[61] ) * HELPER_cos4_0;
	bufs[30] = bufs[62] + bufs[63];
	bufs[31] = ( bufs[63] - bufs[62] ) * HELPER_cos4_0;

	bufs[30] += bufs[31];
	bufs[28] += bufs[30];
	bufs[30] += bufs[29];
	bufs[29] += bufs[31];
	out0[16 * 16] = bufs[0];
	out0[16 * 12] = bufs[4];
	out0[16 * 8] = bufs[2];
	out0[16 * 4] = bufs[6];
	out0[16 * 0] = bufs[1];
	out1[16 * 0] = bufs[1];
	out1[16 * 4] = bufs[5];
	out1[16 * 8] = bufs[3];
	out1[16 * 12] = bufs[7];
	bufs[8] += bufs[12];
	out0[16 * 14] = bufs[8];
	bufs[12] += bufs[10];

	out0[16 * 10] = bufs[12];
	bufs[10] += bufs[14];
	out0[16 * 6] = bufs[10];
	bufs[14] += bufs[9];
	out0[16 * 2] = bufs[14];
	bufs[9] += bufs[13];
	out1[16 * 2] = bufs[9];
	bufs[13] += bufs[11];
	out1[16 * 6] = bufs[13];
	bufs[11] += bufs[15];
	out1[16 * 10] = bufs[11];
	out1[16 * 14] = bufs[15];
	bufs[24] += bufs[28];
	out0[16 * 15] = bufs[16] + bufs[24];
	out0[16 * 13] = bufs[24] + bufs[20];
	bufs[28] += bufs[26];

	out0[16 * 11] = bufs[20] + bufs[28];
	out0[16 * 9] = bufs[28] + bufs[18];
	bufs[26] += bufs[30];
	out0[16 * 7] = bufs[18] + bufs[26];
	out0[16 * 5] = bufs[26] + bufs[22];
	bufs[30] += bufs[25];
	out0[16 * 3] = bufs[22] + bufs[30];
	out0[16 * 1] = bufs[30] + bufs[17];
	bufs[25] += bufs[29];
	out1[16 * 1] = bufs[17] + bufs[25];
	out1[16 * 3] = bufs[25] + bufs[21];
	bufs[29] += bufs[27];
	out1[16 * 5] = bufs[21] + bufs[29];
	out1[16 * 7] = bufs[29] + bufs[19];
	bufs[27] += bufs[31];
	out1[16 * 9] = bufs[19] + bufs[27];

	out1[16 * 11] = bufs[27] + bufs[23];
	out1[16 * 13] = bufs[23] + bufs[31];
	out1[16 * 15] = bufs[31];
}

}
}
}
