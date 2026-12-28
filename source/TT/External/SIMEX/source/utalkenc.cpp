#include <math.h>
#include <stdlib.h>

#include "allocator.h"
#include "utalk.h"

const UTPROFILE utprofile_5to1 = { 10, -8, 64.0f, 1.068f, 0.5f, 0.75f, 0.0f };
const UTPROFILE utprofile_10to1 = { 10, -8, 64.0f, 1.068f, 0.85f, 1.3f, 1.7f };

static int roundtoint( float value );
static void emit( int value, int bits, UTENCODESTATE *state );

void utalkencodeinit( int multipulse, UTPROFILE *profile, char *output, UTENCODESTATE *state )
{
	int threshold, gainindex, stepcode, i;
	if ( multipulse )
		multipulse = 1;
	threshold = profile->threshold;
	if ( threshold > 0 )
		threshold = 0;
	else if ( threshold < -15 )
		threshold = -15;
	gainindex = roundtoint( (float)( profile->gain / 8.0 ) ) - 1;
	if ( gainindex < 0 )
		gainindex = 0;
	else if ( gainindex > 15 )
		gainindex = 15;
	stepcode = roundtoint( (float)( ( profile->gainstep - 1.04 ) * 1000.0 ) );
	if ( stepcode < 0 )
		stepcode = 0;
	else if ( stepcode > 63 )
		stepcode = 63;

	state->output = output;
	state->bytes = 0;
	state->bits = 0;
	state->bitcount = 0;
	state->multipulse = multipulse;
	state->profile.maxpulse = profile->maxpulse;
	state->profile.threshold = threshold;
	state->profile.gain = (float)( ( gainindex + 1 ) * 8.0 );
	state->profile.gainstep = (float)( stepcode * 0.001 + 1.04 );
	state->profile.voicedweight = profile->voicedweight;
	state->profile.unvoicedweight = profile->unvoicedweight;
	state->profile.cutoff = profile->cutoff;
	for ( i = 0; i < 12; ++i )
	{
		state->coefficients[i] = 0.0f;
		state->delay[i] = 0.0f;
	}
	for ( i = 0; i < 324; ++i )
		state->history[i] = 0.0f;
	emit( multipulse, 1, state );
	emit( -threshold, 4, state );
	emit( gainindex, 4, state );
	emit( stepcode, 6, state );
}

static int roundtoint( float value )
{
	if ( value > 0.0 )
		return (int)( value + 0.5 );
	else
		return (int)( value - 0.5 );
}

static void emit( int value, int bits, UTENCODESTATE *state )
{
	state->bits |= value << state->bitcount;
	state->bitcount += bits;
	if ( state->bitcount > 7 )
	{
		state->output[state->bytes++] = (char)state->bits;
		state->bits >>= 8;
		state->bitcount -= 8;
	}
}

static float crosscorrelation( float *x, float *y );
static int bestcorrelation( float *history, float *data, float *work, float *result );
static void autocorrelation( float *data, float *r );
static void schur( float *r, float *coeff );
static void filter( UTENCODESTATE *state, float *data, int count );
static void reftolpc( float *ref, float *lpc );
static void lowpass( float *data, float *error );
static void decimate( float *data, int *parity, float *ratio );
static void emit_voiced( int *pulse, int count, UTENCODESTATE *state );
static void emit_unvoiced( int pulse, UTENCODESTATE *state );

