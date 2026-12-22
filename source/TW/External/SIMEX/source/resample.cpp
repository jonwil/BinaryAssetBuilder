#include <math.h>
#include <stdio.h>
#include <string.h>

#include "simexi.h"
#include "fftfloat.h"

#define FFTORDER 13
#define FFTSIZE ( 1 << FFTORDER )
#define MAXPOINTS 100

struct FILTERPROFILE
{
	int length;
	int invert;
	int upsample;
	float ratio;
	float gain;
	int numpoints;
	float frequency[MAXPOINTS];
	float amplitude[MAXPOINTS];
};

static int parsefilterdata( char *data, FILTERPROFILE *profile );
static void advanceoneline( char **line );
static int getoutputsamplecount( int numsamples, FILTERPROFILE *profile );
static void resample( short *input, int numsamples, FILTERPROFILE *profile, short *output, int channel, int channels );
static short convertsample( float value );
static void initfilter( FILTERPROFILE *profile, CFftFloat *fft, float *filter );
static void extractblock( short *input, int numsamples, int upsample, int offset, float *block );
static void filterblocks( CFftFloat *fft, int upsample, float *filter );
static void computeslopes( float *block, int delaylength, float *slopes );
static float interpolate( float *block, float *slopes, float position );

int SIMEX_filterresampfilter( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	FILTERPROFILE profile;
	int i, j, numframes;
	float ratio;
	short *out;
	SMARKERLIST *markerlist;

	if ( parsefilterdata( (char *)params->data, &profile ) < 0 )
	{
		SIMEXI_setlasterr( "Couldn't parse filter profile." );
		return -1;
	}
	numframes = getoutputsamplecount( sound->numsamples, &profile );
	ratio = (float)numframes / sound->numsamples;
	for ( i = 0; i < sound->channels; ++i )
	{
		out = (short *)galloc( numframes * sizeof( short ) );
		if ( out )
			resample( sound->sample[i], sound->numsamples, &profile, out, i, sound->channels );
		else
		{
			SIMEXI_setlasterr( "Couldn't allocate memory needed for re-sampling." );
			return 0;
		}
		gfree( sound->sample[i] );
		sound->sample[i] = out;
	}
	if ( sound->loopend > 0 )
	{
		sound->loopstart = (int)( sound->loopstart * ratio + 0.5f );
		sound->loopend = (int)( sound->loopend * ratio + 0.5f );
	}
	for ( i = 0; i < sound->nummarkerlists; ++i )
	{
		markerlist = sound->markerlist[i];
		for ( j = 0; j < markerlist->nummarkers; ++j )
		{
			if ( markerlist->marker[j] )
				markerlist->marker[j]->position = (int)( markerlist->marker[j]->position * ratio + 0.5f );
		}
	}
	sound->numsamples = numframes;
	sound->samplerate = (int)( sound->samplerate * ratio );
	return 1;
}

static int parsefilterdata( char *data, FILTERPROFILE *profile )
{
	if ( strncmp( data, "resample filter", 15 ) )
		return -1;
	advanceoneline( &data );
	sscanf( data, "%d", &profile->length );
	advanceoneline( &data );
	sscanf( data, "%d", &profile->invert );
	advanceoneline( &data );
	sscanf( data, "%d", &profile->upsample );
	advanceoneline( &data );
	sscanf( data, "%f", &profile->ratio );
	advanceoneline( &data );
	sscanf( data, "%f", &profile->gain );
	advanceoneline( &data );
	for ( int i = 0; ; ++i )
	{
		if ( i >= MAXPOINTS )
			return -1;
		// SDK bug: A malformed point leaves the frequency or amplitude uninitialised.
		sscanf( data, "%f %f", &profile->frequency[i], &profile->amplitude[i] );
		advanceoneline( &data );
		if ( profile->frequency[i] == 1.0f )
		{
			profile->numpoints = i + 1;
			break;
		}
	}
	return 1;
}

