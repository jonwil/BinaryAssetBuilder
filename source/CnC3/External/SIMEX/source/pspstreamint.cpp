#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutpspstreamIntermediate()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = 0;
		about->Unknown008[1] = -1;
		about->importsamplereps[0] = SIMEX_S16L_BLK;
		about->importsamplereps[1] = SIMEX_EAXA_BLK;
		about->importsamplereps[2] = SIMEX_MT_BLK;
		about->importsamplereps[3] = SIMEX_MT5_BLK;
		about->importsamplereps[4] = SIMEX_EALAYER3;
		about->importsamplereps[5] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = -1;
		about->exportsamplereps[0] = SIMEX_S16L_BLK;
		about->exportsamplereps[1] = SIMEX_EAXA_BLK;
		about->exportsamplereps[2] = SIMEX_MT_BLK;
		about->exportsamplereps[3] = SIMEX_MT5_BLK;
		if ( simexgplcodeavailable )
		{
			about->exportsamplereps[4] = SIMEX_EALAYER3;
			about->exportsamplereps[5] = -1;
		}
		else
		{
			about->exportsamplereps[4] = -1;
		}
		about->Unknown040 = 1;
		about->Unknown044 = 1;
		about->maxchannels = 6;
		about->canimport = 1;
		about->Unknown084_22 = 1;
		about->Unknown084_23 = 1;
		about->Unknown088_2 = 1;
		about->Unknown084_21 = 1;
		about->playlocmaincpu = 1;
		about->playlocdsp = 1;
		strcpy( about->name, "pspstreamint" );
		strcpy( about->description, "SND PSP stream inter. (SND9 AEMS)" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int ispspstreamIntermediate( GSTREAM *g )
{
	return isstream( g, 13, 0 );
}

int infopspstreamIntermediate( SINSTANCE *instance, SINFO **info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	return infostream( instance, info, 13, 0 );
}

int readpspstreamIntermediate( SINSTANCE *instance, SINFO *info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from an element other than 0 was made." );
		return 0;
	}
	return readstream( instance, info, 13, 37, 0 );
}

}
