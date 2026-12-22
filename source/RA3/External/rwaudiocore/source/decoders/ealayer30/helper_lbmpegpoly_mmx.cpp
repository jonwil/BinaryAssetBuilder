#include "rw/audio/core/private/helper_lbmpeg.h"
#include "rw/audio/core/cpucycleaverager.h"

namespace rw
{
namespace audio
{
namespace core
{

__declspec( align( 8 ) ) static const short HELPER_decwinMMX[544] =
{
	1, 26, -36, 391, 11, 2431, 2493, 16004,
	-16004, -2493, -2431, -11, -391, 36, -26, -1,
	1, 26, -36, 391, 11, 2431, 2493, 16004,
	-16004, -2493, -2431, -11, -391, 36, -26, -1,
	1, 27, -31, 408, 72, 2459, 2863, 16322,
	-15671, -2135, -2396, 46, -374, 40, -24, -1,
	1, 27, -31, 408, 72, 2459, 2863, 16322,
	-15671, -2135, -2396, 46, -374, 40, -24, -1,
	1, 29, -26, 424, 136, 2479, 3245, 16623,
	-15322, -1788, -2354, 100, -357, 44, -22, -1,
	1, 29, -26, 424, 136, 2479, 3245, 16623,
	-15322, -1788, -2354, 100, -357, 44, -22, -1,
	1, 31, -20, 439, 203, 2489, 3637, 16907,
	-14959, -1454, -2304, 151, -339, 47, -21, -1,
	1, 31, -20, 439, 203, 2489, 3637, 16907,
	-14959, -1454, -2304, 151, -339, 47, -21, -1,
	2, 33, -14, 454, 273, 2491, 4038, 17173,
	-14583, -1133, -2249, 198, -320, 50, -19, 0,
	2, 33, -14, 454, 273, 2491, 4038, 17173,
	-14583, -1133, -2249, 198, -320, 50, -19, 0,
	2, 34, -7, 467, 347, 2483, 4449, 17419,
	-14194, -825, -2188, 242, -302, 52, -18, 0,
	2, 34, -7, 467, 347, 2483, 4449, 17419,
	-14194, -825, -2188, 242, -302, 52, -18, 0,
	2, 36, 0, 479, 423, 2465, 4869, 17647,
	-13794, -530, -2122, 282, -284, 53, -17, 0,
	2, 36, 0, 479, 423, 2465, 4869, 17647,
	-13794, -530, -2122, 282, -284, 53, -17, 0,
	2, 38, 9, 490, 501, 2437, 5297, 17855,
	-13383, -249, -2052, 320, -266, 55, -15, 0,
	2, 38, 9, 490, 501, 2437, 5297, 17855,
	-13383, -249, -2052, 320, -266, 55, -15, 0,
	3, 40, 18, 500, 582, 2398, 5732, 18042,
	-12963, 17, -1977, 353, -247, 56, -14, 0,
	3, 40, 18, 500, 582, 2398, 5732, 18042,
	-12963, 17, -1977, 353, -247, 56, -14, 0,
	3, 42, 27, 508, 665, 2347, 6173, 18208,
	-12534, 270, -1899, 383, -229, 56, -13, 0,
	3, 42, 27, 508, 665, 2347, 6173, 18208,
	-12534, 270, -1899, 383, -229, 56, -13, 0,
	4, 44, 38, 514, 751, 2284, 6620, 18353,
	-12097, 509, -1817, 411, -212, 57, -12, 0,
	4, 44, 38, 514, 751, 2284, 6620, 18353,
	-12097, 509, -1817, 411, -212, 57, -12, 0,
	4, 45, 49, 518, 837, 2210, 7072, 18477,
	-11654, 733, -1733, 434, -194, 57, -11, 0,
	4, 45, 49, 518, 837, 2210, 7072, 18477,
	-11654, 733, -1733, 434, -194, 57, -11, 0,
	4, 47, 61, 521, 926, 2123, 7528, 18578,
	-11205, 944, -1647, 455, -177, 56, -10, 0,
	4, 47, 61, 521, 926, 2123, 7528, 18578,
	-11205, 944, -1647, 455, -177, 56, -10, 0,
	5, 49, 73, 521, 1015, 2023, 7986, 18657,
	-10751, 1140, -1559, 473, -161, 56, -9, 0,
	5, 49, 73, 521, 1015, 2023, 7986, 18657,
	-10751, 1140, -1559, 473, -161, 56, -9, 0,
	6, 50, 86, 520, 1106, 1910, 8447, 18714,
	-10294, 1322, -1469, 488, -145, 55, -8, 0,
	6, 50, 86, 520, 1106, 1910, 8447, 18714,
	-10294, 1322, -1469, 488, -145, 55, -8, 0,
	6, 52, 100, 515, 1197, 1783, 8910, 18748,
	-9834, 1489, -1379, 500, -129, 54, -7, 0,
	6, 52, 100, 515, 1197, 1783, 8910, 18748,
	-9834, 1489, -1379, 500, -129, 54, -7, 0,
	7, 53, 114, 509, 1288, 1643, 9372, 18759,
	-9372, 1643, -1288, 509, -114, 53, -7, 0,
	7, 53, 114, 509, 1288, 1643, 9372, 18759,
	-9372, 1643, -1288, 509, -114, 53, -7, 0
};

__declspec( align( 8 ) ) static const short HELPER_decwinMMX2[544] =
{
	0, 7, 53, 114, 509, 1288, 1643, 9372,
	18759, -9372, 1643, -1288, 509, -114, 53, -7,
	0, 7, 53, 114, 509, 1288, 1643, 9372,
	18759, -9372, 1643, -1288, 509, -114, 53, -7,
	0, 7, 54, 129, 500, 1379, 1489, 9834,
	18748, -8910, 1783, -1197, 515, -100, 52, -6,
	0, 7, 54, 129, 500, 1379, 1489, 9834,
	18748, -8910, 1783, -1197, 515, -100, 52, -6,
	0, 8, 55, 145, 488, 1469, 1322, 10294,
	18714, -8447, 1910, -1106, 520, -86, 50, -6,
	0, 8, 55, 145, 488, 1469, 1322, 10294,
	18714, -8447, 1910, -1106, 520, -86, 50, -6,
	0, 9, 56, 161, 473, 1559, 1140, 10751,
	18657, -7986, 2023, -1015, 521, -73, 49, -5,
	0, 9, 56, 161, 473, 1559, 1140, 10751,
	18657, -7986, 2023, -1015, 521, -73, 49, -5,
	0, 10, 56, 177, 455, 1647, 944, 11205,
	18578, -7528, 2123, -926, 521, -61, 47, -4,
	0, 10, 56, 177, 455, 1647, 944, 11205,
	18578, -7528, 2123, -926, 521, -61, 47, -4,
	0, 11, 57, 194, 434, 1733, 733, 11654,
	18477, -7072, 2210, -837, 518, -49, 45, -4,
	0, 11, 57, 194, 434, 1733, 733, 11654,
	18477, -7072, 2210, -837, 518, -49, 45, -4,
	0, 12, 57, 212, 411, 1817, 509, 12097,
	18353, -6620, 2284, -751, 514, -38, 44, -4,
	0, 12, 57, 212, 411, 1817, 509, 12097,
	18353, -6620, 2284, -751, 514, -38, 44, -4,
	0, 13, 56, 229, 383, 1899, 270, 12534,
	18208, -6173, 2347, -665, 508, -27, 42, -3,
	0, 13, 56, 229, 383, 1899, 270, 12534,
	18208, -6173, 2347, -665, 508, -27, 42, -3,
	0, 14, 56, 247, 353, 1977, 17, 12963,
	18042, -5732, 2398, -582, 500, -18, 40, -3,
	0, 14, 56, 247, 353, 1977, 17, 12963,
	18042, -5732, 2398, -582, 500, -18, 40, -3,
	0, 15, 55, 266, 320, 2052, -249, 13383,
	17855, -5297, 2437, -501, 490, -9, 38, -2,
	0, 15, 55, 266, 320, 2052, -249, 13383,
	17855, -5297, 2437, -501, 490, -9, 38, -2,
	0, 17, 53, 284, 282, 2122, -530, 13794,
	17647, -4869, 2465, -423, 479, 0, 36, -2,
	0, 17, 53, 284, 282, 2122, -530, 13794,
	17647, -4869, 2465, -423, 479, 0, 36, -2,
	0, 18, 52, 302, 242, 2188, -825, 14194,
	17419, -4449, 2483, -347, 467, 7, 34, -2,
	0, 18, 52, 302, 242, 2188, -825, 14194,
	17419, -4449, 2483, -347, 467, 7, 34, -2,
	0, 19, 50, 320, 198, 2249, -1133, 14583,
	17173, -4038, 2491, -273, 454, 14, 33, -2,
	0, 19, 50, 320, 198, 2249, -1133, 14583,
	17173, -4038, 2491, -273, 454, 14, 33, -2,
	-1, 21, 47, 339, 151, 2304, -1454, 14959,
	16907, -3637, 2489, -203, 439, 20, 31, -1,
	-1, 21, 47, 339, 151, 2304, -1454, 14959,
	16907, -3637, 2489, -203, 439, 20, 31, -1,
	-1, 22, 44, 357, 100, 2354, -1788, 15322,
	16623, -3245, 2479, -136, 424, 26, 29, -1,
	-1, 22, 44, 357, 100, 2354, -1788, 15322,
	16623, -3245, 2479, -136, 424, 26, 29, -1,
	-1, 24, 40, 374, 46, 2396, -2135, 15671,
	16322, -2863, 2459, -72, 408, 31, 27, -1,
	-1, 24, 40, 374, 46, 2396, -2135, 15671,
	16322, -2863, 2459, -72, 408, 31, 27, -1,
	-1, 26, 36, 391, -11, 2431, -2493, 16004,
	16004, -2493, 2431, -11, 391, 36, 26, -1,
	-1, 26, 36, 391, -11, 2431, -2493, 16004,
	16004, -2493, 2431, -11, 391, 36, 26, -1
};

__declspec( align( 8 ) ) static short HELPER_int_odd16mmx[256] =
{
	16364, 16207, 15893, 15426, 14811, 14053, 13160, 12140,
	11003, 9760, 8423, 7005, 5520, 3981, 2404, 804,
	16207, 14811, 12140, 8423, 3981, -803, -5519, -9759,
	-13159, -15425, -16363, -15892, -14052, -11002, -7004, -2403,
	15893, 12140, 5520, -2403, -9759, -14810, -16363, -14052,
	-8422, -803, 7005, 13160, 16207, 15426, 11003, 3981,
	15426, 8423, -2403, -12139, -16363, -13159, -3980, 7005,
	14811, 15893, 9760, -803, -11002, -16206, -14052, -5519,
	14811, 3981, -9759, -16363, -11002, 2404, 14053, 15426,
	5520, -8422, -16206, -12139, 804, 13160, 15893, 7005,
	14053, -803, -14810, -13159, 2404, 15426, 12140, -3980,
	-15892, -11002, 5520, 16207, 9760, -7004, -16363, -8422,
	13160, -5519, -16363, -3980, 14053, 12140, -7004, -16206,
	-2403, 14811, 11003, -8422, -15892, -803, 15426, 9760,
	12140, -9759, -14052, 7005, 15426, -3980, -16206, 804,
	16364, 2404, -15892, -5519, 14811, 8423, -13159, -11002,
	11003, -13159, -8422, 14811, 5520, -15892, -2403, 16364,
	-803, -16206, 3981, 15426, -7004, -14052, 9760, 12140,
	9760, -15425, -803, 15893, -8422, -11002, 14811, 2404,
	-16206, 7005, 12140, -14052, -3980, 16364, -5519, -13159,
	8423, -16363, 7005, 9760, -16206, 5520, 11003, -15892,
	3981, 12140, -15425, 2404, 13160, -14810, 804, 14053,
	7005, -15892, 13160, -803, -12139, 16207, -8422, -5519,
	15426, -14052, 2404, 11003, -16363, 9760, 3981, -14810,
	5520, -14052, 16207, -11002, 804, 9760, -15892, 14811,
	-7004, -3980, 13160, -16363, 12140, -2403, -8422, 15426,
	3981, -11002, 15426, -16206, 13160, -7004, -803, 8423,
	-14052, 16364, -14810, 9760, -2403, -5519, 12140, -15892,
	2404, -7004, 11003, -14052, 15893, -16363, 15426, -13159,
	9760, -5519, 804, 3981, -8422, 12140, -14810, 16207,
	804, -2403, 3981, -5519, 7005, -8422, 9760, -11002,
	12140, -13159, 14053, -14810, 15426, -15892, 16207, -16363
};

__declspec( align( 8 ) ) static short HELPER_int_even16mmx[256] =
{
	16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384,
	16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384,
	16305, 15679, 14449, 12665, 10394, 7723, 4756, 1606,
	-1605, -4755, -7722, -10393, -12664, -14448, -15678, -16304,
	16069, 13623, 9102, 3196, -3195, -9101, -13622, -16068,
	-16068, -13622, -9101, -3195, 3196, 9102, 13623, 16069,
	15679, 10394, 1606, -7722, -14448, -16304, -12664, -4755,
	4756, 12665, 16305, 14449, 7723, -1605, -10393, -15678,
	15137, 6270, -6269, -15136, -15136, -6269, 6270, 15137,
	15137, 6270, -6269, -15136, -15136, -6269, 6270, 15137,
	14449, 1606, -12664, -15678, -4755, 10394, 16305, 7723,
	-7722, -16304, -10393, 4756, 15679, 12665, -1605, -14448,
	13623, -3195, -16068, -9101, 9102, 16069, 3196, -13622,
	-13622, 3196, 16069, 9102, -9101, -16068, -3195, 13623,
	12665, -7722, -15678, 1606, 16305, 4756, -14448, -10393,
	10394, 14449, -4755, -16304, -1605, 15679, 7723, -12664,
	11585, -11584, -11584, 11585, 11585, -11584, -11584, 11585,
	11585, -11584, -11584, 11585, 11585, -11584, -11584, 11585,
	10394, -14448, -4755, 16305, -1605, -15678, 7723, 12665,
	-12664, -7722, 15679, 1606, -16304, 4756, 14449, -10393,
	9102, -16068, 3196, 13623, -13622, -3195, 16069, -9101,
	-9101, 16069, -3195, -13622, 13623, 3196, -16068, 9102,
	7723, -16304, 10394, 4756, -15678, 12665, 1606, -14448,
	14449, -1605, -12664, 15679, -4755, -10393, 16305, -7722,
	6270, -15136, 15137, -6269, -6269, 15137, -15136, 6270,
	6270, -15136, 15137, -6269, -6269, 15137, -15136, 6270,
	4756, -12664, 16305, -14448, 7723, 1606, -10393, 15679,
	-15678, 10394, -1605, -7722, 14449, -16304, 12665, -4755,
	3196, -9101, 13623, -16068, 16069, -13622, 9102, -3195,
	-3195, 9102, -13622, 16069, -16068, 13623, -9101, 3196,
	1606, -4755, 7723, -10393, 12665, -14448, 15679, -16304,
	16305, -15678, 14449, -12664, 10394, -7722, 4756, -1605
};

static void HELPER_dct64MMX( short *out0, short *out1, short *samples );

void HELPER_CMpegBase::PolySynthMMX( int channel, float *pOut, short *pIn )
{
	--mBandOffset[channel];
	mBandOffset[channel] &= 15;

	int parity = mBandOffset[channel] & 1;
	int alternateBank = parity ^ 1;
	int bo1 = mBandOffset[channel] + alternateBank;
	short ( *history )[288] = mpPolySynthHistoryS[channel];
	short *b0 = history[alternateBank];

	HELPER_dct64MMX( history[parity] + ( ( mBandOffset[channel] + parity ) & 15 ), b0 + bo1, pIn );

	short tmp[32];
	short *pOutput = tmp;
	int i;

	__asm
	{
		mov		eax, bo1
		lea		ebx, [HELPER_decwinMMX2 + 32]
		add		eax, eax
		mov		ecx, b0
		sub		ebx, eax
		mov		edx, pOutput

		movq	mm0, [ecx]
		pmaddwd	mm0, [ebx]
		movq	mm2, [ebx + 8]
		pmaddwd	mm2, [ecx + 8]
		movq	mm4, [ebx + 16]
		pmaddwd	mm4, [ecx + 16]
		movq	mm6, [ebx + 24]
		pmaddwd	mm6, [ecx + 24]
		paddd	mm0, mm2
		movq	mm1, [ebx + 64]
		paddd	mm0, mm4
		movq	mm3, [ebx + 72]
		paddd	mm0, mm6
		movq	mm5, [ebx + 80]
		movq	mm2, mm0
		movq	mm7, [ebx + 88]
		psrlq	mm0, 32
		pmaddwd	mm1, [ecx + 32]
		paddd	mm2, mm0
		pmaddwd	mm3, [ecx + 40]
		psrad	mm2, 13
		pmaddwd	mm5, [ecx + 48]
		packssdw	mm2, mm2
		pmaddwd	mm7, [ecx + 56]
		movd	eax, mm2
		mov		[edx], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 128]
		paddd	mm1, mm5
		movq	mm2, [ebx + 136]
		paddd	mm1, mm7
		movq	mm4, [ebx + 144]
		movq	mm3, mm1
		movq	mm6, [ebx + 152]
		psrlq	mm1, 32
		pmaddwd	mm0, [ecx + 64]
		paddd	mm3, mm1
		pmaddwd	mm2, [ecx + 72]
		psrad	mm3, 13
		pmaddwd	mm4, [ecx + 80]
		packssdw	mm3, mm3
		pmaddwd	mm6, [ecx + 88]
		movd	eax, mm3
		mov		[edx + 2], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 192]
		paddd	mm0, mm4
		movq	mm3, [ebx + 200]
		paddd	mm0, mm6
		movq	mm5, [ebx + 208]
		movq	mm2, mm0
		movq	mm7, [ebx + 216]
		psrlq	mm0, 32
		pmaddwd	mm1, [ecx + 96]
		paddd	mm2, mm0
		pmaddwd	mm3, [ecx + 104]
		psrad	mm2, 13
		pmaddwd	mm5, [ecx + 112]
		packssdw	mm2, mm2
		pmaddwd	mm7, [ecx + 120]
		movd	eax, mm2
		mov		[edx + 4], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 256]
		paddd	mm1, mm5
		movq	mm2, [ebx + 264]
		paddd	mm1, mm7
		movq	mm4, [ebx + 272]
		movq	mm3, mm1
		movq	mm6, [ebx + 280]
		psrlq	mm1, 32
		pmaddwd	mm0, [ecx + 128]
		paddd	mm3, mm1
		pmaddwd	mm2, [ecx + 136]
		psrad	mm3, 13
		pmaddwd	mm4, [ecx + 144]
		packssdw	mm3, mm3
		pmaddwd	mm6, [ecx + 152]
		movd	eax, mm3
		mov		[edx + 6], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 320]
		paddd	mm0, mm4
		movq	mm3, [ebx + 328]
		paddd	mm0, mm6
		movq	mm5, [ebx + 336]
		movq	mm2, mm0
		movq	mm7, [ebx + 344]
		psrlq	mm0, 32
		pmaddwd	mm1, [ecx + 160]
		paddd	mm2, mm0
		pmaddwd	mm3, [ecx + 168]
		psrad	mm2, 13
		pmaddwd	mm5, [ecx + 176]
		packssdw	mm2, mm2
		pmaddwd	mm7, [ecx + 184]
		movd	eax, mm2
		mov		[edx + 8], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 384]
		paddd	mm1, mm5
		movq	mm2, [ebx + 392]
		paddd	mm1, mm7
		movq	mm4, [ebx + 400]
		movq	mm3, mm1
		movq	mm6, [ebx + 408]
		psrlq	mm1, 32
		pmaddwd	mm0, [ecx + 192]
		paddd	mm3, mm1
		pmaddwd	mm2, [ecx + 200]
		psrad	mm3, 13
		pmaddwd	mm4, [ecx + 208]
		packssdw	mm3, mm3
		pmaddwd	mm6, [ecx + 216]
		movd	eax, mm3
		mov		[edx + 10], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 448]
		paddd	mm0, mm4
		movq	mm3, [ebx + 456]
		paddd	mm0, mm6
		movq	mm5, [ebx + 464]
		movq	mm2, mm0
		movq	mm7, [ebx + 472]
		psrlq	mm0, 32
		pmaddwd	mm1, [ecx + 224]
		paddd	mm2, mm0
		pmaddwd	mm3, [ecx + 232]
		psrad	mm2, 13
		pmaddwd	mm5, [ecx + 240]
		packssdw	mm2, mm2
		pmaddwd	mm7, [ecx + 248]
		movd	eax, mm2
		mov		[edx + 12], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 512]
		paddd	mm1, mm5
		movq	mm2, [ebx + 520]
		paddd	mm1, mm7
		movq	mm4, [ebx + 528]
		movq	mm3, mm1
		movq	mm6, [ebx + 536]
		psrlq	mm1, 32
		pmaddwd	mm0, [ecx + 256]
		paddd	mm3, mm1
		pmaddwd	mm2, [ecx + 264]
		psrad	mm3, 13
		pmaddwd	mm4, [ecx + 272]
		packssdw	mm3, mm3
		pmaddwd	mm6, [ecx + 280]
		movd	eax, mm3
		mov		[edx + 14], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 576]
		paddd	mm0, mm4
		movq	mm3, [ebx + 584]
		paddd	mm0, mm6
		movq	mm5, [ebx + 592]
		movq	mm2, mm0
		movq	mm7, [ebx + 600]
		psrlq	mm0, 32
		pmaddwd	mm1, [ecx + 288]
		paddd	mm2, mm0
		pmaddwd	mm3, [ecx + 296]
		psrad	mm2, 13
		pmaddwd	mm5, [ecx + 304]
		packssdw	mm2, mm2
		pmaddwd	mm7, [ecx + 312]
		movd	eax, mm2
		mov		[edx + 16], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 640]
		paddd	mm1, mm5
		movq	mm2, [ebx + 648]
		paddd	mm1, mm7
		movq	mm4, [ebx + 656]
		movq	mm3, mm1
		movq	mm6, [ebx + 664]
		psrlq	mm1, 32
		pmaddwd	mm0, [ecx + 320]
		paddd	mm3, mm1
		pmaddwd	mm2, [ecx + 328]
		psrad	mm3, 13
		pmaddwd	mm4, [ecx + 336]
		packssdw	mm3, mm3
		pmaddwd	mm6, [ecx + 344]
		movd	eax, mm3
		mov		[edx + 18], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 704]
		paddd	mm0, mm4
		movq	mm3, [ebx + 712]
		paddd	mm0, mm6
		movq	mm5, [ebx + 720]
		movq	mm2, mm0
		movq	mm7, [ebx + 728]
		psrlq	mm0, 32
		pmaddwd	mm1, [ecx + 352]
		paddd	mm2, mm0
		pmaddwd	mm3, [ecx + 360]
		psrad	mm2, 13
		pmaddwd	mm5, [ecx + 368]
		packssdw	mm2, mm2
		pmaddwd	mm7, [ecx + 376]
		movd	eax, mm2
		mov		[edx + 20], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 768]
		paddd	mm1, mm5
		movq	mm2, [ebx + 776]
		paddd	mm1, mm7
		movq	mm4, [ebx + 784]
		movq	mm3, mm1
		movq	mm6, [ebx + 792]
		psrlq	mm1, 32
		pmaddwd	mm0, [ecx + 384]
		paddd	mm3, mm1
		pmaddwd	mm2, [ecx + 392]
		psrad	mm3, 13
		pmaddwd	mm4, [ecx + 400]
		packssdw	mm3, mm3
		pmaddwd	mm6, [ecx + 408]
		movd	eax, mm3
		mov		[edx + 22], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 832]
		paddd	mm0, mm4
		movq	mm3, [ebx + 840]
		paddd	mm0, mm6
		movq	mm5, [ebx + 848]
		movq	mm2, mm0
		movq	mm7, [ebx + 856]
		psrlq	mm0, 32
		pmaddwd	mm1, [ecx + 416]
		paddd	mm2, mm0
		pmaddwd	mm3, [ecx + 424]
		psrad	mm2, 13
		pmaddwd	mm5, [ecx + 432]
		packssdw	mm2, mm2
		pmaddwd	mm7, [ecx + 440]
		movd	eax, mm2
		mov		[edx + 24], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 896]
		paddd	mm1, mm5
		movq	mm2, [ebx + 904]
		paddd	mm1, mm7
		movq	mm4, [ebx + 912]
		movq	mm3, mm1
		movq	mm6, [ebx + 920]
		psrlq	mm1, 32
		pmaddwd	mm0, [ecx + 448]
		paddd	mm3, mm1
		pmaddwd	mm2, [ecx + 456]
		psrad	mm3, 13
		pmaddwd	mm4, [ecx + 464]
		packssdw	mm3, mm3
		pmaddwd	mm6, [ecx + 472]
		movd	eax, mm3
		mov		[edx + 26], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 960]
		paddd	mm0, mm4
		movq	mm3, [ebx + 968]
		paddd	mm0, mm6
		movq	mm5, [ebx + 976]
		movq	mm2, mm0
		movq	mm7, [ebx + 984]
		psrlq	mm0, 32
		pmaddwd	mm1, [ecx + 480]
		paddd	mm2, mm0
		pmaddwd	mm3, [ecx + 488]
		psrad	mm2, 13
		pmaddwd	mm5, [ecx + 496]
		packssdw	mm2, mm2
		pmaddwd	mm7, [ecx + 504]
		movd	eax, mm2
		mov		[edx + 28], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 1024]
		paddd	mm1, mm5
		movq	mm2, [ebx + 1032]
		paddd	mm1, mm7
		movq	mm4, [ebx + 1040]
		movq	mm3, mm1
		movq	mm6, [ebx + 1048]
		psrlq	mm1, 32
		pmulhw	mm0, [ecx + 512]
		paddd	mm3, mm1
		pmulhw	mm2, [ecx + 520]
		psrad	mm3, 13
		pmulhw	mm4, [ecx + 528]
		packssdw	mm3, mm3
		pmulhw	mm6, [ecx + 536]
		pslld	mm0, 16
		pslld	mm2, 16

		mov		ebx, bo1
		pslld	mm4, 16
		neg		ebx
		pslld	mm6, 16
		movd	eax, mm3
		mov		[edx + 30], ax

		lea		ebx, [ebx*2 + HELPER_decwinMMX + 96]
		movq	mm1, [ebx]
		paddd	mm0, mm2
		movq	mm3, [ebx + 8]
		paddd	mm0, mm4
		movq	mm5, [ebx + 16]
		paddd	mm0, mm6
		movq	mm7, [ebx + 24]
		movq	mm2, mm0
		pmaddwd	mm1, [ecx + 480]
		psrlq	mm2, 32
		pmaddwd	mm3, [ecx + 488]
		paddd	mm0, mm2
		pmaddwd	mm5, [ecx + 496]
		psrad	mm0, 13
		pmaddwd	mm7, [ecx + 504]
		packssdw	mm0, mm0
		movd	eax, mm0
		mov		[edx + 32], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 64]
		paddd	mm1, mm5
		movq	mm2, [ebx + 72]
		paddd	mm1, mm7
		movq	mm4, [ebx + 80]
		movq	mm3, mm1
		movq	mm6, [ebx + 88]
		psrlq	mm3, 32
		pmaddwd	mm0, [ecx + 448]
		paddd	mm1, mm3
		pmaddwd	mm2, [ecx + 456]
		psrad	mm1, 13
		pmaddwd	mm4, [ecx + 464]
		packssdw	mm1, mm1
		pmaddwd	mm6, [ecx + 472]
		movd	eax, mm1
		mov		[edx + 34], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 128]
		paddd	mm0, mm4
		movq	mm3, [ebx + 136]
		paddd	mm0, mm6
		movq	mm5, [ebx + 144]
		movq	mm2, mm0
		movq	mm7, [ebx + 152]
		psrlq	mm2, 32
		pmaddwd	mm1, [ecx + 416]
		paddd	mm0, mm2
		pmaddwd	mm3, [ecx + 424]
		psrad	mm0, 13
		pmaddwd	mm5, [ecx + 432]
		packssdw	mm0, mm0
		pmaddwd	mm7, [ecx + 440]
		movd	eax, mm0
		mov		[edx + 36], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 192]
		paddd	mm1, mm5
		movq	mm2, [ebx + 200]
		paddd	mm1, mm7
		movq	mm4, [ebx + 208]
		movq	mm3, mm1
		movq	mm6, [ebx + 216]
		psrlq	mm3, 32
		pmaddwd	mm0, [ecx + 384]
		paddd	mm1, mm3
		pmaddwd	mm2, [ecx + 392]
		psrad	mm1, 13
		pmaddwd	mm4, [ecx + 400]
		packssdw	mm1, mm1
		pmaddwd	mm6, [ecx + 408]
		movd	eax, mm1
		mov		[edx + 38], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 256]
		paddd	mm0, mm4
		movq	mm3, [ebx + 264]
		paddd	mm0, mm6
		movq	mm5, [ebx + 272]
		movq	mm2, mm0
		movq	mm7, [ebx + 280]
		psrlq	mm2, 32
		pmaddwd	mm1, [ecx + 352]
		paddd	mm0, mm2
		pmaddwd	mm3, [ecx + 360]
		psrad	mm0, 13
		pmaddwd	mm5, [ecx + 368]
		packssdw	mm0, mm0
		pmaddwd	mm7, [ecx + 376]
		movd	eax, mm0
		mov		[edx + 40], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 320]
		paddd	mm1, mm5
		movq	mm2, [ebx + 328]
		paddd	mm1, mm7
		movq	mm4, [ebx + 336]
		movq	mm3, mm1
		movq	mm6, [ebx + 344]
		psrlq	mm3, 32
		pmaddwd	mm0, [ecx + 320]
		paddd	mm1, mm3
		pmaddwd	mm2, [ecx + 328]
		psrad	mm1, 13
		pmaddwd	mm4, [ecx + 336]
		packssdw	mm1, mm1
		pmaddwd	mm6, [ecx + 344]
		movd	eax, mm1
		mov		[edx + 42], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 384]
		paddd	mm0, mm4
		movq	mm3, [ebx + 392]
		paddd	mm0, mm6
		movq	mm5, [ebx + 400]
		movq	mm2, mm0
		movq	mm7, [ebx + 408]
		psrlq	mm2, 32
		pmaddwd	mm1, [ecx + 288]
		paddd	mm0, mm2
		pmaddwd	mm3, [ecx + 296]
		psrad	mm0, 13
		pmaddwd	mm5, [ecx + 304]
		packssdw	mm0, mm0
		pmaddwd	mm7, [ecx + 312]
		movd	eax, mm0
		mov		[edx + 44], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 448]
		paddd	mm1, mm5
		movq	mm2, [ebx + 456]
		paddd	mm1, mm7
		movq	mm4, [ebx + 464]
		movq	mm3, mm1
		movq	mm6, [ebx + 472]
		psrlq	mm3, 32
		pmaddwd	mm0, [ecx + 256]
		paddd	mm1, mm3
		pmaddwd	mm2, [ecx + 264]
		psrad	mm1, 13
		pmaddwd	mm4, [ecx + 272]
		packssdw	mm1, mm1
		pmaddwd	mm6, [ecx + 280]
		movd	eax, mm1
		mov		[edx + 46], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 512]
		paddd	mm0, mm4
		movq	mm3, [ebx + 520]
		paddd	mm0, mm6
		movq	mm5, [ebx + 528]
		movq	mm2, mm0
		movq	mm7, [ebx + 536]
		psrlq	mm2, 32
		pmaddwd	mm1, [ecx + 224]
		paddd	mm0, mm2
		pmaddwd	mm3, [ecx + 232]
		psrad	mm0, 13
		pmaddwd	mm5, [ecx + 240]
		packssdw	mm0, mm0
		pmaddwd	mm7, [ecx + 248]
		movd	eax, mm0
		mov		[edx + 48], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 576]
		paddd	mm1, mm5
		movq	mm2, [ebx + 584]
		paddd	mm1, mm7
		movq	mm4, [ebx + 592]
		movq	mm3, mm1
		movq	mm6, [ebx + 600]
		psrlq	mm3, 32
		pmaddwd	mm0, [ecx + 192]
		paddd	mm1, mm3
		pmaddwd	mm2, [ecx + 200]
		psrad	mm1, 13
		pmaddwd	mm4, [ecx + 208]
		packssdw	mm1, mm1
		pmaddwd	mm6, [ecx + 216]
		movd	eax, mm1
		mov		[edx + 50], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 640]
		paddd	mm0, mm4
		movq	mm3, [ebx + 648]
		paddd	mm0, mm6
		movq	mm5, [ebx + 656]
		movq	mm2, mm0
		movq	mm7, [ebx + 664]
		psrlq	mm2, 32
		pmaddwd	mm1, [ecx + 160]
		paddd	mm0, mm2
		pmaddwd	mm3, [ecx + 168]
		psrad	mm0, 13
		pmaddwd	mm5, [ecx + 176]
		packssdw	mm0, mm0
		pmaddwd	mm7, [ecx + 184]
		movd	eax, mm0
		mov		[edx + 52], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 704]
		paddd	mm1, mm5
		movq	mm2, [ebx + 712]
		paddd	mm1, mm7
		movq	mm4, [ebx + 720]
		movq	mm3, mm1
		movq	mm6, [ebx + 728]
		psrlq	mm3, 32
		pmaddwd	mm0, [ecx + 128]
		paddd	mm1, mm3
		pmaddwd	mm2, [ecx + 136]
		psrad	mm1, 13
		pmaddwd	mm4, [ecx + 144]
		packssdw	mm1, mm1
		pmaddwd	mm6, [ecx + 152]
		movd	eax, mm1
		mov		[edx + 54], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 768]
		paddd	mm0, mm4
		movq	mm3, [ebx + 776]
		paddd	mm0, mm6
		movq	mm5, [ebx + 784]
		movq	mm2, mm0
		movq	mm7, [ebx + 792]
		psrlq	mm2, 32
		pmaddwd	mm1, [ecx + 96]
		paddd	mm0, mm2
		pmaddwd	mm3, [ecx + 104]
		psrad	mm0, 13
		pmaddwd	mm5, [ecx + 112]
		packssdw	mm0, mm0
		pmaddwd	mm7, [ecx + 120]
		movd	eax, mm0
		mov		[edx + 56], ax

		paddd	mm1, mm3
		movq	mm0, [ebx + 832]
		paddd	mm1, mm5
		movq	mm2, [ebx + 840]
		paddd	mm1, mm7
		movq	mm4, [ebx + 848]
		movq	mm3, mm1
		movq	mm6, [ebx + 856]
		psrlq	mm3, 32
		pmaddwd	mm0, [ecx + 64]
		paddd	mm1, mm3
		pmaddwd	mm2, [ecx + 72]
		psrad	mm1, 13
		pmaddwd	mm4, [ecx + 80]
		packssdw	mm1, mm1
		pmaddwd	mm6, [ecx + 88]
		movd	eax, mm1
		mov		[edx + 58], ax

		paddd	mm0, mm2
		movq	mm1, [ebx + 896]
		paddd	mm0, mm4
		movq	mm3, [ebx + 904]
		paddd	mm0, mm6
		movq	mm5, [ebx + 912]
		movq	mm2, mm0
		movq	mm7, [ebx + 920]
		psrlq	mm2, 32
		pmaddwd	mm1, [ecx + 32]
		paddd	mm0, mm2
		pmaddwd	mm3, [ecx + 40]
		psrad	mm0, 13
		pmaddwd	mm5, [ecx + 48]
		packssdw	mm0, mm0
		pmaddwd	mm7, [ecx + 56]
		movd	eax, mm0
		paddd	mm1, mm3

		mov		[edx + 60], ax

		paddd	mm1, mm5
		paddd	mm1, mm7
		movq	mm3, mm1
		psrlq	mm3, 32
		paddd	mm1, mm3
		psrad	mm1, 13
		packssdw	mm1, mm1
		movd	eax, mm1
		mov		[edx + 62], ax
		emms
	}

	for ( i = 0; i < 32; ++i )
	{
		pOut[i] = ( float )tmp[i];
	}
}

