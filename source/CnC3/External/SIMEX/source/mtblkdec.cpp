#include "coda.h"

namespace SIMEX
{

void *CMTBLKDec::operator new( unsigned int size )
{
	return CODANew( size );
}

void CMTBLKDec::operator delete( void *p )
{
	CODADelete( p );
}

static unsigned int bitmask[9] = { 0, 1, 3, 7, 15, 31, 63, 127, 255 };

static float coeff_table[64] =
{
	0.000000f, -0.996776f, -0.990327f, -0.983879f, -0.977431f, -0.970982f,
	-0.964534f, -0.958085f, -0.951637f, -0.930754f, -0.904960f, -0.879167f,
	-0.853373f, -0.827579f, -0.801786f, -0.775992f, -0.750198f, -0.724405f,
	-0.698611f, -0.670635f, -0.619048f, -0.567460f, -0.515873f, -0.464286f,
	-0.412698f, -0.361111f, -0.309524f, -0.257937f, -0.206349f, -0.154762f,
	-0.103175f, -0.051587f, 0.000000f, 0.051587f, 0.103175f, 0.154762f,
	0.206349f, 0.257937f, 0.309524f, 0.361111f, 0.412698f, 0.464286f,
	0.515873f, 0.567460f, 0.619048f, 0.670635f, 0.698611f, 0.724405f,
	0.750198f, 0.775992f, 0.801786f, 0.827579f, 0.853373f, 0.879167f,
	0.904960f, 0.930754f, 0.951637f, 0.958085f, 0.964534f, 0.970982f,
	0.977431f, 0.983879f, 0.990327f, 0.996776f
};

static unsigned char index_table[2][256] =
{
	{
		4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
		4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 21,
		4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
		4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 25,
		4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
		4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 22,
		4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
		4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 0,
		4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
		4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 21,
		4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
		4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 26,
		4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
		4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 22,
		4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
		4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 2
	},
	{
		4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
		4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 27,
		4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
		4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 1,
		4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
		4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 28,
		4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
		4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 3,
		4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
		4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 27,
		4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
		4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 1,
		4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
		4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 28,
		4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
		4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 3
	}
};

static struct
{
	int table;
	int bits;
	float sample;
} decode_table[] =
{
	{ 1, 8, 0.0f }, { 1, 7, 0.0f }, { 0, 8, 0.0f }, { 0, 7, 0.0f },
	{ 0, 2, 0.0f }, { 0, 2, -1.0f }, { 0, 2, 1.0f }, { 0, 3, -1.0f },
	{ 0, 3, 1.0f }, { 1, 4, -2.0f }, { 1, 4, 2.0f }, { 1, 3, -2.0f },
	{ 1, 3, 2.0f }, { 1, 5, -3.0f }, { 1, 5, 3.0f }, { 1, 4, -3.0f },
	{ 1, 4, 3.0f }, { 1, 6, -4.0f }, { 1, 6, 4.0f }, { 1, 5, -4.0f },
	{ 1, 5, 4.0f }, { 1, 7, -5.0f }, { 1, 7, 5.0f }, { 1, 6, -5.0f },
	{ 1, 6, 5.0f }, { 1, 8, -6.0f }, { 1, 8, 6.0f }, { 1, 7, -6.0f },
	{ 1, 7, 6.0f }
};

static unsigned int getbits( UTALKSTATE_CODA *state, int bits );

void discardbits( UTALKSTATE_CODA *state, int bits )
{
	state->shiftreg >>= bits;
	state->bitcount -= bits;
	if ( state->bitcount < 8 )
	{
		state->shiftreg |= *state->dataptr++ << state->bitcount;
		state->bitcount += 8;
	}
}

void readsamples( UTALKSTATE_CODA *state, int mode, float *samples, int stride )
{
	int length = 108;
	int context, run, entry, magnitude, index, i;
	if ( mode )
	{
		context = 0;
		index = 0;
		do
		{
			entry = index_table[context][state->shiftreg & 255];
			context = decode_table[entry].table;
			discardbits( state, decode_table[entry].bits );
			if ( entry > 3 )
			{
				samples[index] = decode_table[entry].sample;
				index += stride;
			}
			else if ( entry > 1 )
			{
				run = getbits( state, 6 ) + 7;
				if ( index + stride * run > 108 )
					run = ( 108 - index ) / stride;
				for ( i = 0; i < run; ++i )
				{
					samples[index] = 0.0f;
					index += stride;
				}
			}
			else
			{
				magnitude = 7;
				while ( getbits( state, 1 ) == 1 )
					++magnitude;
				if ( getbits( state, 1 ) == 1 )
					samples[index] = (float)magnitude;
				else
					samples[index] = (float)-magnitude;
				index += stride;
			}
		}
		while ( index < 108 );
	}
	else
	{
		for ( i = 0; i < length; i += stride )
		{
			index = state->shiftreg & 3;
			if ( index == 1 )
			{
				samples[i] = -2.0f;
				discardbits( state, 2 );
			}
			else if ( index == 3 )
			{
				samples[i] = 2.0f;
				discardbits( state, 2 );
			}
			else
			{
				samples[i] = 0.0f;
				discardbits( state, 1 );
			}
		}
	}
}

static unsigned int getbits( UTALKSTATE_CODA *state, int bits )
{
	unsigned int value = state->shiftreg & bitmask[bits];
	state->shiftreg >>= bits;
	state->bitcount -= bits;
	if ( state->bitcount < 8 )
	{
		state->shiftreg |= *state->dataptr++ << state->bitcount;
		state->bitcount += 8;
	}
	return value;
}

void CMTBLKDec::initmut( unsigned char *data, UTALKSTATE_CODA *state, int init )
{
	float gain;
	int i;
	state->bitcount = 8;
	state->dataptr = data + 1;
	state->shiftreg = state->dataptr[-1];
	if ( init )
	{
		state->mode = getbits( state, 1 );
		state->voicing_threshold = 32 - getbits( state, 4 );
		state->stepval[0] = ( getbits( state, 4 ) + 1 ) * 8.0f;
		gain = getbits( state, 6 ) * 0.001f + 1.04f;
		for ( i = 1; i < 64; ++i )
			state->stepval[i] = state->stepval[i - 1] * gain;
		for ( i = 0; i < 12; ++i )
		{
			state->coeff[i] = 0.0f;
			state->output[i] = 0.0f;
		}
		for ( i = 0; i < 324; ++i )
			state->history[i] = 0.0f;
	}
}

static void interpolate( float *samples );
static void filter( UTALKSTATE_CODA *state, int offset, int count );
static void reftolpc( float *ref, float *lpc );

void decodemut( UTALKSTATE_CODA *state )
{
	int coeffcode;
	float delta[12], volume;
	int voiced, parity, chunk, nointerp, data_pos;
	float prediction;
	int pitch, i;
	float excitationbuf[118];

	coeffcode = getbits( state, 6 );
	voiced = coeffcode < state->voicing_threshold;
	delta[0] = ( coeff_table[coeffcode] - state->coeff[0] ) * 0.25f;
	for ( i = 1; i < 4; ++i )
		delta[i] = ( coeff_table[getbits( state, 6 )] - state->coeff[i] ) * 0.25f;
	for ( i = 4; i < 12; ++i )
		delta[i] = ( coeff_table[getbits( state, 5 ) + 16] - state->coeff[i] ) * 0.25f;

	for ( chunk = 0; chunk < 4; ++chunk )
	{
		pitch = 108 * ( chunk + 2 ) - getbits( state, 8 );
		prediction = getbits( state, 4 ) * ( 1.0f / 15.0f );
		volume = state->stepval[getbits( state, 6 )];
		if ( !state->mode )
			readsamples( state, voiced, &excitationbuf[5], 1 );
		else
		{
			parity = getbits( state, 1 );
			nointerp = getbits( state, 1 );
			readsamples( state, voiced, &excitationbuf[5 + parity], 2 );
			if ( nointerp )
			{
				for ( i = 0; i < 108; i += 2 )
					excitationbuf[i + 6 - parity] = 0.0f;
			}
			else
			{
				for ( i = 0; i < 5; ++i )
					excitationbuf[i] = 0.0f;
				for ( i = 113; i < 118; ++i )
					excitationbuf[i] = 0.0f;
				interpolate( &excitationbuf[6] - parity );
				volume *= 0.5f;
			}
		}

		data_pos = chunk * 108;
		for ( i = 0; i < 108; ++i )
			state->data[data_pos + i] = prediction * state->history[pitch + i] + volume * excitationbuf[i + 5];
	}
	Coda::gpMemCpy( state->history, &state->data[108], sizeof( state->history ) );

	for ( i = 0; i < 12; ++i )
		state->coeff[i] += delta[i];
	filter( state, 0, 1 );
	for ( i = 0; i < 12; ++i )
		state->coeff[i] += delta[i];
	filter( state, 12, 1 );
	for ( i = 0; i < 12; ++i )
		state->coeff[i] += delta[i];
	filter( state, 24, 1 );
	for ( i = 0; i < 12; ++i )
		state->coeff[i] += delta[i];
	filter( state, 36, 33 );
}

static void interpolate( float *samples )
{
	for ( int i = 0; i < 108; i += 2 )
	{
		samples[i] = ( samples[i - 1] + samples[i + 1] ) * 0.59738594f
			+ ( samples[i - 3] + samples[i + 3] ) * -0.11459156f
			+ ( samples[i - 5] + samples[i + 5] ) * 0.018032679f;
	}
}

static void filter( UTALKSTATE_CODA *state, int offset, int count )
{
	int i;
	float lpc[12];
	float *data = &state->data[offset];
	reftolpc( state->coeff, lpc );
	for ( i = 0; i < count; ++i )
	{
#define FILTER_SAMPLE( n ) \
		state->output[11 - n] = data[n] \
			+ lpc[0] * state->output[( 12 - n ) % 12] \
			+ lpc[1] * state->output[( 13 - n ) % 12] \
			+ lpc[2] * state->output[( 14 - n ) % 12] \
			+ lpc[3] * state->output[( 15 - n ) % 12] \
			+ lpc[4] * state->output[( 16 - n ) % 12] \
			+ lpc[5] * state->output[( 17 - n ) % 12] \
			+ lpc[6] * state->output[( 18 - n ) % 12] \
			+ lpc[7] * state->output[( 19 - n ) % 12] \
			+ lpc[8] * state->output[( 20 - n ) % 12] \
			+ lpc[9] * state->output[( 21 - n ) % 12] \
			+ lpc[10] * state->output[( 22 - n ) % 12] \
			+ lpc[11] * state->output[( 23 - n ) % 12]; \
		data[n] = state->output[11 - n]

		FILTER_SAMPLE( 0 );
		FILTER_SAMPLE( 1 );
		FILTER_SAMPLE( 2 );
		FILTER_SAMPLE( 3 );
		FILTER_SAMPLE( 4 );
		FILTER_SAMPLE( 5 );
		FILTER_SAMPLE( 6 );
		FILTER_SAMPLE( 7 );
		FILTER_SAMPLE( 8 );
		FILTER_SAMPLE( 9 );
		FILTER_SAMPLE( 10 );
		FILTER_SAMPLE( 11 );
#undef FILTER_SAMPLE
		data += 12;
	}
}

static void reftolpc( float *ref, float *lpc )
{
	int i, j;
	float delay[12], sum, h[12];
	for ( i = 10; i >= 0; --i )
		delay[i + 1] = ref[i];
	delay[0] = 1.0f;
	for ( j = 0; j < 12; ++j )
	{
		sum = -ref[11] * delay[11];
		for ( i = 10; i >= 0; --i )
		{
			sum -= ref[i] * delay[i];
			delay[i + 1] = ref[i] * sum + delay[i];
		}
		delay[0] = sum;
		h[j] = sum;
		for ( i = 0; i < j; ++i )
			sum -= lpc[i] * h[j - i - 1];
		lpc[j] = sum;
	}
}

CMTBLKDec::CMTBLKDec()
{
	mbufframes = 0;
	mRemainingSamples = 0;
	mSampleDataSize = 0;
	mRawframes = 0;
	mOffset = 0;
	mdoWholeInit = 0;
	mHasPCMData = 0;
	mCodecVersion = 1;
}

int CMTBLKDec::Feed( void *data, int size, int samples )
{
	if ( !data )
		return -1;
	if ( mRemainingSamples )
		return -1;
	else
		mRemainingSamples = samples;
	mSampleDataSize = size;
	mbufframes = 0;
	mpSrc = (unsigned char *)data;
	if ( mCodecVersion == 1 )
	{
		if ( *mpSrc == 0xee )
			mHasPCMData = 1;
		else
			mHasPCMData = 0;
		initmut( (unsigned char *)data + 1, &mutstate, mdoWholeInit );
	}
	else
		initmut( (unsigned char *)data, &mutstate, mdoWholeInit );
	return 0;
}

int CMTBLKDec::Decode( short *dest[], int samples )
{
	float *src;
	short rawpcm;
	int decodedframes;
	short *pcmsrc;
	int remain, i, count = mbufframes;
	if ( !mRemainingSamples )
		return 0;
	mpDst = dest[0];
	decodedframes = samples < mRemainingSamples ? samples : mRemainingSamples;
	remain = decodedframes;
	while ( remain > 0 )
	{
		if ( remain < count )
			count = remain;
		src = &mutstate.data[432 - mbufframes];
		for ( i = 0; i < count; ++i )
		{
			if ( *src >= 32767.0f )
				*mpDst = 32767;
			else if ( *src <= -32768.0f )
				*mpDst = -32768;
			else
				*mpDst = (short)*src;
			++mpDst;
			++src;
		}
		remain -= count;
		mbufframes -= count;
		if ( remain > 0 )
		{
			decodemut( &mutstate );
			mbufframes = 432;
			count = 432;
			if ( mCodecVersion == 1 )
			{
				mpSrc = mutstate.dataptr - 1;
				pcmsrc = (short *)mpSrc;
				if ( mHasPCMData )
				{
					ReadSample( mOffset, *pcmsrc, 1 );
					++pcmsrc;
					ReadSample( mRawframes, *pcmsrc, 1 );
					++pcmsrc;
					if ( mOffset < 0 || mOffset > 432 || mRawframes < 0 || mRawframes > 432 - mOffset )
						return -1;
					mutstate.dataptr = mpSrc + mRawframes * 2 + 4;
					mpSrc = mutstate.dataptr++;
					src = &mutstate.data[mOffset];
					for ( i = 0; i < mRawframes; ++i )
					{
						ReadSample( rawpcm, *pcmsrc, 1 );
						*src++ = (float)rawpcm;
						++pcmsrc;
					}
					mHasPCMData = 0;
				}
				if ( *mpSrc == 0xee )
					mHasPCMData = 1;
				mutstate.bitcount = 8;
				mutstate.shiftreg = *mutstate.dataptr++;
			}
		}
	}
	mRemainingSamples -= decodedframes;
	return decodedframes;
}

MTFSTATE CMTBLKDec::GetState()
{
	MTFSTATE state;
	state.shiftreg = mutstate.shiftreg;
	state.doWholeInit = mdoWholeInit;
	state.bufframes = mbufframes;
	return state;
}

void CMTBLKDec::SetState( MTFSTATE *state, int skip )
{
	mutstate.shiftreg = state->shiftreg;
	mdoWholeInit = state->doWholeInit;
	mbufframes = state->bufframes;
}

void CMTBLKDec::SetCodecVersion( int version )
{
	mCodecVersion = version;
}

}
