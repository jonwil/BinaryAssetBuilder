#include "simexi.h"

static int stepsizes[89] =
{
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
	34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
	157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
	598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707,
	1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
	5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635,
	13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

static int indexdeltas[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static int dviencodedelta( int step, int delta );
static int dvidecodedelta( int step, int code );

int sencodedvi( int sample, SCOMPSTATE *state )
{
	int value = state->history1;
	int stepindex = state->stepindex;
	int stepsize = stepsizes[stepindex];
	int diff = sample - value;
	if ( diff < -32768 )
		diff = -32768;
	else if ( diff > 32767 )
		diff = 32767;
	int code = dviencodedelta( stepsize, diff );
	value += dvidecodedelta( stepsize, code );
	if ( value < -32768 )
		value = -32768;
	else if ( value > 32767 )
		value = 32767;
	stepindex += indexdeltas[code & 7];
	if ( stepindex < 0 )
		stepindex = 0;
	else if ( stepindex > 88 )
		stepindex = 88;
	state->history1 = value;
	state->stepindex = stepindex;
	return code;
}

static int dviencodedelta( int step, int delta )
{
	int code = 0;
	if ( delta < 0 )
	{
		code = 8;
		delta = -delta;
	}
	if ( delta >= step )
	{
		code |= 4;
		delta -= step;
	}
	step >>= 1;
	if ( delta >= step )
	{
		code |= 2;
		delta -= step;
	}
	step >>= 1;
	if ( delta >= step )
		code |= 1;
	return code;
}

static int dvidecodedelta( int step, int code )
{
	int delta = 0;
	if ( code & 4 )
		delta = step;
	step >>= 1;
	if ( code & 2 )
		delta += step;
	step >>= 1;
	if ( code & 1 )
		delta += step;
	step >>= 1;
	delta += step;
	if ( code & 8 )
		delta = -delta;
	return delta;
}

int sdecodedvi( int code, SCOMPSTATE *state )
{
	int value = state->history1;
	int stepindex = state->stepindex;
	value += dvidecodedelta( stepsizes[stepindex], code );
	if ( value < -32768 )
		value = -32768;
	else if ( value > 32767 )
		value = 32767;
	stepindex += indexdeltas[code & 7];
	if ( stepindex < 0 )
		stepindex = 0;
	else if ( stepindex > 88 )
		stepindex = 88;
	state->history1 = value;
	state->stepindex = stepindex;
	return state->history1;
}
