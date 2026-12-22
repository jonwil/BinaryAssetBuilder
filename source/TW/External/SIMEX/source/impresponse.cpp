#include <math.h>
#include <string.h>

#include <endian.h>
#include "fft.h"

#include "simexi.h"

namespace Simex
{

static const float MAXMAGNITUDEALLOWED = 32767.0f;

static int WriteHeaderImpResponse( SSOUND *sound, GSTREAM *g, int numbins, int numcoefficients );

SABOUT *AboutImpResponse()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = -1;
		about->importsamplereps[0] = SIMEX_S16B_INT;
		about->importsamplereps[1] = -1;
		about->Unknown020[0] = 0;
		about->Unknown020[1] = -1;
		about->Unknown028[0] = -1;
		about->exportsamplereps[0] = SIMEX_S16B_INT;
		about->exportsamplereps[1] = -1;
		about->Unknown040 = 1;
		about->Unknown044 = 0;
		about->maxchannels = 64;
		about->canexport = 1;
		about->Unknown084_20 = 0;
		about->playlocram = 1;
		about->playlocstream = 0;
		about->playlocgigasample = 0;
		strcpy( about->name, "impresponse" );
		strcpy( about->description, "Impulse Response" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int ImportIsImpResponse( GSTREAM *g )
{
	return 0;
}

int ImportInfoImpResponse( SINSTANCE *instance, SINFO **info, int element )
{
	return 0;
}

int ImportReadImpResponse( SINSTANCE *instance, SINFO *info, int element )
{
	return 0;
}

int ImportCloseImpResponse( SINSTANCE *instance )
{
	return 0;
}

int ExportOpenImpResponse( SINSTANCE **instance, GSTREAM *g )
{
	int result = 0;
	SINSTANCE *newinstance;

	newinstance = (SINSTANCE *)galloc( sizeof( SINSTANCE ) );
	if ( newinstance )
	{
		memset( newinstance, 0, sizeof( SINSTANCE ) );
		newinstance->g = g;
		*instance = newinstance;
		result = 1;
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for a SINSTANCE structure." );
	return result;
}

int ExportWriteImpResponse( SINSTANCE *instance, SINFO *info, int element )
{
	SSOUND *source;
	SSTREAM ss;
	int bytesize;
	float *buffer;
	int samplesperblock;
	int result;
	int err;
	int channelnum;
	int numfftblocks;
	int numbinsperblock;
	void *fftplan;
	int samplescount;
	SCOMPSTATE *compressionstate[SIMEX_MAXCHANNELS] = { 0 };
	int fftsize;
	int percentcutoff;
	int log2size;
	int lastblocksamples;
	int remainder;
	int buffersizefloats;
	int numsets;
	float *fp;
	int numvalues;

	// SDK bug: the element and allocation failure exits still return success.
	result = 1;
	if ( element )
	{
		SIMEXI_setlasterr( "TBD files can only contain element 0." );
		goto exit;
	}
	source = info->sound[0];
	gseek( instance->g, 0 );
	if ( SIMEXI_allocatecompstate( compressionstate, SIMEX_MAXCHANNELS ) < 0 )
		goto exit;
	// SDK bug: the two early returns leave the compression states allocated.
	if ( !source->numsamples )
		return 1;
	if ( source->samplerep < 0 || source->samplerep >= SIMEX_NUMSAMPLEREPS )
	{
		SIMEXI_setlasterr( "Unsupported samplerep in export samples." );
		return 0;
	}

	samplescount = source->numsamples;
	samplesperblock = source->irfsamplesperblock;
	percentcutoff = source->irfpercentfreqcut;
	channelnum = source->channels;
	log2size = 0;
	fftsize = samplesperblock * 2;
	while ( fftsize > 1 )
	{
		if ( fftsize % 2 )
		{
			SIMEXI_setlasterr( "Samples per FFT Must be a power of 2!! Adjust irfsamplesperblock parameter accordingly. Value set to the default (1024)." );
			samplesperblock = 1024;
			source->irfsamplesperblock = 1024;
			log2size = 11;
			break;
		}
		fftsize /= 2;
		++log2size;
	}
	remainder = samplescount % samplesperblock;
	if ( !remainder )
	{
		numfftblocks = samplescount / samplesperblock;
		lastblocksamples = samplesperblock;
	}
	else
	{
		numfftblocks = samplescount / samplesperblock + 1;
		lastblocksamples = remainder;
	}
	numbinsperblock = (int)( samplesperblock * ( 1.0f - percentcutoff / 100.0f ) );
	numsets = numbinsperblock / 32;
	numbinsperblock = numsets * 32;
	buffersizefloats = 2 * samplesperblock + 2;
	bytesize = buffersizefloats * sizeof( float );
	numvalues = numbinsperblock * 2;
	if ( WriteHeaderImpResponse( source, instance->g, numbinsperblock, numvalues ) < 0 )
	{
		SIMEXI_setlasterr( "Error writing the header file." );
		result = 0;
		goto exit;
	}

	buffer = (float *)galloc( bytesize );
	err = SIMEX::FFT_InitReal( &fftplan, log2size );
	// SDK bug: the export continues even if the FFT could not be created.
	if ( err < 0 )
		SIMEXI_setlasterr( "Failed to create FFT instance." );
	ss.g = instance->g;
	ss.p = NULL;
	for ( int block = 0; block < numfftblocks; ++block )
	{
		int count;
		short sample;

		if ( block < numfftblocks - 1 )
			count = samplesperblock;
		else
			count = lastblocksamples;
		for ( int channel = 0; channel < channelnum; ++channel )
		{
			int intbits;
			int fracbits;
			float scale;
			short coeff;
			float magnitude;
			short scaleinfo[8];
			short intscale;
			float maxvalue;
			short *out;

			fp = buffer;
			for ( int i = 0; i < count; ++i )
			{
				gputi( &sample, source->sample[channel][i + block * samplesperblock], 2 );
				*fp++ = sample / 32767.0f;
			}
			memset( &buffer[count], 0, ( buffersizefloats - count ) * sizeof( float ) );
			SIMEX::FFT_ForwardReal( fftplan, buffer );
			fp = buffer;
			out = (short *)buffer;
			maxvalue = 0.0f;
			for ( int i = 0; i < numvalues; ++i )
			{
				magnitude = fabs( *fp );
				if ( magnitude > MAXMAGNITUDEALLOWED )
				{
					magnitude = MAXMAGNITUDEALLOWED;
					SIMEXI_setlasterr( "Filter coefficient too large. Clamping will occur. If impulse response source is correct, consider scaling it down to a lower amplitude to avoid clamping." );
					if ( *fp >= 0.0f )
						*fp = MAXMAGNITUDEALLOWED;
					else
						*fp = -MAXMAGNITUDEALLOWED;
				}
				if ( magnitude > maxvalue )
					maxvalue = magnitude;
				++fp;
			}

			if ( maxvalue < 1.0f )
				intbits = 0;
			else
			{
				float logbase2 = log( maxvalue ) / log( 2.0f );
				intbits = (int)logbase2 + 1;
				if ( intbits > 15 )
				{
					intbits = 15;
					SIMEXI_setlasterr( "Filter coefficient clamping unsuccesful." );
				}
			}
			fracbits = 15 - intbits;
			scale = pow( 2.0f, fracbits ) - 1.0f;
			intscale = (short)scale;
			// SDK bug: the remaining seven words of the block header are uninitialised.
			ENDIAN::ToBig( scaleinfo[0], intscale );
			SIMEXI_streamwrite( &ss, scaleinfo, sizeof( scaleinfo ) );
			fp = buffer;
			for ( int i = 0; i < numvalues; ++i )
			{
				coeff = (short)( *fp * scale );
				ENDIAN::ToBig( *out, coeff );
				++fp;
				++out;
			}
			out = (short *)buffer;
			SIMEXI_streamwrite( &ss, out, numvalues * sizeof( short ) );
		}
	}
	if ( fftplan )
		SIMEX::FFT_Free( &fftplan );
	if ( buffer )
		gfree( buffer );
exit:
	SIMEXI_freecompstate( compressionstate, SIMEX_MAXCHANNELS );
	return result;
}

static int WriteHeaderImpResponse( SSOUND *sound, GSTREAM *g, int numbins, int numcoefficients )
{
	int header[12];

	gputm( header, 'irf1', 4 );
	gputm( &header[1], 1, 4 );
	gputm( &header[2], sound->channels, 4 );
	gputm( &header[3], sound->numsamples, 4 );
	gputm( &header[4], sound->samplerate, 4 );
	gputm( &header[5], sound->irfsamplesperblock, 4 );
	gputm( &header[6], numbins, 4 );
	gputm( &header[7], numcoefficients, 4 );
	gputm( &header[8], 1, 4 );
	// SDK bug: the last three words of the header are uninitialised.
	if ( !gwrite( g, header, sizeof( header ) ) )
	{
		SIMEXI_setlasterr( "Error writing ImpResponse header." );
		return -1;
	}
	return 0;
}

int ExportCloseImpResponse( SINSTANCE *instance )
{
	int result = 0;

	if ( instance )
		result = gfree( instance );
	if ( !result )
		SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
	return result;
}

}