void utalkencode( short *samples, UTENCODESTATE *state )
{
	int lag;
	float mapped, delta[12], *data;
	float ac[13];
	int increment;
	float mag, sign;
	int voiced, parity;
	UTPROFILE *profile;
	int chunk;
	float step;
	float *work, ref[12], energy;
	float lowerror = 0.0f;
	int *values;
	int i, quant;
	float *filtereddata;
	int count;
	float peak, gain;

	voiced = 0;

	work = (float *)Simex::Allocator::Alloc( 545 * sizeof( float ) );
	filtereddata = (float *)Simex::Allocator::Alloc( 432 * sizeof( float ) );
	values = (int *)Simex::Allocator::Alloc( 108 * sizeof( int ) );
	if ( !work || !filtereddata || !values )
	{
		if ( values )
			Simex::Allocator::Free( values );
		if ( filtereddata )
			Simex::Allocator::Free( filtereddata );
		if ( work )
			Simex::Allocator::Free( work );
		return;
	}
	for ( i = 0; i < 432; ++i )
		filtereddata[i] = (float)samples[i];
	profile = &state->profile;
	autocorrelation( filtereddata, ac );
	schur( ac, ref );
	for ( i = 0; i < 12; ++i )
	{
		mag = fabs( ref[i] );
		sign = ref[i] < 0.0 ? -1.0 : 1.0;
		if ( mag < 0.675 )
			mapped = ref[i];
		else if ( mag < 0.95 )
			mapped = (float)( sign * ( 2.0 * mag - 0.675 ) );
		else
			mapped = (float)( sign * ( mag * 8.0 - 6.375 ) );
		quant = roundtoint( (float)( mapped * 31.499 / 1.625 ) );
		if ( i < 4 )
		{
			if ( !i )
				voiced = quant < profile->threshold;
			emit( quant + 32, 6, state );
		}
		else
		{
			if ( quant < -16 )
				quant = -16;
			else if ( quant > 15 )
				quant = 15;
			emit( quant + 16, 5, state );
		}
		mapped = (float)( quant * 1.625 / 31.5 );
		mag = fabs( mapped );
		sign = mapped < 0.0 ? -1.0 : 1.0;
		if ( mag < 0.675 )
			ref[i] = mapped;
		else if ( mag < 1.225 )
			ref[i] = (float)( sign * ( mag * 0.5 + 0.3375 ) );
		else
			ref[i] = (float)( sign * ( mag * 0.125 + 0.796875 ) );
		delta[i] = (float)( ( ref[i] - state->coefficients[i] ) * 0.25 );
	}

	for ( i = 0; i < 12; ++i )
		state->coefficients[i] += delta[i];
	filter( state, filtereddata, 12 );
	for ( i = 0; i < 12; ++i )
		state->coefficients[i] += delta[i];
	filter( state, filtereddata + 12, 12 );
	for ( i = 0; i < 12; ++i )
		state->coefficients[i] += delta[i];
	filter( state, filtereddata + 24, 12 );
	for ( i = 0; i < 12; ++i )
		state->coefficients[i] += delta[i];
	filter( state, filtereddata + 36, 396 );

	if ( !voiced )
	{
		count = 0;
		for ( i = 1; i < 432; ++i )
		{
			if ( filtereddata[i - 1] * filtereddata[i] > 0.0 )
			{
				if ( ++count > 2 )
					filtereddata[i] *= 0.001;
			}
			else
				count = 0;
		}
	}

	data = filtereddata;
	for ( chunk = 0; chunk < 4; ++chunk )
	{
		lag = bestcorrelation( state->history, data, work, &peak );
		emit( lag, 8, state );
		energy = crosscorrelation( &state->history[216 - lag], &state->history[216 - lag] );
		if ( energy > 0.0 )
			gain = peak / energy;
		else
			gain = 1.0f;
		if ( gain > 1.0 )
			gain = 1.0f;
		else if ( gain < 0.0 )
			gain = 0.0f;
		quant = roundtoint( (float)( gain * 15.0 ) );
		emit( quant, 4, state );
		gain = (float)( quant / 15.0 );
		for ( i = 0; i < 108; ++i )
			data[i] -= gain * state->history[216 - lag + i];

		if ( state->multipulse == 1 )
		{
			decimate( data, &parity, &lowerror );
			increment = 2;
		}
		else
		{
			parity = 0;
			increment = 1;
		}
		energy = crosscorrelation( data, data );
		if ( voiced )
			step = profile->voicedweight * sqrt( energy / 108.0f );
		else
			step = profile->unvoicedweight * sqrt( energy / 108.0f );
		if ( step < profile->gain )
			step = profile->gain;
		quant = roundtoint( (float)( log( step / profile->gain ) / log( profile->gainstep ) ) );
		if ( quant > 63 )
			quant = 63;
		emit( quant, 6, state );
		step = profile->gain * pow( profile->gainstep, quant );
		if ( state->multipulse == 1 )
		{
			emit( parity, 1, state );
			emit( lowerror < profile->cutoff ? 1 : 0, 1, state );
		}
		if ( voiced )
		{
			count = 0;
			for ( i = parity; i < 108; i += increment )
			{
				quant = roundtoint( data[i] / step );
				if ( abs( quant ) > profile->maxpulse )
					quant = quant > 0 ? profile->maxpulse : -profile->maxpulse;
				values[count++] = quant;
				data[i] = quant * step;
			}
			emit_voiced( values, count, state );
		}
		else
		{
			for ( i = parity; i < 108; i += increment )
			{
				quant = roundtoint( (float)( data[i] * 0.5 / step ) );
				if ( abs( quant ) > 1 )
					quant = quant > 0 ? 1 : -1;
				emit_unvoiced( quant, state );
				data[i] = (float)( 2.0 * step * quant );
			}
		}
		if ( state->multipulse == 1 && lowerror >= profile->cutoff )
		{
			lowpass( data, &energy );
			for ( i = 0; i < 108; ++i )
				data[i] *= 0.5;
		}
		for ( i = 0; i < 108; ++i )
			data[i] += gain * state->history[216 - lag + i];
		for ( i = 0; i < 216; ++i )
			state->history[i] = state->history[i + 108];
		for ( i = 0; i < 108; ++i )
			state->history[i + 216] = data[i];
		data += 108;
	}
	Simex::Allocator::Free( values );
	Simex::Allocator::Free( filtereddata );
	Simex::Allocator::Free( work );
}

