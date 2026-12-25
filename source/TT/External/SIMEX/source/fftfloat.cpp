#include <math.h>

#include "allocator.h"

#include "fftfloat.h"

static unsigned int ReverseBits( unsigned int value, unsigned int bits );

CFftFloat::CFftFloat( unsigned int order )
{
	unsigned int size = 1 << order;
	this->order = order;
	real = (float *)Simex::Allocator::Alloc( size * sizeof( float ) );
	imag = (float *)Simex::Allocator::Alloc( size * sizeof( float ) );
}

CFftFloat::~CFftFloat()
{
	Simex::Allocator::Free( real );
	Simex::Allocator::Free( imag );
}

void CFftFloat::DoFft( unsigned int order, int inverse )
{
	unsigned int half, i, n;
	unsigned int size = 1 << order;
	unsigned int width;
	double angleNumerator = -2.0 * 3.14159265358979323846;
	float phasei, phaser;
	float sine;
	float imStep, reStep;
	double rad;
	float hold;
	unsigned int k;
	float xr, deltar;
	float xi;
	unsigned int lower;
	float deltai;
	float normScale;

	if ( inverse == 1 )
		angleNumerator = -angleNumerator;

	for ( i = 0; i < size; ++i )
	{
		k = ReverseBits( i, order );
		if ( k > i )
		{
			hold = real[i];
			real[i] = real[k];
			real[k] = hold;
			hold = imag[i];
			imag[i] = imag[k];
			imag[k] = hold;
		}
	}

	half = 1;
	for ( width = 2; width <= size; width <<= 1 )
	{
		rad = angleNumerator / width;
		sine = sin( 0.5 * rad );
		reStep = (float)( -2.0 * sine * sine );
		imStep = (float)sin( rad );
		for ( i = 0; i < size; i += width )
		{
			phaser = 1.0f;
			phasei = 0.0f;
			for ( k = i, n = 0; n < half; ++k, ++n )
			{
				lower = k + half;
				xr = phaser * real[lower] - phasei * imag[lower];
				xi = phaser * imag[lower] + phasei * real[lower];
				real[lower] = real[k] - xr;
				imag[lower] = imag[k] - xi;
				real[k] += xr;
				imag[k] += xi;
				deltar = reStep * phaser - imStep * phasei;
				deltai = reStep * phasei + imStep * phaser;
				phaser += deltar;
				phasei += deltai;
			}
		}
		half = width;
	}
	if ( inverse == 1 )
	{
		normScale = (float)size;
		normScale = (float)( 1.0 / normScale );
		for ( i = 0; i < size; ++i )
		{
			real[i] *= normScale;
			imag[i] *= normScale;
		}
	}
}

static unsigned int reverseTable[256] =
{
	  0, 128,  64, 192,  32, 160,  96, 224,  16, 144,  80, 208,  48, 176, 112, 240,
	  8, 136,  72, 200,  40, 168, 104, 232,  24, 152,  88, 216,  56, 184, 120, 248,
	  4, 132,  68, 196,  36, 164, 100, 228,  20, 148,  84, 212,  52, 180, 116, 244,
	 12, 140,  76, 204,  44, 172, 108, 236,  28, 156,  92, 220,  60, 188, 124, 252,
	  2, 130,  66, 194,  34, 162,  98, 226,  18, 146,  82, 210,  50, 178, 114, 242,
	 10, 138,  74, 202,  42, 170, 106, 234,  26, 154,  90, 218,  58, 186, 122, 250,
	  6, 134,  70, 198,  38, 166, 102, 230,  22, 150,  86, 214,  54, 182, 118, 246,
	 14, 142,  78, 206,  46, 174, 110, 238,  30, 158,  94, 222,  62, 190, 126, 254,
	  1, 129,  65, 193,  33, 161,  97, 225,  17, 145,  81, 209,  49, 177, 113, 241,
	  9, 137,  73, 201,  41, 169, 105, 233,  25, 153,  89, 217,  57, 185, 121, 249,
	  5, 133,  69, 197,  37, 165, 101, 229,  21, 149,  85, 213,  53, 181, 117, 245,
	 13, 141,  77, 205,  45, 173, 109, 237,  29, 157,  93, 221,  61, 189, 125, 253,
	  3, 131,  67, 195,  35, 163,  99, 227,  19, 147,  83, 211,  51, 179, 115, 243,
	 11, 139,  75, 203,  43, 171, 107, 235,  27, 155,  91, 219,  59, 187, 123, 251,
	  7, 135,  71, 199,  39, 167, 103, 231,  23, 151,  87, 215,  55, 183, 119, 247,
	 15, 143,  79, 207,  47, 175, 111, 239,  31, 159,  95, 223,  63, 191, 127, 255
};

static unsigned int ReverseBits( unsigned int value, unsigned int bits )
{
	return ( ( reverseTable[value & 255] << 8 ) | reverseTable[value >> 8] ) >> ( 16 - bits );
}