static void HELPER_dct64MMX( short *out0, short *out1, short *samples )
{
	__asm
	{
		mov		edx, samples
		lea		eax, [HELPER_int_even16mmx]
		mov		ebx, out0
		mov		ecx, out1
		sub		esp, 32
		movq	mm4, [edx + 56]
		movq	mm5, [edx + 48]
		movq	mm0, mm4
		movq	mm6, [edx + 40]
		movq	mm1, mm5
		movq	mm7, [edx + 32]
		movq	mm2, mm6
		movq	mm3, mm7
		punpckhdq	mm4, mm4
		punpckhdq	mm5, mm5
		punpckhdq	mm6, mm6
		punpckhdq	mm7, mm7
		psrlq	mm4, 16
		punpckldq	mm0, mm0
		psrlq	mm5, 16
		punpckldq	mm1, mm1
		psrlq	mm6, 16
		punpckldq	mm2, mm2
		psrlq	mm7, 16
		punpckldq	mm3, mm3
		psrlq	mm0, 16
		punpckldq	mm4, mm0
		psrlq	mm1, 16
		movq	mm0, [edx]
		punpckldq	mm5, mm1
		movq	mm1, [edx + 8]
		psrlq	mm2, 16
		punpckldq	mm6, mm2
		psrlq	mm3, 16
		movq	mm2, [edx + 16]
		punpckldq	mm7, mm3
		movq	mm3, [edx + 24]
		psubw	mm0, mm4
		movq	[esp], mm0
		psubw	mm1, mm5
		movq	[esp + 8], mm1
		psubw	mm2, mm6
		movq	[esp + 16], mm2
		psubw	mm3, mm7
		movq	[esp + 24], mm3
		movq	mm0, [edx]
		movq	mm1, [edx + 8]
		paddw	mm0, mm4
		movq	mm2, [edx + 16]
		paddw	mm1, mm5
		movq	mm3, [edx + 24]
		paddw	mm2, mm6
		movq	mm4, [eax]
		paddw	mm3, mm7
		movq	mm5, [eax + 8]
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 16]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 24]
		pmaddwd	mm6, mm2
		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 32]
		paddd	mm7, mm5
		movq	mm5, [eax + 40]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		mov		[ebx + 512], dx

		pmaddwd	mm4, mm0
		movq	mm6, [eax + 48]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 56]
		pmaddwd	mm6, mm2
		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 64]
		paddd	mm7, mm5
		movq	mm5, [eax + 72]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 80]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 88]
		pmaddwd	mm6, mm2
		mov		[ebx + 448], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 96]
		paddd	mm7, mm5
		movq	mm5, [eax + 104]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 112]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 120]
		pmaddwd	mm6, mm2
		mov		[ebx + 384], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 128]
		paddd	mm7, mm5
		movq	mm5, [eax + 136]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 144]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 152]
		pmaddwd	mm6, mm2
		mov		[ebx + 320], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 160]
		paddd	mm7, mm5
		movq	mm5, [eax + 168]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 176]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 184]
		pmaddwd	mm6, mm2
		mov		[ebx + 256], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 192]
		paddd	mm7, mm5
		movq	mm5, [eax + 200]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 208]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 216]
		pmaddwd	mm6, mm2
		mov		[ebx + 192], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 224]
		paddd	mm7, mm5
		movq	mm5, [eax + 232]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 240]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 248]
		pmaddwd	mm6, mm2
		mov		[ebx + 128], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 256]
		paddd	mm7, mm5
		movq	mm5, [eax + 264]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 272]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 280]
		pmaddwd	mm6, mm2
		mov		[ebx + 64], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 288]
		paddd	mm7, mm5
		movq	mm5, [eax + 296]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 304]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 312]
		pmaddwd	mm6, mm2
		mov		[ebx], dx

		pmaddwd	mm7, mm3
		mov		[ecx], dx

		paddd	mm6, mm4
		movq	mm4, [eax + 320]
		paddd	mm7, mm5
		movq	mm5, [eax + 328]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 336]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 344]
		pmaddwd	mm6, mm2
		mov		[ecx + 64], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 352]
		paddd	mm7, mm5
		movq	mm5, [eax + 360]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 368]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 376]
		pmaddwd	mm6, mm2
		mov		[ecx + 128], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 384]
		paddd	mm7, mm5
		movq	mm5, [eax + 392]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 400]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 408]
		pmaddwd	mm6, mm2
		mov		[ecx + 192], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 416]
		paddd	mm7, mm5
		movq	mm5, [eax + 424]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 432]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 440]
		pmaddwd	mm6, mm2
		mov		[ecx + 256], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 448]
		paddd	mm7, mm5
		movq	mm5, [eax + 456]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 464]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 472]
		pmaddwd	mm6, mm2
		mov		[ecx + 320], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 480]
		paddd	mm7, mm5
		movq	mm5, [eax + 488]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 496]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 504]
		pmaddwd	mm6, mm2
		mov		[ecx + 384], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		paddd	mm7, mm5
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6

		lea		eax, [HELPER_int_odd16mmx]
		movq	mm0, [esp]
		movq	mm1, [esp + 8]
		movq	mm2, [esp + 16]
		movq	mm3, [esp + 24]
		movq	mm4, [eax]
		movq	mm5, [eax + 8]
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 16]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 24]
		pmaddwd	mm6, mm2
		mov		[ecx + 448], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 32]
		paddd	mm7, mm5
		movq	mm5, [eax + 40]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 48]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 56]
		pmaddwd	mm6, mm2
		mov		[ebx + 480], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 64]
		paddd	mm7, mm5
		movq	mm5, [eax + 72]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 80]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 88]
		pmaddwd	mm6, mm2
		mov		[ebx + 416], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 96]
		paddd	mm7, mm5
		movq	mm5, [eax + 104]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 112]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 120]
		pmaddwd	mm6, mm2
		mov		[ebx + 352], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 128]
		paddd	mm7, mm5
		movq	mm5, [eax + 136]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 144]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 152]
		pmaddwd	mm6, mm2
		mov		[ebx + 288], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 160]
		paddd	mm7, mm5
		movq	mm5, [eax + 168]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 176]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 184]
		pmaddwd	mm6, mm2
		mov		[ebx + 224], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 192]
		paddd	mm7, mm5
		movq	mm5, [eax + 200]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 208]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 216]
		pmaddwd	mm6, mm2
		mov		[ebx + 160], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 224]
		paddd	mm7, mm5
		movq	mm5, [eax + 232]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 240]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 248]
		pmaddwd	mm6, mm2
		mov		[ebx + 96], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 256]
		paddd	mm7, mm5
		movq	mm5, [eax + 264]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 272]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 280]
		pmaddwd	mm6, mm2
		mov		[ebx + 32], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 288]
		paddd	mm7, mm5
		movq	mm5, [eax + 296]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 304]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 312]
		pmaddwd	mm6, mm2
		mov		[ecx + 32], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 320]
		paddd	mm7, mm5
		movq	mm5, [eax + 328]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 336]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 344]
		pmaddwd	mm6, mm2
		mov		[ecx + 96], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 352]
		paddd	mm7, mm5
		movq	mm5, [eax + 360]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 368]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 376]
		pmaddwd	mm6, mm2
		mov		[ecx + 160], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 384]
		paddd	mm7, mm5
		movq	mm5, [eax + 392]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 400]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 408]
		pmaddwd	mm6, mm2
		mov		[ecx + 224], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 416]
		paddd	mm7, mm5
		movq	mm5, [eax + 424]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 432]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 440]
		pmaddwd	mm6, mm2
		mov		[ecx + 288], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 448]
		paddd	mm7, mm5
		movq	mm5, [eax + 456]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 464]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 472]
		pmaddwd	mm6, mm2
		mov		[ecx + 352], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		movq	mm4, [eax + 480]
		paddd	mm7, mm5
		movq	mm5, [eax + 488]
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		pmaddwd	mm4, mm0
		movq	mm6, [eax + 496]
		pmaddwd	mm5, mm1
		movq	mm7, [eax + 504]
		pmaddwd	mm6, mm2
		mov		[ecx + 416], dx

		pmaddwd	mm7, mm3
		paddd	mm6, mm4
		paddd	mm7, mm5
		paddd	mm6, mm7
		movq	mm7, mm6
		psrlq	mm6, 32
		paddd	mm6, mm7
		psrad	mm6, 14
		movd	edx, mm6
		mov		[ecx + 480], dx
		add		esp, 32
	}
}

}
}
}
