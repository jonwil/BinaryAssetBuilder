#include <simex.h>

float fcoeff[5][2] =
{
	{ 0.0f, 0.0f },
	{ -60.0f / 64.0f, 0.0f },
	{ -115.0f / 64.0f, 52.0f / 64.0f },
	{ -98.0f / 64.0f, 55.0f / 64.0f },
	{ -122.0f / 64.0f, 60.0f / 64.0f }
};

int sencodebrrblock( short *src, unsigned char *dest, int *history1, int *history2, double *error1, double *error2, int format, int mask )
{
	double newerror;
	int shift, j;
	double minerror = 1.0e21;
	short clipped[28];
	double amp;
	int prev1 = 0, prev2 = 0;
	short upper;
	double residuals[5][28], residual;
	int output;
	short min;
	int scaled;
	double errors[5];
	int i;
	double sample;
	int predictor = 0;

	if ( format == SIMEX_EAXA_BLK )
	{
		upper = 30000;
		min = -30000;
	}
	else
	{
		upper = 30719;
		min = -30720;
	}
	for ( i = 0; i < 28; ++i )
	{
		if ( src[i] > upper )
			clipped[i] = upper;
		else if ( src[i] < min )
			clipped[i] = min;
		else
			clipped[i] = src[i];
	}

	for ( j = 0; j < 5; ++j )
	{
		if ( mask & ( 1 << j ) )
		{
			prev1 = *history1;
			prev2 = *history2;
			errors[j] = 0.0;
			for ( i = 0; i < 28; ++i )
			{
				sample = clipped[i];
				sample += prev1 * fcoeff[j][0] + prev2 * fcoeff[j][1];
				residuals[j][i] = sample;
				amp = sample > 0.0 ? sample : -sample;
				if ( amp > errors[j] )
					errors[j] = amp;
				prev2 = prev1;
				prev1 = clipped[i];
			}
			if ( errors[j] < minerror )
			{
				minerror = errors[j];
				predictor = j;
			}
			if ( !j && errors[0] <= 7.0 )
			{
				predictor = 0;
				break;
			}
		}
	}
	*history1 = prev1;
	*history2 = prev2;
	// SDK bug: An empty filter mask leaves the predictor's error and residuals uninitialised.
	scaled = (int)errors[predictor];
	if ( scaled > 32767 )
		scaled = 32767;
	if ( scaled < -32768 )
		scaled = -32768;
	i = 0x4000;
	for ( shift = 0; shift < 12; ++shift, i >>= 1 )
	{
		if ( i & ( scaled + ( i >> 3 ) ) )
			break;
	}
	*dest = ( ( predictor << 4 ) & 0xf0 ) | ( shift & 15 );
	if ( format == SIMEX_CDXA_INT )
	{
		dest[1] = *dest;
		++dest;
	}
	else if ( format == SIMEX_VAG_BLK )
	{
		dest[1] = 0;
		++dest;
	}
	++dest;
	for ( i = 0; i < 28; ++i )
	{
		residual = residuals[predictor][i] + fcoeff[predictor][0] * *error1 + fcoeff[predictor][1] * *error2;
		scaled = (int)( residual * ( 1 << shift ) );
		output = ( scaled + 2048 ) & 0xfffff000;
		if ( output > 32767 )
			output = 32767;
		if ( output < -32768 )
			output = -32768;
		if ( format == SIMEX_EAXA_BLK )
		{
			if ( i & 1 )
				*dest++ |= ( output >> 12 ) & 15;
			else
				*dest = ( output >> 8 ) & 0xf0;
		}
		else if ( i & 1 )
			*dest++ |= ( output >> 8 ) & 0xf0;
		else
			*dest = ( output >> 12 ) & 15;
		amp = output >> shift;
		newerror = amp - residual;
		*error2 = *error1;
		*error1 = newerror;
	}
	return 1;
}

int sencodebrrblocks( short *src, unsigned char *dest, int samples, int *history1, int *history2, double *error1, double *error2, int format, int mask )
{
	int i;
	short buffer[28];
	while ( samples > 0 )
	{
		if ( samples < 28 )
		{
			for ( i = 0; i < samples; ++i )
				buffer[i] = src[i];
			int last = i - 1;
			for ( ; i < 28; ++i )
				buffer[i] = src[last];
			src = buffer;
		}
		sencodebrrblock( src, dest, history1, history2, error1, error2, format, mask );
		src += 28;
		dest += 15;
		if ( format == SIMEX_CDXA_INT || format == SIMEX_VAG_BLK )
			++dest;
		samples -= 28;
	}
	return 1;
}

int sencodexa( short *src, unsigned char *dest, int samples, int *history1, int *history2, double *error1, double *error2, int mask )
{
	return sencodebrrblocks( src, dest, samples, history1, history2, error1, error2, SIMEX_EAXA_BLK, mask & 15 );
}

int sencodecdxa( short *src, unsigned char *dest, int samples, int *history1, int *history2, double *error1, double *error2, int mask )
{
	return sencodebrrblocks( src, dest, samples, history1, history2, error1, error2, SIMEX_CDXA_INT, mask & 15 );
}

int sencodevag( short *src, unsigned char *dest, int samples, int *history1, int *history2, double *error1, double *error2, int mask )
{
	return sencodebrrblocks( src, dest, samples, history1, history2, error1, error2, SIMEX_VAG_BLK, mask );
}
