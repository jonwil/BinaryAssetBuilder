#include <string.h>

#include "simexi.h"

namespace Simex
{

int AboutWiiBankIntermediate( SABOUT *about )
{
	about->Unknown000[0] = 5;
	about->Unknown000[1] = -1;
	about->Unknown008[0] = 0;
	about->Unknown008[1] = -1;
	about->importsamplereps[0] = SIMEX_XAS_INT;
	about->importsamplereps[1] = SIMEX_XAS0_INT;
	about->importsamplereps[2] = SIMEX_EALAYER3_INT;
	about->importsamplereps[3] = SIMEX_EALAYER30_INT;
	about->importsamplereps[4] = SIMEX_S16B_INT;
	about->importsamplereps[5] = -1;
	about->Unknown020[0] = -1;
	about->Unknown028[0] = -1;
	about->exportsamplereps[0] = -1;
	about->Unknown040 = 0xFFFF;
	about->Unknown044 = 1;
	about->maxchannels = 6;
	about->canimport = 1;
	about->Unknown084_23 = 1;
	about->Unknown088_2 = 1;
	about->Unknown084_18 = 1;
	about->Unknown084_20 = 1;
	strcpy( about->name, "wiibankint" );
	strcpy( about->description, "SND Wii bank inter. (SND10 AEMS)" );
	return 1;
}

int IsWiiBankIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	return isbank( g, 1, 17 );
}

int OpenWiiBankIntermediate( SINSTANCE *instance )
{
	return OpenBank( instance, 1 );
}

int InfoWiiBankIntermediate( SINSTANCE *instance, SINFO **info, int element )
{
	return infobank( instance, info, element, 17, 1 );
}

int ReadWiiBankIntermediate( SINSTANCE *instance, SINFO *info, int element )
{
	return readbank( instance, info, element, 17, 38, 1 );
}

}
