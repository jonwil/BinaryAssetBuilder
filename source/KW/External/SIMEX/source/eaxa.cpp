#include "coda.h"

namespace SIMEX
{

struct XAFILTERPAIR
{
	short coeff1;
	short coeff2;
};

XAFILTERPAIR xafp[] =
{
	{ 0, 0 },
	{ 240, 0 },
	{ 460, -208 },
	{ 392, -220 }
};

void process_raw_block( MXAPACKET16 *packet )
{
	short shortval;
	unsigned int i;
	if ( *packet->psrc != 0xee )
		return;
	++packet->psrc;
	ReadSample( shortval, *(short *)packet->psrc, 1 );
	packet->sample1 = shortval;
	packet->psrc += 2;
	ReadSample( shortval, *(short *)packet->psrc, 1 );
	packet->sample2 = shortval;
	packet->psrc += 2;
	for ( i = 0; i < 28; ++i )
	{
		ReadSample( shortval, *(short *)packet->psrc, 1 );
		*packet->pdst = shortval;
		++packet->pdst;
		packet->psrc += 2;
	}
}

void decxa16c( MXAPACKET16 *packet )
{
	int sample, shift, coeff1, coeff2;
	unsigned char *ptr;
	short *limit;
	ptr = packet->psrc;
	while ( packet->numframes > 0 )
	{
		if ( *ptr == 0xee )
		{
			process_raw_block( packet );
			packet->numframes -= 28;
		}
		else
		{
			packet->numframes -= 28;
			// SDK bug: The predictor index is not checked against the four filter pairs.
			shift = *packet->psrc >> 4;
			coeff1 = xafp[shift].coeff1;
			coeff2 = xafp[shift].coeff2;
			shift = ( *packet->psrc & 15 ) + 8;
			limit = packet->pdst + 28;
			++packet->psrc;
			while ( packet->pdst < limit )
			{
				sample = *packet->psrc >> 4;
				sample = ( sample << 28 ) >> shift;
				sample += packet->sample1 * coeff1 + packet->sample2 * coeff2;
				sample >>= 8;
				if ( sample < -32768 )
					sample = -32768;
				else if ( sample > 32767 )
					sample = 32767;
				packet->pdst[0] = (short)sample;
				packet->sample2 = (short)sample;

				sample = ( *packet->psrc << 28 ) >> shift;
				sample += packet->sample2 * coeff1 + packet->sample1 * coeff2;
				sample >>= 8;
				if ( sample < -32768 )
					sample = -32768;
				else if ( sample > 32767 )
					sample = 32767;
				packet->pdst[1] = (short)sample;
				packet->sample1 = (short)sample;
				++packet->psrc;
				packet->pdst += 2;
			}
		}
		ptr = packet->psrc;
	}
}

void *CEAXABLKDec::operator new( unsigned int size )
{
	return CODANew( size );
}

void CEAXABLKDec::operator delete( void *p )
{
	CODADelete( p );
}

CEAXABLKDec::CEAXABLKDec()
{
	xav.sampledatasize = 0;
	xav.numsamples = 0;
	xav.residual = 0;
	xap.sample1 = 0;
	xap.sample2 = 0;
}

int CEAXABLKDec::Feed( void *data, int size, int samples )
{
	if ( !data )
		return -1;
	if ( xav.numsamples )
		return -1;
	else
		xav.numsamples = samples;
	xav.sampledatasize = size;
	xap.psrc = (unsigned char *)data;
	return 0;
}

int CEAXABLKDec::Decode( short *dest[], int samples )
{
	int decoded = 0;
	int partial = 0;
	int i, tocopy;
	short *out;
	xap.pdst = dest[0];
	if ( !xav.numsamples )
		return 0;
	int remaining = samples < xav.numsamples ? samples : xav.numsamples;
	if ( xav.residual )
	{
		if ( xav.residual <= remaining )
			tocopy = xav.residual;
		else
			tocopy = remaining;
		for ( i = 0; i < tocopy; ++i )
		{
			*xap.pdst = *xav.presidue;
			++xap.pdst;
			++xav.presidue;
		}
		xav.numsamples -= tocopy;
		xav.residual -= tocopy;
		remaining -= tocopy;
		decoded += tocopy;
	}
	i = remaining / 28 * 28;
	xap.numframes = i;
	partial = remaining - xap.numframes;
	if ( xap.numframes > 0 )
	{
		decxa16c( &xap );
		xav.numsamples -= i;
		decoded += i;
	}
	if ( partial > 0 )
	{
		out = xap.pdst;
		xap.pdst = &xav.xablock[2];
		xap.numframes = partial;
		decxa16c( &xap );
		xav.numsamples -= partial;
		xav.presidue = xap.pdst + xap.numframes;
		xav.residual = -xap.numframes;
		xap.pdst -= 28;
		for ( i = 0; i < partial; ++i )
			out[i] = xap.pdst[i];
		decoded += partial;
	}
	if ( xav.numsamples <= 0 )
		xav.residual = 0;
	return decoded;
}

XA16STATE CEAXABLKDec::GetState()
{
	XA16STATE state;
	state.sample1 = xap.sample1;
	state.sample2 = xap.sample2;
	return state;
}

void CEAXABLKDec::SetState( XA16STATE *state )
{
	xap.sample1 = state->sample1;
	xap.sample2 = state->sample2;
}

}
