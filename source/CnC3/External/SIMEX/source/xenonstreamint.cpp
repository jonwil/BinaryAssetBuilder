#include <string.h>

#include "simexi.h"

namespace Simex
{

SABOUT *aboutxenonstreamIntermediate()
{
	SABOUT *about;

	about = (SABOUT *)galloc( sizeof( SABOUT ) );
	if ( about )
	{
		memset( about, 0, sizeof( SABOUT ) );
		about->Unknown000[0] = -1;
		about->Unknown008[0] = 1;
		about->Unknown008[1] = -1;
		about->importsamplereps[0] = SIMEX_XAS_INT;
		about->importsamplereps[1] = SIMEX_XAS0_INT;
		about->importsamplereps[2] = SIMEX_EALAYER3_INT;
		about->importsamplereps[3] = SIMEX_EALAYER30_INT;
		about->importsamplereps[4] = SIMEX_S16B_INT;
		about->importsamplereps[5] = SIMEX_EAXMA;
		about->importsamplereps[6] = -1;
		about->Unknown020[0] = -1;
		about->Unknown028[0] = 1;
		about->Unknown028[1] = -1;
		about->exportsamplereps[0] = -1;
		about->Unknown040 = 1;
		about->Unknown044 = 1;
		about->maxchannels = 6;
		about->canimport = 1;
		about->Unknown084_23 = 1;
		about->Unknown088_2 = 1;
		about->Unknown084_21 = 1;
		strcpy( about->name, "xenonstreamint" );
		strcpy( about->description, "SND Xenon stream inter. (SND10 AEMS)" );
	}
	else
		SIMEXI_setlasterr( "Couldn't allocate memory for SABOUT structure." );
	return about;
}

int isxenonstreamIntermediate( GSTREAM *g )
{
	return isstream( g, 12, 1 );
}

int infoxenonstreamIntermediate( SINSTANCE *instance, SINFO **info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to get info from an element other than 0 was made." );
		return 0;
	}
	return infostream( instance, info, 12, 1 );
}

int readxenonstreamIntermediate( SINSTANCE *instance, SINFO *info, int element )
{
	if ( element )
	{
		SIMEXI_setlasterr( "An attempt to read from an element other than 0 was made." );
		return 0;
	}
	return readstream( instance, info, 12, 38, 1 );
}

}
