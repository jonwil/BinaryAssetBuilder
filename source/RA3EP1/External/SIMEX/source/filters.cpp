#include <math.h>
#include <stdio.h>
#include <string.h>

#include "simexi.h"

#define TS_MAXWINDOW 510

float tscorrelate( float *x, float *y, int length )
{
	int i;
	double dot = 0.0;
	double xenergy = 0.0;
	double yenergy = 0.0;
	for ( i = 0; i < length; ++i )
	{
		dot += x[i] * y[i];
		xenergy += x[i] * x[i];
		yenergy += y[i] * y[i];
	}
	if ( dot == 0.0 )
		return 0.0f;
	else
		return (float)( dot / sqrt( xenergy * yenergy ) );
}

int tsfindcorrelation( short *sample, int window )
{
	float samples[2 * TS_MAXWINDOW];
	float cc;
	int i;
	int offset = 0;
	for ( i = 0; i < 2 * window; ++i )
		samples[i] = (float)sample[i];
	float max = -1.0f;
	for ( i = window / 2; i <= window; ++i )
	{
		cc = tscorrelate( samples, samples + i, window );
		if ( cc > max )
		{
			max = cc;
			offset = i;
		}
	}
	return offset;
}

int tssidebandmemneeded( int numsamples, int window )
{
	int blocks = numsamples / window;
	if ( blocks < 2 )
		return 0;
	return blocks + 6;
}

void tssidebandgenerate( int numsamples, int window, short *sample, unsigned char *data )
{
	int i;
	int offset;
	int blocks = numsamples / window;
	data[0] = 1;
	data[1] = (unsigned char)( window >> 1 );
	Simex::FileHandle::PutM( data + 2, numsamples, 4 );
	data += 6;
	for ( i = 0; i < blocks - 1; ++i )
	{
		offset = tsfindcorrelation( sample, window );
		*data = (unsigned char)( offset - window / 2 );
		sample += window;
		++data;
	}
}

int SIMEX_filtertimestretchgensbsound( SSOUND *sound, int window )
{
	int length = (int)( (double)window * sound->samplerate / 1000000.0 );
	if ( length & 1 )
		++length;
	if ( length > TS_MAXWINDOW )
		length = TS_MAXWINDOW;
	if ( sound->tssize )
	{
		SIMEXI_setlasterr( "sideband data already present." );
		return -1;
	}
	if ( sound->loopend >= 0 )
	{
		SIMEXI_setlasterr( "Time stretch cannot be applied to samples that contain loop points." );
		return -1;
	}

	if ( length <= 0 || sound->numsamples < 2 * length )
		return -1;
	sound->tssize = tssidebandmemneeded( sound->numsamples, length );
	for ( int channel = 0; channel < sound->channels; ++channel )
	{
		sound->tsdata[channel] = Simex::Allocator::Alloc( sound->tssize );
		if ( !sound->tsdata[channel] )
		{
			while ( channel > 0 )
			{
				--channel;
				Simex::Allocator::Free( sound->tsdata[channel] );
				sound->tsdata[channel] = NULL;
			}
			sound->tssize = 0;
			return -1;
		}
		tssidebandgenerate( sound->numsamples, length, sound->sample[channel], (unsigned char *)sound->tsdata[channel] );
	}
	return 0;
}

int SIMEX_filterscaleamplitudesound( SSOUND *sound, int amplitude )
{
	int value;
	int i, j;
	for ( i = 0; i < sound->channels; ++i )
	{
		for ( j = 0; j < sound->numsamples; ++j )
		{
			value = sound->sample[i][j] * amplitude / 100;
			if ( value > 32767 )
				value = 32767;
			else if ( value < -32768 )
				value = -32768;
			sound->sample[i][j] = (short)value;
		}
	}
	return 1;
}

int SIMEX_filterfadeinsound( SSOUND *sound, int time )
{
	int length = (int)( (double)sound->samplerate * time / 1000.0 );
	if ( length > sound->numsamples )
		length = sound->numsamples;
	float fade = (float)length;
	int i, j;
	for ( i = 0; i < sound->channels; ++i )
	{
		for ( j = 0; j < length; ++j )
			sound->sample[i][j] = (short)( (float)j / fade * sound->sample[i][j] );
	}
	return 1;
}

