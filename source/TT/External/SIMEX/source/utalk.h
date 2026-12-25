#pragma once

struct UTPROFILE
{
	int maxpulse;
	int threshold;
	float gain;
	float gainstep;
	float voicedweight;
	float unvoicedweight;
	float cutoff;
};

struct UTENCODESTATE
{
	char *output;
	int bytes;
	unsigned int bits;
	int bitcount;
	int multipulse;
	UTPROFILE profile;
	float coefficients[12];
	float delay[12];
	float history[324];
};

extern const UTPROFILE utprofile_5to1;
extern const UTPROFILE utprofile_10to1;

void utalkencodeinit( int multipulse, UTPROFILE *profile, char *output, UTENCODESTATE *state );
void utalkencode( short *samples, UTENCODESTATE *state );
