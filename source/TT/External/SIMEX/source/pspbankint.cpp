#include <string.h>

#include "simexi.h"

namespace Simex
{

int aboutpspbankIntermediate( SABOUT *about )
{
	about->Unknown000[0] = 4;
	about->Unknown000[1] = -1;
	about->Unknown008[0] = 1;
	about->Unknown008[1] = -1;
	about->importsamplereps[0] = SIMEX_S16L_BLK;
	about->importsamplereps[1] = SIMEX_EAXA_BLK;
	about->importsamplereps[2] = SIMEX_MT_BLK;
	about->importsamplereps[3] = SIMEX_VAG_BLK;
	about->importsamplereps[4] = SIMEX_MT5_BLK;
	about->importsamplereps[5] = SIMEX_EALAYER3;
	about->importsamplereps[6] = -1;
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
	about->playlocmaincpu = 1;
	about->playlocdsp = 1;
	strcpy( about->name, "pspbankint" );
	strcpy( about->description, "SND PSP bank intermediate (SND10 AEMS)" );
	return 1;
}

int ispspbankIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g )
{
	return isbank( g, 0, 13 );
}

int OpenPspBankIntermediate( SINSTANCE *instance )
{
	return OpenBank( instance, 0 );
}

int infopspbankIntermediate( SINSTANCE *instance, SINFO **info, int element )
{
	return infobank( instance, info, element, 13, 0 );
}

int readpspbankIntermediate( SINSTANCE *instance, SINFO *info, int element )
{
	return readbank( instance, info, element, 13, 37, 0 );
}

}