static float crosscorrelation( float *x, float *y )
{
	int i;
	double sum = 0.0;
	for ( i = 0; i < 108; ++i )
		sum += x[i] * y[i];
	return (float)sum;
}

static int bestcorrelation( float *history, float *data, float *work, float *result )
{
	int lag = 0, j;
	float best = crosscorrelation( &history[216], data );
	float corr;
	for ( j = 1; j <= 216; ++j )
	{
		corr = crosscorrelation( &history[216 - j], data );
		if ( corr > best )
		{
			best = corr;
			lag = j;
		}
	}
	*result = best;
	return lag;
}

static void autocorrelation( float *data, float *r )
{
	int i, j;
	double sum;
	for ( i = 0; i <= 12; ++i )
	{
		sum = 0.0;
		for ( j = i; j < 432; ++j )
			sum += data[j] * data[j - i];
		r[i] = (float)sum;
	}
}

static void schur( float *r, float *coeff )
{
	int i, j;
	double energy, error;
	double work[2][12];
	if ( ( energy = r[0] ) == 0.0 )
	{
		for ( i = 0; i < 12; ++i )
			coeff[i] = 0.0f;
		return;
	}
	for ( i = 0; i < 12; ++i )
	{
		work[0][i] = work[1][i] = r[i + 1];
	}
	i = 0;
	for ( ;; )
	{
		coeff[i] = (float)( error = -work[1][0] / energy );
		energy += work[1][0] * error;
		if ( ++i >= 12 )
			break;
		for ( j = 0; j < 12 - i; ++j )
		{
			work[1][j] = work[1][j + 1] + error * work[0][j];
			work[0][j] += work[1][j + 1] * error;
		}
	}
}

