#include "simexi.h"

double mpegsamplerate[2][4] =
{
	{ 22.05, 24.0, 16.0, 0.0 },
	{ 44.1, 48.0, 32.0, 0.0 }
};

int mpegbitrate[2][3][15] =
{
	{
		{ 0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256 },
		{ 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 },
		{ 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 }
	},
	{
		{ 0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448 },
		{ 0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384 },
		{ 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320 }
	}
};

int SIMEXI_mpegparseheader( unsigned int header, MPEGAUDIOHDR *mpegheader )
{
	if ( ( header & 0xffe00000 ) != 0xffe00000 )
		return 0;

	mpegheader->layer = 4 - ( ( header >> 17 ) & 3 );
	mpegheader->crc = !( ( header >> 16 ) & 1 );
	mpegheader->bitrateindex = ( header >> 12 ) & 15;
	mpegheader->padding = ( header >> 9 ) & 1;
	mpegheader->mode = ( header >> 6 ) & 3;
	mpegheader->modeext = ( header >> 4 ) & 3;
	if ( mpegheader->layer == 4 )
		return 0;
	if ( mpegheader->bitrateindex == 15 )
		return 0;
	mpegheader->version = ( header >> 19 ) & 3;
	if ( mpegheader->version == 1 )
		return 0;
	mpegheader->samplerateindex = ( header >> 10 ) & 3;
	if ( mpegheader->samplerateindex == 3 )
		return 0;

	mpegheader->channels = ( mpegheader->mode != 3 ) + 1;
	mpegheader->samplerate = (unsigned short)( mpegsamplerate[1][mpegheader->samplerateindex] * 1000.0 );
	if ( mpegheader->version == 2 )
		mpegheader->samplerate >>= 1;
	if ( mpegheader->version == 0 )
		mpegheader->samplerate >>= 2;
	if ( !mpegheader->bitrateindex )
		return 0;
	if ( mpegheader->version == 3 )
		mpegheader->bitrate = mpegbitrate[1][mpegheader->layer - 1][mpegheader->bitrateindex];
	else
		mpegheader->bitrate = mpegbitrate[0][mpegheader->layer - 1][mpegheader->bitrateindex];

	if ( mpegheader->layer == 1 )
	{
		mpegheader->framesize = mpegheader->bitrate * 12000U / mpegheader->samplerate;
		mpegheader->framesize = ( mpegheader->framesize + mpegheader->padding ) * 4;
		mpegheader->framesamples = 384;
	}
	else
	{
		mpegheader->framesamples = 1152;
		mpegheader->framesize = mpegheader->bitrate * 144000U / mpegheader->samplerate;
		if ( mpegheader->layer == 3 && mpegheader->version != 3 )
		{
			mpegheader->framesize >>= 1;
			mpegheader->framesamples = 576;
		}
		if ( mpegheader->padding )
			++mpegheader->framesize;
	}
	mpegheader->framesize -= 4;
	return mpegheader->framesize;
}