int SIMEX_filterfadeoutsound( SSOUND *sound, int time )
{
	float gain, fade;
	int length = (int)( (double)sound->samplerate * time / 1000.0 );
	if ( length > sound->numsamples )
		length = sound->numsamples;
	int i, j;
	for ( i = 0; i < sound->channels; ++i )
	{
		gain = (float)length;
		fade = (float)length;
		for ( j = sound->numsamples - length; j < sound->numsamples; ++j )
		{
			--gain;
			sound->sample[i][j] = (short)( sound->sample[i][j] * gain / fade );
		}
	}
	return 1;
}

int SIMEX_filtertruncatesustainendsound( SSOUND *sound )
{
	short *sample;
	int i, alignment, samplesout;
	int padding = 0;
	if ( !sound->Unknown1F7 )
		return 1;
	if ( sound->loopend <= 0 )
		return 1;
	if ( sound->samplerep == SIMEX_VAG_BLK )
		alignment = 28;
	else if ( sound->samplerep == SIMEX_GCADPCM )
		alignment = 28;
	else if ( sound->samplerep == SIMEX_XBOXADPCM )
		alignment = 64;
	else if ( sound->samplerep == SIMEX_ATRAC3_INT || sound->samplerep == SIMEX_ATRAC3PLUS_INT )
		alignment = 0;
	else
		alignment = 1;

	if ( sound->numsamples <= sound->loopend + 2 * alignment + 1 )
		return 1;
	samplesout = sound->loopend + alignment + 1;
	if ( alignment )
		padding = samplesout % alignment;
	if ( padding )
		samplesout -= padding;
	else
		samplesout -= alignment;
	samplesout += alignment;

	for ( i = 0; i < sound->channels; ++i )
	{
		sample = (short *)Simex::Allocator::Alloc( samplesout * sizeof( short ) );
		if ( !sample )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory to truncate loop end." );
			return 0;
		}
		memcpy( sample, sound->sample[i], samplesout * sizeof( short ) );
		Simex::Allocator::Free( sound->sample[i] );
		sound->sample[i] = sample;
	}
	sound->numsamples = samplesout;
	return 1;
}

int SIMEX_filtertruncatesustainendsinfo( SINFO *info )
{
	for ( int i = 0; i < info->numsounds; ++i )
	{
		if ( !SIMEX_filtertruncatesustainendsound( info->sound[i] ) )
			return 0;
	}
	return 1;
}

int SIMEX_filterdownsampletofitsound( SSOUND *sound, int frames )
{
	double ratio;
	int rate;
	if ( sound->numsamples >= frames )
	{
		ratio = (double)frames / sound->numsamples;
		rate = (int)( sound->samplerate * ratio );
		SIMEXFILTERPARAM params[1];
		params[0].value = rate;
		if ( SIMEX_filterssound( sound, SIMEX_FILTER_RESAMPLE, params ) < 0 )
			return 0;
		if ( sound->numsamples > frames )
		{
			SIMEXI_setlasterr( "SIMEX_filterdownsampletofitsinfo failed to down-sample enough.\n" );
			return 0;
		}
	}
	return 1;
}