static void advanceoneline( char **line )
{
	char *p = *line;
	while ( *p )
	{
		if ( *p == '\n' )
		{
			*line = p + 1;
			return;
		}
		++p;
	}
	*line = p;
}

static int getoutputsamplecount( int numsamples, FILTERPROFILE *profile )
{
	return (int)( numsamples * profile->upsample * profile->ratio );
}

static void resample( short *input, int numsamples, FILTERPROFILE *profile, short *output, int channel, int channels )
{
	CFftFloat fft( FFTORDER );
	int percentbase = 100 * channel / channels;
	int step = 100 / channels;
	int delaylength, upsample, blocksize, inputposition, i;
	float increment, position;
	int numoutput;
	float *block;
	float *filter = (float *)galloc( FFTSIZE * sizeof( float ) );
	float *slopes = (float *)galloc( FFTSIZE * sizeof( float ) );
	initfilter( profile, &fft, filter );
	numoutput = getoutputsamplecount( numsamples, profile );
	upsample = profile->upsample;
	delaylength = profile->length * upsample;
	inputposition = -delaylength;
	blocksize = FFTSIZE - 2 * delaylength - upsample;
	position = (float)blocksize;
	increment = 1.0f / profile->ratio;
	block = fft.imag;
	for ( i = 0; i < numoutput; ++i )
	{
		if ( position >= blocksize )
		{
			if ( block == fft.real )
				block = fft.imag;
			else
			{
				extractblock( input, numsamples, upsample, inputposition, fft.real );
				inputposition += blocksize;
				extractblock( input, numsamples, upsample, inputposition, fft.imag );
				inputposition += blocksize;
				filterblocks( &fft, upsample, filter );
				block = fft.real;
			}
			computeslopes( block, delaylength, slopes );
			position -= blocksize;
			SIMEXI_progresscb( percentbase + i * step / numoutput );
		}
		output[i] = convertsample( interpolate( block, slopes, delaylength + position ) );
		position += increment;
	}
	gfree( slopes );
	gfree( filter );
}

static short convertsample( float value )
{
	short sample;
	__asm
	{
		fld value
		fistp sample
	}
	if ( sample == -32768 )
		return (short)( 32767 + ( *(unsigned int *)&value >> 31 ) );
	else
		return sample;
}

static __forceinline int floorint( float value )
{
	int integer;
	float fraction;
	__asm
	{
		fld value
		fist integer
		fisub integer
		fstp fraction
	}
	return integer - ( *(unsigned int *)&fraction >> 31 );
}

static void initfilter( FILTERPROFILE *profile, CFftFloat *fft, float *filter )
{
	float weight, bin1, bin2, level1, level2;
	int n, i, k, delaylength;
	n = FFTSIZE / ( 2 * profile->upsample );
	fft->real[0] = profile->amplitude[0] * profile->gain;
	for ( i = 1; i < profile->numpoints; ++i )
	{
		level1 = profile->amplitude[i - 1] * profile->gain;
		level2 = profile->amplitude[i] * profile->gain;
		bin1 = n * profile->frequency[i - 1];
		bin2 = n * profile->frequency[i];
		for ( k = floorint( bin1 ) + 1; k <= floorint( bin2 ); ++k )
			fft->real[k] = ( k - bin1 ) * ( level2 - level1 ) / ( bin2 - bin1 ) + level1;
	}
	for ( i = n + 1; i < FFTSIZE - n; ++i )
		fft->real[i] = 0.0f;
	for ( i = FFTSIZE - n; i < FFTSIZE; ++i )
		fft->real[i] = fft->real[FFTSIZE - i];
	for ( i = 0; i < FFTSIZE; ++i )
		fft->imag[i] = 0.0f;
	fft->DoFft( FFTORDER, 1 );

	delaylength = profile->length * profile->upsample;
	for ( i = 1; i <= delaylength; ++i )
	{
		weight = 0.5f * cos( i * 3.1415927f / delaylength ) + 0.5f;
		fft->real[i] *= weight;
		fft->real[FFTSIZE - i] *= weight;
	}
	for ( i = delaylength + 1; i < FFTSIZE - delaylength; ++i )
		fft->real[i] = 0.0f;
	for ( i = 0; i < FFTSIZE; ++i )
		fft->imag[i] = 0.0f;
	if ( profile->invert )
	{
		fft->real[0] = profile->gain - fft->real[0];
		for ( i = 1; i <= delaylength; ++i )
		{
			fft->real[i] = -fft->real[i];
			fft->real[FFTSIZE - i] = -fft->real[FFTSIZE - i];
		}
	}
	fft->DoFft( FFTORDER, 0 );
	for ( i = 0; i < FFTSIZE; ++i )
		filter[i] = fft->real[i];
}

