#include <stdio.h>
#include <string.h>

#include "simexi.h"

int revfindprime( int samplerate, float time )
{
	int i;
	int prime = (int)( samplerate * time );
	bool looking = true;
	while ( looking )
	{
		for ( i = 2; i <= prime; ++i )
		{
			if ( prime % i == 0 )
				break;
		}
		if ( i == prime )
			break;
		++prime;
	}
	return prime;
}

void applyreverb0( int numsamples, int samplerate, float *sample )
{
	float duration = 0.1f;
	float last[4] = { 0.0f };
	float rolloff[4] = { 0.0f, 0.75f, 0.0f, 0.75f };
	float feedforward[4] = { 0.0f };
	float coeff[4] = { 0.5f, 0.5f, 0.6f, 0.6f };
	float *writepos[4], *readptr[4], *begin[4];
	float *line[4], *stop;
	float *next, *allwork;
	float tap[4];
	int size;
	float *limits[4];
	int i;

	allwork = (float *)Simex::Allocator::Alloc( 30000 * sizeof( float ) );
	for ( i = 0; i < 30000; ++i )
		allwork[i] = 0.0f;
	next = allwork;
	for ( i = 0; i < 4; ++i )
	{
		line[i] = next;
		size = revfindprime( samplerate, duration );
		next += size;
		limits[i] = line[i] + size - 1;
		writepos[i] = line[i] + size - 1;
		readptr[i] = line[i];
		begin[i] = line[i];
		tap[i] = 0.0f;
		feedforward[i] = 1.0f - rolloff[i];
		duration *= 0.7f;
	}

	stop = sample + numsamples;
	do
	{
		++writepos[0];
		++readptr[0];
		++writepos[1];
		++readptr[1];
		++writepos[2];
		++readptr[2];
		++writepos[3];
		++readptr[3];

		if ( writepos[0] >= limits[0] )
			writepos[0] = begin[0];
		if ( readptr[0] >= limits[0] )
			readptr[0] = begin[0];
		if ( writepos[1] >= limits[1] )
			writepos[1] = begin[1];
		if ( readptr[1] >= limits[1] )
			readptr[1] = begin[1];
		if ( writepos[2] >= limits[2] )
			writepos[2] = begin[2];
		if ( readptr[2] >= limits[2] )
			readptr[2] = begin[2];
		if ( writepos[3] >= limits[3] )
			writepos[3] = begin[3];
		if ( readptr[3] >= limits[3] )
			readptr[3] = begin[3];

		*writepos[0] = tap[0] + *sample;
		tap[0] = *readptr[0] * coeff[0];
		*sample = *readptr[0] - *writepos[0] * coeff[0];

		*writepos[1] = tap[1] + *sample;
		tap[1] = *readptr[1] * coeff[1];
		*sample = *readptr[1] - *writepos[1] * coeff[1];
		last[1] = last[1] * rolloff[1] + feedforward[1] * *sample;

		*writepos[2] = tap[2] + last[1];
		tap[2] = *readptr[2] * coeff[2];
		*sample = *readptr[2] - *writepos[2] * coeff[2];

		*writepos[3] = tap[3] + *sample;
		tap[3] = *readptr[3] * coeff[3];
		*sample = *readptr[3] - *writepos[3] * coeff[3];
		last[3] = last[3] * rolloff[3] + feedforward[3] * *sample;
		*sample++ = last[3];
	} while ( sample < stop );
	Simex::Allocator::Free( allwork );
}

int SIMEX_filterreverbsound( SSOUND *sound, int preset, int level )
{
	int i, j;
	int numsamples = 0;
	int frames;
	float *buf[SIMEX_MAXTSCHANNELS];
	float wetlevel, drylevel;

	if ( level < 0 || level > 127 )
	{
		SIMEXI_setlasterr( "SIMEX_filterreverbsound - Illegal reverb level.\n" );
		return 0;
	}
	wetlevel = (float)level / 127.0f;
	drylevel = 1.0f - wetlevel;
	frames = sound->numsamples + 100000;
	for ( i = 0; i < sound->channels; ++i )
	{
		buf[i] = (float *)Simex::Allocator::Alloc( frames * sizeof( float ) );
		if ( !buf[i] )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory to add reverb." );
			return 0;
		}
		memset( buf[i], 0, frames * sizeof( float ) );
		for ( j = 0; j < sound->numsamples; ++j )
			buf[i][j] = (float)sound->sample[i][j];
		applyreverb0( frames, sound->samplerate, buf[i] );
		// SDK bug: The last positive sample's index becomes the count, dropping that sample.
		for ( j = frames - 1; j >= 0; --j )
		{
			if ( buf[i][j] >= 1.0 )
			{
				if ( j > numsamples )
					numsamples = j;
				break;
			}
		}
	}
	for ( i = 0; i < sound->channels; ++i )
	{
		for ( j = 0; j < numsamples; ++j )
		{
			buf[i][j] *= wetlevel;
			if ( j < sound->numsamples )
				buf[i][j] += sound->sample[i][j] * drylevel;
		}
		if ( sound->sample[i] )
			Simex::Allocator::Free( sound->sample[i] );
		sound->sample[i] = (short *)Simex::Allocator::Alloc( numsamples * sizeof( short ) );
		// SDK bug: Tests the reverb buffer again instead of the new sample buffer.
		if ( !buf[i] )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory to add reverb." );
			return 0;
		}
		for ( j = 0; j < numsamples; ++j )
		{
			if ( buf[i][j] > 32767.0 )
				sound->sample[i][j] = 32767;
			else if ( buf[i][j] < -32768.0 )
				sound->sample[i][j] = -32768;
			else
				sound->sample[i][j] = (short)buf[i][j];
		}
		Simex::Allocator::Free( buf[i] );
	}
	sound->numsamples = numsamples;
	if ( sound->loopend > 0 && sound->loopend >= sound->numsamples )
	{
		sound->loopstart = -1;
		sound->loopend = -1;
	}
	return 1;
}