static void filter( UTENCODESTATE *state, float *data, int count )
{
	int i, j;
	double sum;
	float lpc[12];
	reftolpc( state->coefficients, lpc );
	for ( i = 0; i < count; ++i )
	{
		sum = data[i];
		for ( j = 0; j < 12; ++j )
			sum -= lpc[j] * state->delay[j];
		for ( j = 11; j > 0; --j )
			state->delay[j] = state->delay[j - 1];
		state->delay[0] = data[i];
		data[i] = (float)sum;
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

static void lowpass( float *data, float *error )
{
	int i;
	float buffer[108 + 10];
	double source;
	for ( i = 0; i < 5; ++i )
		buffer[i] = 0.0f;
	for ( i = 0; i < 108; ++i )
		buffer[i + 5] = data[i];
	for ( i = 0; i < 5; ++i )
		buffer[i + 113] = 0.0f;
	*error = 0.0f;
	for ( i = 0; i < 108; ++i )
	{
		source = data[i];
		data[i] += (float)( ( buffer[i + 4] + buffer[i + 6] ) * 0.59738597
			+ ( buffer[i + 2] + buffer[i + 8] ) * -0.11459156
			+ ( buffer[i] + buffer[i + 10] ) * 0.01803268 );
		source -= data[i] * 0.5;
		*error += (float)( source * source );
	}
}

static void decimate( float *data, int *parity, float *ratio )
{
	double evenpower, oddpower;
	int i;
	float work[108], error, filtererror;
	lowpass( data, &error );
	evenpower = 0.0;
	oddpower = 0.0;
	for ( i = 0; i < 108; i += 2 )
	{
		evenpower += data[i] * data[i];
		oddpower += data[i + 1] * data[i + 1];
	}
	if ( evenpower > oddpower )
		*parity = 0;
	else
		*parity = 1;
	for ( i = 1 - *parity; i < 108; i += 2 )
		data[i] = 0.0f;
	for ( i = 0; i < 108; ++i )
		work[i] = data[i];
	lowpass( work, &filtererror );
	if ( error > 0.0 )
		*ratio = filtererror / error;
	else
		*ratio = 1.0f;
}

static void emit_voiced( int *pulse, int count, UTENCODESTATE *state )
{
	int i, j, run, magnitude, code, sgn, zeroes;
	code = 0;
	zeroes = 0;

#define EMIT_ZEROS() \
	while ( zeroes > 0 ) \
	{ \
		run = zeroes; \
		if ( run < 7 ) \
		{ \
			for ( j = 0; j < run; ++j ) \
				emit( 0, 2, state ); \
		} \
		else \
		{ \
			if ( run > 70 ) \
				run = 70; \
			if ( !code ) \
				emit( 255, 8, state ); \
			else \
				emit( 127, 7, state ); \
			emit( run - 7, 6, state ); \
		} \
		code = 0; \
		zeroes -= run; \
	}

#define EMIT_MAGNITUDE() \
	sgn = ( pulse[i] > 0 ) ? 1 : -1; \
	magnitude = abs( pulse[i] ); \
	if ( magnitude > 6 ) \
	{ \
		emit( 31, 6, state ); \
		magnitude -= 5; \
	} \
	for ( j = 2; j < magnitude; ++j ) \
		emit( 1, 1, state ); \
	if ( sgn == -1 ) \
		emit( 0, 2, state ); \
	else \
		emit( 2, 2, state )

	for ( i = 0; i < count; ++i )
	{
		if ( !pulse[i] )
			++zeroes;
		else
		{
			EMIT_ZEROS();
			if ( !code )
			{
				switch ( pulse[i] )
				{
				case -1:
					emit( 2, 2, state );
					break;
				case 1:
					emit( 1, 2, state );
					break;
				default:
					emit( 3, 2, state );
					EMIT_MAGNITUDE();
					code = 1;
				}
			}
			else
			{
				switch ( pulse[i] )
				{
				case -1:
					emit( 2, 3, state );
					code = 0;
					break;
				case 1:
					emit( 6, 3, state );
					code = 0;
					break;
				default:
					emit( 1, 1, state );
					EMIT_MAGNITUDE();
				}
			}
		}
	}
	EMIT_ZEROS();
#undef EMIT_MAGNITUDE
#undef EMIT_ZEROS
}

static void emit_unvoiced( int pulse, UTENCODESTATE *state )
{
	switch ( pulse )
	{
	case 0:
		emit( 0, 1, state );
		break;
	case -1:
		emit( 1, 2, state );
		break;
	case 1:
		emit( 3, 2, state );
	}
}