int SIMEX_filterclipsectionsound( SSOUND *sound, int startframe, int frames )
{
	short *sample;
	SMARKERLIST *markerlist;
	int endframe, i, j, copyframes, inputstart, outputstart;
	if ( frames <= 0 )
		return 0;
	for ( i = 0; i < sound->channels; ++i )
	{
		sample = (short *)Simex::Allocator::Alloc( frames * sizeof( short ) );
		if ( !sample )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory to clip sample section." );
			return 0;
		}
		memset( sample, 0, frames * sizeof( short ) );
		if ( startframe < 0 )
		{
			inputstart = 0;
			outputstart = -startframe;
		}
		else
		{
			inputstart = startframe;
			outputstart = 0;
		}
		if ( inputstart + frames > sound->numsamples )
			copyframes = sound->numsamples - inputstart;
		else
		{
			copyframes = frames;
			if ( startframe < 0 )
				copyframes += startframe;
		}
		if ( outputstart + copyframes > frames )
			copyframes -= outputstart + copyframes - frames;
		if ( sound->sample[i] && copyframes > 0 )
			memcpy( sample + outputstart, sound->sample[i] + inputstart, copyframes * sizeof( short ) );
		if ( sound->sample[i] )
			Simex::Allocator::Free( sound->sample[i] );
		sound->sample[i] = sample;
	}
	sound->numsamples = frames;
	if ( sound->loopend > 0 )
	{
		sound->loopstart -= startframe;
		sound->loopend -= startframe;
		if ( sound->loopend >= sound->numsamples || sound->loopstart < 0 )
		{
			sound->loopstart = -1;
			sound->loopend = -1;
		}
	}

	endframe = frames + startframe;
	if ( endframe <= 0 )
	{
		for ( i = 0; i < sound->nummarkerlists; ++i )
		{
			markerlist = sound->markerlist[i];
			for ( j = 0; j < markerlist->nummarkers; ++j )
			{
				if ( markerlist->marker[j] )
				{
					if ( markerlist->marker[j]->datasize > 0 )
						Simex::Allocator::Free( markerlist->marker[j]->data );
					Simex::Allocator::Free( markerlist->marker[j] );
					markerlist->marker[j] = NULL;
				}
			}
			Simex::Allocator::Free( sound->markerlist[i] );
		}
		sound->nummarkerlists = 0;
	}
	for ( i = 0; i < sound->nummarkerlists; ++i )
	{
		markerlist = sound->markerlist[i];
		for ( j = 0; j < markerlist->nummarkers; ++j )
		{
			if ( markerlist->marker[j] )
			{
				if ( startframe >= 0 )
				{
					if ( markerlist->marker[j]->position >= startframe && markerlist->marker[j]->position < startframe + frames )
						markerlist->marker[j]->position -= startframe;
					else
					{
						if ( markerlist->marker[j]->datasize > 0 )
							Simex::Allocator::Free( markerlist->marker[j]->data );
						Simex::Allocator::Free( markerlist->marker[j] );
						markerlist->marker[j] = NULL;
					}
				}
				else
				{
					if ( markerlist->marker[j]->position >= endframe )
					{
						if ( markerlist->marker[j]->datasize > 0 )
							Simex::Allocator::Free( markerlist->marker[j]->data );
						Simex::Allocator::Free( markerlist->marker[j] );
						markerlist->marker[j] = NULL;
					}
					else
						markerlist->marker[j]->position -= startframe;
				}
			}
		}
	}
	return 1;
}

int SIMEX_filtercalcpsxnumframes( SSOUND *sound )
{
	int frames = sound->numsamples;
	if ( frames % 28 )
		frames = ( frames / 28 + 1 ) * 28;
	if ( sound->loopend <= 0 )
		return frames + 56;
	else
		return frames + 28;
}

int SIMEX_filterremovesilentvagblocks( SSOUND *sound )
{
	int i, j;
	int first = 28;
	int tail = 28;
	if ( sound->samplerep != SIMEX_VAG_BLK )
		return 0;
	if ( sound->numsamples < 28 )
		return 0;
	if ( sound->numsamples < 56 )
		tail = 0;
	for ( i = 0; i < sound->channels; ++i )
	{
		for ( j = 0; j < 28; ++j )
		{
			if ( sound->sample[i][j] )
				first = 0;
		}
	}
	if ( sound->loopend > 0 )
		tail = 0;
	else
	{
		for ( i = 0; i < sound->channels; ++i )
		{
			for ( j = 0; j < 28; ++j )
			{
				if ( sound->sample[i][sound->numsamples - 1 - j] )
					tail = 0;
			}
		}
	}
	return SIMEX_filterclipsectionsound( sound, first, sound->numsamples - ( first + tail ) );
}
