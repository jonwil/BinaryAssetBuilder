int fixedfilter1[] = { 0, 240, 460, 392 };
int fixedfilter2[] = { 0, 0, -208, -220 };

int sdecodecdxa( int *history2, int *history1, unsigned char *data, short *output )
{
	int sample, coeff1, coeff2, shift;
	short *limit;
	// SDK bug: The predictor index is not checked against the four filter pairs.
	shift = *data >> 4;
	coeff1 = fixedfilter1[shift];
	coeff2 = fixedfilter2[shift];
	shift = ( *data & 15 ) + 8;
	limit = output + 28;
	data += 2;
	while ( output < limit )
	{
		sample = ( *data << 28 ) >> shift;
		sample += *history1 * coeff1 + *history2 * coeff2;
		sample >>= 8;
		if ( sample < -32768 )
			sample = -32768;
		else if ( sample > 32767 )
			sample = 32767;
		output[0] = (short)sample;
		*history2 = sample;

		sample = *data >> 4;
		sample = ( sample << 28 ) >> shift;
		sample += *history2 * coeff1 + *history1 * coeff2;
		sample >>= 8;
		if ( sample < -32768 )
			sample = -32768;
		else if ( sample > 32767 )
			sample = 32767;
		output[1] = (short)sample;
		*history1 = sample;
		++data;
		output += 2;
	}
	return 1;
}