static void extractblock( short *input, int numsamples, int upsample, int offset, float *block )
{
	int index = offset / upsample;
	int inputsize = FFTSIZE / upsample;
	for ( int i = 0; i < inputsize; ++i )
	{
		if ( index < 0 || index >= numsamples )
			block[i] = 0.0f;
		else
			block[i] = (float)input[index] * upsample;
		++index;
	}
}

static void filterblocks( CFftFloat *fft, int upsample, float *filter )
{
	int inputsize, offset, i, j;
	unsigned int order = FFTORDER;
	for ( i = upsample; i > 1; i >>= 1 )
		--order;
	fft->DoFft( order, 0 );

	offset = 0;
	inputsize = FFTSIZE / upsample;
	for ( i = 1; i < upsample; ++i )
	{
		offset += inputsize;
		for ( j = 0; j < inputsize; ++j )
		{
			fft->real[offset + j] = fft->real[j];
			fft->imag[offset + j] = fft->imag[j];
		}
	}
	for ( i = 0; i < FFTSIZE; ++i )
	{
		fft->real[i] *= filter[i];
		fft->imag[i] *= filter[i];
	}
	fft->DoFft( FFTORDER, 1 );
}

static void computeslopes( float *block, int delaylength, float *slopes )
{
	for ( int i = delaylength; i < FFTSIZE - delaylength; ++i )
		slopes[i] = ( block[i + 1] - block[i - 1] ) * 0.5f;
}

static float interpolate( float *block, float *slopes, float position )
{
	float a, b, c, d;
	int i = floorint( position );
	int j = i + 1;
	position -= i;
	a = slopes[i] + slopes[j] + ( block[i] - block[j] ) * 2.0f;
	b = block[j] - block[i] - slopes[i] - a;
	c = slopes[i];
	d = block[i];
	return ( ( a * position + b ) * position + c ) * position + d;
}

void SIMEXI_filterregisterresampfilter()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_RESAMPFILTER];

	about->name = "Resample With Filter";
	about->switchname = "resampfilter";
	about->description = "Resample to a new rate using a filter profile.";
	about->paramcount = 1;
	about->params = sfpd;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	sfpd[0].name = "Filter";
	sfpd[0].switchname = "filter";
	sfpd[0].description = "Specify filter profile to use to perform resample.";
	sfpd[0].min = 0;
	sfpd[0].max = 0;
	sfpd[0].type = SIMEX_PARAM_DATA;
	simexfilter[SIMEX_FILTER_RESAMPFILTER] = SIMEX_filterresampfilter;
	simexfiltertypestrings[SIMEX_FILTER_RESAMPFILTER] = "SIMEX_FILTER_RESAMPFILTER";
}

