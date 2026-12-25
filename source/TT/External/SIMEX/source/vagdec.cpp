float simexvagcoeff[5][2] =
{
	{ 0.0f, 0.0f },
	{ 60.0f / 64.0f, 0.0f },
	{ 115.0f / 64.0f, -52.0f / 64.0f },
	{ 98.0f / 64.0f, -55.0f / 64.0f },
	{ 122.0f / 64.0f, -60.0f / 64.0f }
};

void vagcodecdecoder( int *history2, int *history1, unsigned char *data, short *output )
{
	int filter, shift, nibble, i, upper;
	double value;
	// SDK bug: The predictor index is not checked against the five filter pairs.
	filter = ( *data >> 4 ) & 15;
	shift = *data & 15;
	data += 2;
	upper = 0;
	for ( i = 0; i < 28; ++i )
	{
		if ( upper )
			nibble = ( *data++ >> 4 ) & 15;
		else
			nibble = *data & 15;
		if ( nibble & 8 )
			nibble = 0 - ( 16 - nibble );
		upper = !upper;
		nibble <<= 12 - shift;
		double s1 = *history1;
		double s2 = *history2;
		value = s1 * simexvagcoeff[filter][0] + s2 * simexvagcoeff[filter][1];
		value += nibble;
		if ( value > 32767.0 )
			value = 32767.0;
		else if ( value < -32768.0 )
			value = -32768.0;
		*output++ = (short)value;
		*history2 = *history1;
		*history1 = (int)value;
	}
}

int decodemv( int samples, int *history1, int *history2, unsigned char *data, short *output, int *loopstart, int *loopend )
{
	int frame = 0;
	*loopstart = -1;
	*loopend = -1;
	while ( samples > 0 )
	{
		if ( data[1] == 6 )
			*loopstart = frame;
		else if ( data[1] == 3 )
			*loopend = frame + 28;
		vagcodecdecoder( history2, history1, data, output );
		samples -= 28;
		data += 16;
		output += 28;
		frame += 28;
	}
	return 1;
}