int SIMEX_filterresample( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	FILTERPROFILE profile;
	int i, j;
	short *out;
	SMARKERLIST *markerlist;
	float ratio = (float)params->value / sound->samplerate;

	if ( sound->numsamples * ratio <= 1.0f )
	{
		sound->samplerate = params->value;
		return 1;
	}
	if ( sound->samplerate != params->value )
	{
		profile.length = 256;
		profile.invert = 0;
		profile.gain = 1.0f;
		profile.frequency[0] = 0.0f;
		profile.amplitude[0] = 1.0f;
		if ( params->value > sound->samplerate )
		{
			profile.upsample = 2;
			profile.ratio = ratio * 0.5f;
			profile.frequency[1] = 0.95f;
			profile.amplitude[1] = 1.0f;
			profile.frequency[2] = 1.0f;
			profile.amplitude[2] = 0.0f;
			profile.numpoints = 3;
		}
		else if ( params->value * 2 < sound->samplerate )
		{
			profile.upsample = 1;
			profile.ratio = ratio;
			profile.frequency[1] = 0.95f * ratio;
			profile.amplitude[1] = 1.0f;
			profile.frequency[2] = ratio;
			profile.amplitude[2] = 0.0f;
			profile.frequency[3] = 1.0f;
			profile.amplitude[3] = 0.0f;
			profile.numpoints = 4;
		}
		else
		{
			profile.upsample = 2;
			profile.ratio = ratio * 0.5f;
			profile.frequency[1] = 0.95f * ratio;
			profile.amplitude[1] = 1.0f;
			profile.frequency[2] = ratio;
			profile.amplitude[2] = 0.0f;
			profile.frequency[3] = 1.0f;
			profile.amplitude[3] = 0.0f;
			profile.numpoints = 4;
		}

		for ( i = 0; i < sound->channels; ++i )
		{
			out = (short *)galloc( (int)( sound->numsamples * ratio ) * sizeof( short ) );
			if ( out )
				resample( sound->sample[i], sound->numsamples, &profile, out, i, sound->channels );
			else
			{
				SIMEXI_setlasterr( "Couldn't allocate memory needed for re-sampling." );
				return 0;
			}
			gfree( sound->sample[i] );
			sound->sample[i] = out;
		}
		if ( sound->loopend > 0 )
		{
			sound->loopstart = (int)( sound->loopstart * ratio + 0.5f );
			sound->loopend = (int)( sound->loopend * ratio + 0.5f );
		}
		for ( i = 0; i < sound->nummarkerlists; ++i )
		{
			markerlist = sound->markerlist[i];
			for ( j = 0; j < markerlist->nummarkers; ++j )
			{
				if ( markerlist->marker[j] )
					markerlist->marker[j]->position = (int)( markerlist->marker[j]->position * ratio + 0.5f );
			}
		}
		sound->numsamples = (int)( sound->numsamples * ratio );
		if ( sound->loopend >= sound->numsamples )
			sound->loopend = sound->numsamples - 1;
		sound->samplerate = params->value;
	}
	return 1;
}

void SIMEXI_filterregisterresample()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_RESAMPLE];

	about->name = "Resample";
	about->switchname = "rs";
	about->description = "Resample to a new rate.";
	about->paramcount = 1;
	about->params = sfpd;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	sfpd[0].name = "Sample Rate";
	sfpd[0].switchname = "rate";
	sfpd[0].description = "Specified as new sample rate in Hertz.";
	sfpd[0].min = 400;
	sfpd[0].max = 96000;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_RESAMPLE] = SIMEX_filterresample;
	simexfiltertypestrings[SIMEX_FILTER_RESAMPLE] = "SIMEX_FILTER_RESAMPLE";
}

int SIMEX_filterresamplesound( SSOUND *sound, int rate )
{
	SIMEXFILTERPARAM params[1];
	params[0].value = rate;
	if ( SIMEX_filterssound( sound, SIMEX_FILTER_RESAMPLE, params ) < 0 )
		return 0;
	return 1;
}

int SIMEX_filterresamplesinfo( SINFO *info, int rate )
{
	for ( int i = 0; i < info->numsounds; ++i )
	{
		if ( !SIMEX_filterresamplesound( info->sound[i], rate ) )
			return 0;
	}
	return 1;
}
