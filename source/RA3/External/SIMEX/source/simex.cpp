#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <new>

#include "simexi.h"

SFILEDRIVER sfiledriver[] =
{
	{ aboutaiff, isaiff, Simex::ImportOpenStub, infoaiff, readaiff, closeaiff, Simex::WOpenStreamCmn, writeaiff, Simex::WCloseStreamCmn, 1 },
	{ aboutwave, iswave, Simex::ImportOpenStub, infowave, readwave, closewave, Simex::WOpenStreamCmn, writewave, Simex::WCloseStreamCmn, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ aboutcdxa, iscdxa, Simex::ImportOpenStub, infocdxa, readcdxa, closecdxa, Simex::WOpenStreamCmn, writecdxa, Simex::WCloseStreamCmn, 1 },
	{ aboutvag, isvag, Simex::ImportOpenStub, infovag, readvag, closevag, Simex::WOpenStreamCmn, writevag, Simex::WCloseStreamCmn, 1 },
	{ aboutraw, israw, Simex::ImportOpenStub, inforaw, readraw, closeraw, Simex::WOpenStreamCmn, writeraw, Simex::WCloseStreamCmn, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ Simex::aboutpcbank, Simex::ispcbank, Simex::OpenPcBank, Simex::infopcbank, Simex::readpcbank, Simex::CloseBankCmn, Simex::WOpenBankCmn, Simex::writepcbank, Simex::wclosepcbank, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ Simex::aboutpcstream, Simex::ispcstream, Simex::ImportOpenStub, Simex::infopcstream, Simex::readpcstream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::writepcstream, Simex::WCloseStreamCmn, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0 },
	{ Simex::aboutps2bank, Simex::isps2bank, Simex::OpenPs2Bank, Simex::infops2bank, Simex::readps2bank, Simex::CloseBankCmn, Simex::WOpenBankCmn, Simex::writeps2bank, Simex::wcloseps2bank, 1 },
	{ Simex::aboutps2stream, Simex::isps2stream, Simex::ImportOpenStub, Simex::infops2stream, Simex::readps2stream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::writeps2stream, Simex::WCloseStreamCmn, 1 },
	{ Simex::aboutgcbank, Simex::isgcbank, Simex::OpenGcBank, Simex::infogcbank, Simex::readgcbank, Simex::CloseBankCmn, Simex::WOpenBankCmn, Simex::writegcbank, Simex::wclosegcbank, 1 },
	{ Simex::aboutgcstream, Simex::isgcstream, Simex::ImportOpenStub, Simex::infogcstream, Simex::readgcstream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::writegcstream, Simex::WCloseStreamCmn, 1 },
	{ Simex::aboutxboxbank, Simex::isxboxbank, Simex::OpenXboxBank, Simex::infoxboxbank, Simex::readxboxbank, Simex::CloseBankCmn, Simex::WOpenBankCmn, Simex::writexboxbank, Simex::wclosexboxbank, 1 },
	{ Simex::aboutxboxstream, Simex::isxboxstream, Simex::ImportOpenStub, Simex::infoxboxstream, Simex::readxboxstream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::writexboxstream, Simex::WCloseStreamCmn, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1 },
	{ aboutqtime, isqtime, Simex::ImportOpenStub, infoqtime, readqtime, closeqtime, NULL, NULL, NULL, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1 },
	{ NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 1 },
	{ aboutmpeg, ismpeg, Simex::ImportOpenStub, infompeg, readmpeg, closempeg, Simex::WOpenStreamCmn, writempeg, Simex::WCloseStreamCmn, 1 },
	{ Simex::aboutsndstream, Simex::issndstream, Simex::ImportOpenStub, Simex::infosndstream, Simex::readsndstream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::writesndstream, Simex::WCloseStreamCmn, 1 },
	{ Simex::aboutxenonbank, Simex::isxenonbank, Simex::OpenXenonBank, Simex::infoxenonbank, Simex::readxenonbank, Simex::CloseBankCmn, Simex::WOpenBankCmn, Simex::writexenonbank, Simex::wclosexenonbank, 1 },
	{ Simex::aboutpspbank, Simex::ispspbank, Simex::OpenPspBank, Simex::infopspbank, Simex::readpspbank, Simex::CloseBankCmn, Simex::WOpenBankCmn, Simex::writepspbank, Simex::wclosepspbank, 1 },
	{ Simex::aboutxenonstream, Simex::isxenonstream, Simex::ImportOpenStub, Simex::infoxenonstream, Simex::readxenonstream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::writexenonstream, Simex::WCloseStreamCmn, 1 },
	{ Simex::AboutSndPlayer, Simex::ImportIsSndPlayer, Simex::ImportOpenStub, Simex::ImportInfoSndPlayer, Simex::ImportReadSndPlayer, Simex::ImportCloseSndPlayer, Simex::ExportOpenSndPlayer, Simex::ExportWriteSndPlayer, Simex::WCloseStreamCmn, 1 },
	{ Simex::aboutpspstream, Simex::ispspstream, Simex::ImportOpenStub, Simex::infopspstream, Simex::readpspstream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::writepspstream, Simex::WCloseStreamCmn, 1 },
	{ Simex::AboutImpResponse, Simex::ImportIsImpResponse, Simex::ImportOpenStub, Simex::ImportInfoImpResponse, Simex::ImportReadImpResponse, Simex::ImportCloseImpResponse, Simex::WOpenStreamCmn, Simex::ExportWriteImpResponse, Simex::WCloseStreamCmn, 1 },
	{ Simex::aboutpcbankIntermediate, Simex::ispcbankIntermediate, Simex::OpenPcBankIntermediate, Simex::infopcbankIntermediate, Simex::readpcbankIntermediate, Simex::CloseBankCmn, NULL, NULL, NULL, 1 },
	{ Simex::aboutpcstreamIntermediate, Simex::ispcstreamIntermediate, Simex::ImportOpenStub, Simex::infopcstreamIntermediate, Simex::readpcstreamIntermediate, Simex::CloseStreamCmn, NULL, NULL, NULL, 1 },
	{ Simex::aboutxenonbankIntermediate, Simex::isxenonbankIntermediate, Simex::OpenXenonBankIntermediate, Simex::infoxenonbankIntermediate, Simex::readxenonbankIntermediate, Simex::CloseBankCmn, NULL, NULL, NULL, 1 },
	{ Simex::aboutxenonstreamIntermediate, Simex::isxenonstreamIntermediate, Simex::ImportOpenStub, Simex::infoxenonstreamIntermediate, Simex::readxenonstreamIntermediate, Simex::CloseStreamCmn, NULL, NULL, NULL, 1 },
	{ Simex::aboutpspbankIntermediate, Simex::ispspbankIntermediate, Simex::OpenPspBankIntermediate, Simex::infopspbankIntermediate, Simex::readpspbankIntermediate, Simex::CloseBankCmn, NULL, NULL, NULL, 1 },
	{ Simex::aboutpspstreamIntermediate, Simex::ispspstreamIntermediate, Simex::ImportOpenStub, Simex::infopspstreamIntermediate, Simex::readpspstreamIntermediate, Simex::CloseStreamCmn, NULL, NULL, NULL, 1 },
	{ Simex::AboutPs3Bank, Simex::IsPs3Bank, Simex::OpenPs3Bank, Simex::InfoPs3Bank, Simex::ReadPs3Bank, Simex::CloseBankCmn, Simex::WOpenBankCmn, Simex::WritePs3Bank, Simex::WClosePs3Bank, 1 },
	{ Simex::AboutPs3Stream, Simex::IsPs3Stream, Simex::ImportOpenStub, Simex::InfoPs3Stream, Simex::ReadPs3Stream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::WritePs3Stream, Simex::WCloseStreamCmn, 1 },
	{ Simex::AboutPs3BankIntermediate, Simex::IsPs3BankIntermediate, Simex::OpenPs3BankIntermediate, Simex::InfoPs3BankIntermediate, Simex::ReadPs3BankIntermediate, Simex::CloseBankCmn, NULL, NULL, NULL, 1 },
	{ Simex::AboutPs3StreamIntermediate, Simex::IsPs3StreamIntermediate, Simex::ImportOpenStub, Simex::InfoPs3StreamIntermediate, Simex::ReadPs3StreamIntermediate, Simex::CloseStreamCmn, NULL, NULL, NULL, 1 },
	{ Simex::AboutWiiBank, Simex::IsWiiBank, Simex::OpenWiiBank, Simex::InfoWiiBank, Simex::ReadWiiBank, Simex::CloseBankCmn, Simex::WOpenBankCmn, Simex::WriteWiiBank, Simex::WCloseWiiBank, 1 },
	{ Simex::AboutWiiStream, Simex::IsWiiStream, Simex::ImportOpenStub, Simex::InfoWiiStream, Simex::ReadWiiStream, Simex::CloseStreamCmn, Simex::WOpenStreamCmn, Simex::WriteWiiStream, Simex::WCloseStreamCmn, 1 },
	{ Simex::AboutWiiBankIntermediate, Simex::IsWiiBankIntermediate, Simex::OpenWiiBankIntermediate, Simex::InfoWiiBankIntermediate, Simex::ReadWiiBankIntermediate, Simex::CloseBankCmn, NULL, NULL, NULL, 1 },
	{ Simex::AboutWiiStreamIntermediate, Simex::IsWiiStreamIntermediate, Simex::ImportOpenStub, Simex::InfoWiiStreamIntermediate, Simex::ReadWiiStreamIntermediate, Simex::CloseStreamCmn, NULL, NULL, NULL, 1 },
};

char *samplerepnames[] =
{
	"Signed 16-Bit Little-Endian Interleaved",
	"Signed 16-Bit Big-Endian Interleaved",
	"Signed 8-Bit Interleaved",
	NULL,
	"MicroTalk Block (10:1)",
	"Sony VAG Block (3.5:1)",
	NULL,
	"Signed 16-Bit Big-Endian Block",
	"Signed 16-Bit Little-Endian Block",
	"Signed 8-Bit Block",
	"EA-XA Block (3.7:1)",
	"Unsigned 8-Bit Interleaved",
	"CD-XA Interleaved (3.5:1)",
	"DVI Interleaved (4:1)",
	NULL,
	NULL,
	"MPEG Layer 3",
	NULL,
	"GameCube ADPCM (3.5:1)",
	"Signed 24-Bit Little-Endian Interleaved",
	"Xbox ADPCM (3.5:1)",
	"Signed 24-Bit Big-Endian Interleaved",
	"MicroTalk Block (5:1)",
	"EALayer3 (Modified MPEG Layer 3)",
	"XAS Interleaved (XA Seekable)",
	"EALayer3 Interleaved (Modified MP3)",
	"ATRAC3 Interleaved ",
	"ATRAC3plus Interleaved ",
	"EA-XMA ",
	"XAS Interleaved (Version 1)",
	"EALayer3 Interleaved (Version 1)",
	"EALayer3 Interleaved (Version 2) PCM",
	"EALayer3 Interleaved (Version 2) Spike",
	"Unknown",
};

char *samplerepswitches[] =
{
	"s16l_int",
	"s16b_int",
	"s8_int",
	NULL,
	"mt_blk",
	"vag_blk",
	NULL,
	"s16b_blk",
	"s16l_blk",
	"s8_blk",
	"eaxa_blk",
	"u8_int",
	"cdxa",
	"dvi_int",
	NULL,
	NULL,
	"layer3",
	NULL,
	"gcadpcm",
	"s24l_int",
	"xboxadpcm",
	"s24b_int",
	"mt5_blk",
	"ealayer3",
	"xas0_int",
	"ealayer30_int",
	"atrac3_int",
	"atrac3plus_int",
	"eaxma",
	"xas_int",
	"ealayer3_int",
	"ealayer3pcm_int",
	"ealayer3spike_int",
	"Unknown",
};

char sampledatapackingnames[][32] =
{
	"",
	"Interleaved",
	"Block",
};

SAMPLEREPINFO simexsamplerepinfo[] =
{
	{ SIMEX_S16L_INT, 0, 2, 1, 1, 1 },
	{ SIMEX_S16B_INT, 0, 2, 1, 2, 1 },
	{ SIMEX_S8_INT, 0, 1, 1, 0, 1 },
	{ 0, 1, 0, 0, 0, 1 },
	{ SIMEX_MT_BLK, 3, 5, 0, 0, 2 },
	{ SIMEX_VAG_BLK, 4, 0, 0, 0, 2 },
	{ 0, 5, 0, 0, 0, 2 },
	{ SIMEX_S16B_BLK, 0, 2, 1, 2, 2 },
	{ SIMEX_S16L_BLK, 0, 2, 1, 1, 2 },
	{ SIMEX_S8_BLK, 0, 1, 1, 0, 2 },
	{ SIMEX_EAXA_BLK, 1, 0, 0, 0, 2 },
	{ SIMEX_U8_INT, 0, 1, 2, 0, 1 },
	{ SIMEX_CDXA_INT, 2, 0, 0, 0, 0 },
	{ SIMEX_DVI_INT, 6, 0, 0, 0, 1 },
	{ SIMEX_LAYER1, 7, 0, 0, 0, 0 },
	{ SIMEX_LAYER2, 8, 0, 0, 0, 0 },
	{ SIMEX_LAYER3, 9, 0, 0, 0, 0 },
	{ 17, 10, 0, 0, 0, 0 },
	{ SIMEX_GCADPCM, 11, 0, 0, 0, 0 },
	{ SIMEX_S24L_INT, 0, 3, 1, 1, 1 },
	{ SIMEX_XBOXADPCM, 13, 0, 0, 0, 0 },
	{ SIMEX_S24B_INT, 0, 3, 1, 2, 1 },
	{ SIMEX_MT5_BLK, 3, 4, 0, 0, 2 },
	{ SIMEX_EALAYER3, 14, 0, 0, 0, 2 },
	{ SIMEX_XAS0_INT, 15, 0, 0, 0, 2 },
	{ SIMEX_EALAYER30_INT, 14, 0, 0, 0, 2 },
	{ SIMEX_ATRAC3_INT, 16, 0, 0, 0, 1 },
	{ SIMEX_ATRAC3PLUS_INT, 17, 0, 0, 0, 1 },
	{ SIMEX_EAXMA, 18, 0, 0, 0, 2 },
	{ SIMEX_XAS_INT, 15, 0, 0, 0, 2 },
	{ SIMEX_EALAYER3_INT, 14, 0, 0, 0, 2 },
	{ SIMEX_EALAYER3PCM_INT, 14, 0, 0, 0, 2 },
	{ SIMEX_EALAYER3SPIKE_INT, 14, 0, 0, 0, 2 },
};

static char errorstr[256] = "No Error";

extern const int schancfg3d[][6] =
{
	{ 0 },
	{ 57344, 8192 },
	{ 57344, 8192, 32768 },
	{ 57344, 8192, 40960, 24576 },
	{ 57344, 0, 8192, 40960, 24576, 0 },
	{ 57344, 0, 8192, 40960, 24576, 0 },
};

static const char sampletypenames[][32] =
{
	"PCM",
	"EA XA",
	"CD XA",
	"MicroTalk",
	"VAG",
	"N64",
	"DVI",
	"Layer 1",
	"Layer 2",
	"Layer 3",
	"Vorbis",
	"GC ADPCM",
	"24-bit",
	"XBOX ADPCM",
	"EA Layer 3",
	"XAS",
	"Atrac3",
	"Atrac3plus",
	"EA-XMA",
};

static const char samplesizenames[][32] =
{
	"",
	"8 bit",
	"16 bit",
	"24 bit",
	"5:1",
	"10:1",
};

static const char samplesignnames[][32] =
{
	"",
	"Signed",
	"Unsigned",
};

static const char samplebyteordernames[][32] =
{
	"",
	"Intel",
	"Motorola",
};

void ( *SIMEXwarningcb )( char *message );
void ( *SIMEXprogresscb )( int percent );
int relevantattributes[SIMEX_NUMFILEFORMATS][4];
char shortsamplerepnamebuf[256];
int SIMEXallowillegal;
int SIMEXauditionabouts;
int relevantbuilt;

static void SIMEXI_buildrelevantattributes();
static void SIMEXI_buildfileformatattributes( int fileformat );

int Simex::WOpenStreamCmn( SINSTANCE *instance )
{
	instance->g = FileHandle::WOpen( instance->filename );
	if ( !instance->g )
	{
		SIMEXI_setlasterr( "Error opening file in SIMEX_open()." );
		return 0;
	}
	return 1;
}

int Simex::WCloseStreamCmn( SINSTANCE *instance )
{
	int result = 1;
	if ( instance->g )
	{
		if ( !FileHandle::Close( instance->g ) )
		{
			SIMEXI_setlasterr( "Error closing file in SIMEX_wclose()." );
			result = 0;
		}
		instance->g = NULL;
	}
	return result;
}

int Simex::ImportOpenStub( SINSTANCE *instance )
{
	return 1;
}

int SIMEX_about( int fileformat, SABOUT *about )
{
	if ( !about )
	{
		SIMEXI_setlasterr( "A NULL SABOUT was passed to SIMEX_about." );
		return 0;
	}
	if ( fileformat < 0 || fileformat >= SIMEX_NUMFILEFORMATS )
	{
		SIMEXI_setlasterr( "The file format passed to SIMEX_about is not supported." );
		return 0;
	}
	if ( !sfiledriver[fileformat].about )
	{
		SIMEXI_setlasterr( "The file format passed to SIMEX_about is not supported." );
		return 0;
	}
	memset( about, 0, sizeof( SABOUT ) );
	return sfiledriver[fileformat].about( about );
}

int SIMEX_id( const char *filename, __int64 offset )
{
	int id = -1;
	int best = 0;
	int confidence = 0;
	Simex::FileHandle *g = Simex::FileHandle::Open( filename );
	if ( g )
		Simex::FileHandle::Seek( g, offset );
	int ignore[] = { SIMEX_MPEG };
	int i;
	for ( i = 0; i < SIMEX_NUMFILEFORMATS; i++ )
	{
		int test = 1;
		int j;
		for ( j = 0; j < 1; j++ )
		{
			if ( i == ignore[j] )
			{
				test = 0;
				break;
			}
		}
		if ( test )
		{
			if ( sfiledriver[i].is && sfiledriver[i].enabled )
			{
				confidence = sfiledriver[i].is( filename, offset, g );
				if ( confidence > best )
				{
					best = confidence;
					id = i;
				}
				if ( g )
					Simex::FileHandle::Seek( g, offset );
			}
			if ( confidence == 100 )
			{
				break;
			}
		}
	}
	if ( best != 100 )
	{
		int k;
		for ( k = 0; k < 1; k++ )
		{
			if ( sfiledriver[ignore[k]].is && sfiledriver[ignore[k]].enabled )
			{
				confidence = sfiledriver[ignore[k]].is( filename, offset, g );
				if ( confidence > best )
				{
					best = confidence;
					id = ignore[k];
				}
				if ( g )
					Simex::FileHandle::Seek( g, offset );
			}
			if ( confidence == 100 )
			{
				break;
			}
		}
	}
	if ( g )
		Simex::FileHandle::Close( g );
	return id;
}

int SIMEX_open( const char *filename, __int64 offset, int fileformat, SINSTANCE **instance )
{
	int result = 0;
	if ( fileformat < 0 || fileformat >= SIMEX_NUMFILEFORMATS || !sfiledriver[fileformat].open )
	{
		SIMEXI_setlasterr( "The file format passed to SIMEX_open is not supported." );
		return 0;
	}
	*instance = (SINSTANCE *)Simex::Allocator::Alloc( sizeof( SINSTANCE ) );
	if ( *instance )
	{
		memset( *instance, 0, sizeof( SINSTANCE ) );
		( *instance )->numelements = 1;
		( *instance )->startpos = offset;
		( *instance )->fileformat = fileformat;
		strcpy( ( *instance )->filename, filename );
		( *instance )->g = Simex::FileHandle::Open( filename );
		if ( ( *instance )->g )
			Simex::FileHandle::Seek( ( *instance )->g, offset );
		result = sfiledriver[fileformat].open( *instance );
	}
	else
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for a SINSTANCE structure." );
	}
	if ( result <= 0 )
	{
		if ( *instance && ( *instance )->g )
			Simex::FileHandle::Close( ( *instance )->g );
		if ( *instance )
		{
			Simex::Allocator::Free( *instance );
			*instance = NULL;
		}
	}
	return result;
}

int SIMEX_info( SINSTANCE *instance, SINFO **info, int element )
{
	int result;
	if ( instance->fileformat < 0 || instance->fileformat >= SIMEX_NUMFILEFORMATS || !sfiledriver[instance->fileformat].info )
	{
		*info = NULL;
		SIMEXI_setlasterr( "The file format passed to SIMEX_info is not supported." );
		return 0;
	}
	Simex::FileHandle::Seek( instance->g, instance->startpos );
	result = sfiledriver[instance->fileformat].info( instance, info, element );
	return result;
}

int SIMEX_read( SINSTANCE *instance, SINFO *info, int element )
{
	if ( !info )
	{
		SIMEXI_setlasterr( "A NULL SINFO structure was passed to SIMEX_read." );
		return 0;
	}
	if ( instance->fileformat < 0 || instance->fileformat >= SIMEX_NUMFILEFORMATS || !sfiledriver[instance->fileformat].read )
	{
		SIMEXI_setlasterr( "The file format passed to SIMEX_read is not supported." );
		return 0;
	}
	Simex::FileHandle::Seek( instance->g, instance->startpos );
	return sfiledriver[instance->fileformat].read( instance, info, element );
}

int SIMEX_close( SINSTANCE *instance )
{
	int result = 0;
	if ( instance->fileformat < 0 || instance->fileformat >= SIMEX_NUMFILEFORMATS || !sfiledriver[instance->fileformat].close )
	{
		SIMEXI_setlasterr( "The file format passed to SIMEX_close is not supported." );
	}
	else if ( sfiledriver[instance->fileformat].close( instance ) )
	{
		result = 1;
	}
	if ( instance->g && !Simex::FileHandle::Close( instance->g ) )
	{
		if ( result )
			SIMEXI_setlasterr( "Problem closing Simex::FileHandle." );
		result = 0;
	}
	if ( instance->output && !Simex::FileHandle::Close( instance->output ) )
	{
		if ( result )
			SIMEXI_setlasterr( "Problem closing Simex::FileHandle." );
		result = 0;
	}
	if ( !Simex::Allocator::Free( instance ) )
	{
		if ( result )
			SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
		result = 0;
	}
	return result;
}

int SIMEX_create( const char *filename, int fileformat, SINSTANCE **instance )
{
	*instance = NULL;
	if ( fileformat < 0 || fileformat >= SIMEX_NUMFILEFORMATS || !sfiledriver[fileformat].wopen )
	{
		SIMEXI_setlasterr( "The file format passed to SIMEX_create is not supported." );
	}
	else
	{
		*instance = (SINSTANCE *)Simex::Allocator::Alloc( sizeof( SINSTANCE ) );
		if ( !*instance )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory for a SINSTANCE structure." );
		}
		else
		{
			memset( *instance, 0, sizeof( SINSTANCE ) );
			strcpy( ( *instance )->filename, filename );
			( *instance )->fileformat = fileformat;
			if ( sfiledriver[fileformat].wopen( *instance ) > 0 )
				return 1;
		}
	}
	if ( *instance )
		Simex::Allocator::Free( *instance );
	*instance = NULL;
	return 0;
}

int SIMEX_write( SINSTANCE *instance, SINFO *info, int element )
{
	SINFO *test = NULL;
	SINFO *orig = NULL;
	SSOUND *cursound = NULL;
	int ret = 1;
	SABOUT formatabout;
	int numlocs;
	int i;
	int j;
	SMARKERLIST *markerlist;
	if ( !SIMEX_about( instance->fileformat, &formatabout ) )
	{
		ret = 0;
		goto exit;
	}
	numlocs = formatabout.playlocdefault + formatabout.playlocspu + formatabout.playlocmaincpu + formatabout.playlociopcpu + formatabout.playlocds2dhw +
		formatabout.playlocds3dhw + formatabout.playlocdsp + formatabout.playlocram + formatabout.playlocstream + formatabout.playlocgigasample;
	for ( i = 0; i < info->numsounds; i++ )
	{
		cursound = info->sound[i];
		if ( cursound->samplerate <= 0 )
		{
			SIMEXI_setlasterr( "Invalid sample rate detected." );
			ret = 0;
			goto exit;
		}
		if ( cursound->channels <= 0 )
		{
			SIMEXI_setlasterr( "Invalid number of channels detected." );
			ret = 0;
			goto exit;
		}
		if ( cursound->numsamples < 0 )
		{
			SIMEXI_setlasterr( "Invalid length detected." );
			ret = 0;
			goto exit;
		}
		if ( cursound->quality < 0 )
		{
			SIMEXI_setlasterr( "Invalid bit rate detected." );
			ret = 0;
			goto exit;
		}
		if ( cursound->channels > formatabout.maxchannels )
		{
			SIMEXI_setlasterr( "This exporter is not capable of writing a file with this many channels in it." );
			ret = 0;
			goto exit;
		}
		if ( !SIMEX_samplerepexpsupported( instance->fileformat, cursound->samplerep ) )
		{
			SIMEXI_setlasterr( "This exporter does not support the sample representation specified." );
			ret = 0;
			goto exit;
		}
		if ( !SIMEXI_rendermodesupported( instance->fileformat, cursound ) )
		{
			ret = 0;
			goto exit;
		}
		if ( !numlocs )
		{
			cursound->playloc = SIMEX_PLAYLOC_DEFAULT;
		}
		if ( cursound->samplerep == SIMEX_LAYER1 && cursound->samplerate != 32000 && cursound->samplerate != 44100 && cursound->samplerate != 48000 )
		{
			SIMEXI_setlasterr( "Samples compressed with MPEG Layers 1/2 must be 32000, 44100, or 48000 Hertz sources." );
			ret = 0;
			goto exit;
		}
		if ( cursound->samplerep == SIMEX_LAYER2 && cursound->samplerate != 16000 && cursound->samplerate != 22050 && cursound->samplerate != 24000 &&
			cursound->samplerate != 32000 && cursound->samplerate != 44100 && cursound->samplerate != 48000 )
		{
			SIMEXI_setlasterr( "Samples compressed with MPEG Layer 2 must be 16000, 22050, 24000, 32000, 44100, or 48000 Hertz sources." );
			ret = 0;
			goto exit;
		}
		if ( cursound->samplerep == SIMEX_EAXMA )
		{
			int oldrate = info->sound[i]->samplerate;
			SIMEXFILTERPARAM param;
			if ( cursound->samplerate > 48000 )
			{
				orig = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
				if ( !orig )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
					goto exit;
				}
				if ( !SIMEX_copysinfo( orig, info ) )
				{
					goto exit;
				}
				param.value = 48000;
				SIMEX_filterssound( info->sound[i], SIMEX_FILTER_RESAMPLE, &param );
				SIMEXI_warningcb( "Out-of-range EA-XMA sample rate of %i detected.  Max is 48000. Resampling to %i...\n", oldrate, param.value );
			}
		}
		if ( cursound->samplerep == SIMEX_LAYER3 || cursound->samplerep == SIMEX_EALAYER3 || cursound->samplerep == SIMEX_EALAYER30_INT ||
			cursound->samplerep == SIMEX_EALAYER3_INT || cursound->samplerep == SIMEX_EALAYER3PCM_INT ||
			cursound->samplerep == SIMEX_EALAYER3SPIKE_INT )
		{
			int oldrate;
			SIMEXFILTERPARAM param;
			if ( ( cursound->samplerep == SIMEX_EALAYER3 || cursound->samplerep == SIMEX_EALAYER30_INT || cursound->samplerep == SIMEX_EALAYER3_INT || cursound->samplerep == SIMEX_EALAYER3PCM_INT ||
				cursound->samplerep == SIMEX_EALAYER3SPIKE_INT ) &&
				cursound->tssize > 0 )
			{
				SIMEXI_setlasterr( "Time stretch cannot be applied to EALayer3 compressed samples." );
				ret = 0;
				goto exit;
			}
			oldrate = info->sound[i]->samplerate;
			if ( ( cursound->samplerep == SIMEX_EALAYER3 || cursound->samplerep == SIMEX_EALAYER30_INT || cursound->samplerep == SIMEX_EALAYER3_INT || cursound->samplerep == SIMEX_EALAYER3PCM_INT ||
				cursound->samplerep == SIMEX_EALAYER3SPIKE_INT ) &&
				cursound->samplerate != 16000 && cursound->samplerate != 22050 && cursound->samplerate != 24000 && cursound->samplerate != 32000 &&
				cursound->samplerate != 44100 && cursound->samplerate != 48000 )
			{
				orig = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
				if ( !orig )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
					goto exit;
				}
				if ( !SIMEX_copysinfo( orig, info ) )
				{
					goto exit;
				}
				if ( oldrate < 16000 )
				{
					param.value = 16000;
				}
				else if ( oldrate > 16000 && oldrate < 22050 )
				{
					param.value = 22050;
				}
				else if ( oldrate > 22050 && oldrate < 24000 )
				{
					param.value = 24000;
				}
				else if ( oldrate > 24000 && oldrate < 32000 )
				{
					param.value = 32000;
				}
				else if ( oldrate > 32000 && oldrate < 44100 )
				{
					param.value = 44100;
				}
				else
				{
					param.value = 48000;
				}
				SIMEX_filterssound( info->sound[i], SIMEX_FILTER_RESAMPLE, &param );
				SIMEXI_warningcb( "Non-standard MPEG sample rate of %i detected.  Resampling to %i...\n", oldrate, param.value );
			}
			if ( cursound->samplerep == SIMEX_LAYER3 && cursound->samplerate != 8000 && cursound->samplerate != 11025 && cursound->samplerate != 12000 &&
				cursound->samplerate != 16000 && cursound->samplerate != 22050 && cursound->samplerate != 24000 && cursound->samplerate != 32000 &&
				cursound->samplerate != 44100 && cursound->samplerate != 48000 )
			{
				orig = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
				if ( !orig )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for SINFO structure." );
					goto exit;
				}
				if ( !SIMEX_copysinfo( orig, info ) )
				{
					goto exit;
				}
				if ( oldrate < 8000 )
				{
					param.value = 8000;
				}
				else if ( oldrate > 8000 && oldrate < 11025 )
				{
					param.value = 11025;
				}
				else if ( oldrate > 11025 && oldrate < 12000 )
				{
					param.value = 12000;
				}
				else if ( oldrate > 12000 && oldrate < 16000 )
				{
					param.value = 16000;
				}
				else if ( oldrate > 16000 && oldrate < 22050 )
				{
					param.value = 22050;
				}
				else if ( oldrate > 22050 && oldrate < 24000 )
				{
					param.value = 24000;
				}
				else if ( oldrate > 24000 && oldrate < 32000 )
				{
					param.value = 32000;
				}
				else if ( oldrate > 32000 && oldrate < 44100 )
				{
					param.value = 44100;
				}
				else
				{
					param.value = 48000;
				}
				SIMEX_filterssound( info->sound[i], SIMEX_FILTER_RESAMPLE, &param );
				SIMEXI_warningcb( "Non-standard MPEG sample rate of %i detected.  Resampling to %i...\n", oldrate, param.value );
			}
		}
		if ( cursound->loopstart >= 0 && cursound->loopend < 0 )
		{
			SIMEXI_setlasterr( "Malformed loop points, only start point set." );
			ret = 0;
			goto exit;
		}
		if ( cursound->loopend >= 0 )
		{
			if ( cursound->loopstart < 0 )
			{
				SIMEXI_setlasterr( "Malformed loop points, only end point set." );
				ret = 0;
				goto exit;
			}
			if ( cursound->loopend >= cursound->numsamples )
			{
				SIMEXI_setlasterr( "Malformed loop points, end point past sample data." );
				ret = 0;
				goto exit;
			}
		}
		if ( cursound->loopstart >= 0 && cursound->loopend >= 0 )
		{
			if ( cursound->loopstart > cursound->loopend )
			{
				SIMEXI_setlasterr( "Malformed loop points, start point located after end point." );
				ret = 0;
				goto exit;
			}
			if ( cursound->tssize > 0 )
			{
				SIMEXI_setlasterr( "Time stretch cannot be applied to samples that contain loop points." );
				ret = 0;
				goto exit;
			}
		}
		if ( cursound->tssize > 0 && cursound->channels >= 2 )
		{
			SIMEXI_setlasterr( "Time stretch can only be applied to mono samples." );
			ret = 0;
			goto exit;
		}
	}
	if ( info->defaultfps && instance->fileformat == SIMEX_SNDSTREAM )
	{
		info->fps = 5.0f;
		info->defaultfps = 0;
	}
	test = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
	if ( !test )
	{
		SIMEXI_setlasterr( "Couldn't allocate memory for testing SINFO.\n" );
		goto exit;
	}
	for ( i = 0; i < cursound->nummarkerlists; i++ )
	{
		markerlist = cursound->markerlist[i];
		for ( j = 0; j < markerlist->nummarkers; j++ )
		{
			if ( markerlist->marker[j] && ( markerlist->marker[j]->position > cursound->numsamples || markerlist->marker[j]->position < 0 ) )
			{
				SIMEXI_setlasterr( "Bad Marker detected." );
			}
		}
	}
	memcpy( test, info, sizeof( SINFO ) );
	if ( instance->fileformat < 0 || instance->fileformat >= SIMEX_NUMFILEFORMATS || !sfiledriver[instance->fileformat].write )
	{
		SIMEXI_setlasterr( "The file format passed to SIMEX_write is not supported." );
		ret = 0;
		goto exit;
	}
	ret = sfiledriver[instance->fileformat].write( instance, info, element );
	if ( memcmp( test, info, sizeof( SINFO ) ) )
	{
		SIMEXI_setlasterr( "INTERNAL ERROR: Source SINFO was modified by exporter." );
		ret = 0;
	}
	if ( orig )
	{
		while ( info->numsounds > 0 && SIMEX_freessound( info, info->numsounds - 1 ) )
			;
		*info = *orig;
		Simex::Allocator::Free( orig );
	}
exit:
	if ( test )
	{
		Simex::Allocator::Free( test );
	}
	return ret;
}

int SIMEX_wclose( SINSTANCE *instance )
{
	if ( instance->fileformat < 0 || instance->fileformat >= SIMEX_NUMFILEFORMATS || !sfiledriver[instance->fileformat].wclose )
	{
		SIMEXI_setlasterr( "The file format passed to SIMEX_wclose is not supported." );
		return 0;
	}
	int result = sfiledriver[instance->fileformat].wclose( instance );
	if ( !Simex::Allocator::Free( instance ) )
	{
		if ( result == 1 )
			SIMEXI_setlasterr( "Problem freeing SINSTANCE structure." );
		result = 0;
	}
	return result;
}

char *SIMEX_getshortsamplerepname( int fileformat, int samplerep )
{
	char *name = NULL;
	if ( !relevantbuilt )
	{
		SIMEXI_buildrelevantattributes();
		relevantbuilt = 1;
	}
	if ( SIMEX_samplerepexpsupported( fileformat, samplerep ) )
	{
		name = shortsamplerepnamebuf;
	}
	else
	{
		goto done;
	}
	strcpy( name, sampletypenames[simexsamplerepinfo[samplerep].type] );
	if ( relevantattributes[fileformat][0] && simexsamplerepinfo[samplerep].size )
	{
		strcat( name, " " );
		strcat( name, samplesizenames[simexsamplerepinfo[samplerep].size] );
	}
	if ( relevantattributes[fileformat][1] && simexsamplerepinfo[samplerep].sign )
	{
		strcat( name, " " );
		strcat( name, samplesignnames[simexsamplerepinfo[samplerep].sign] );
	}
	if ( relevantattributes[fileformat][2] && simexsamplerepinfo[samplerep].byteorder )
	{
		strcat( name, " " );
		strcat( name, samplebyteordernames[simexsamplerepinfo[samplerep].byteorder] );
	}
	if ( relevantattributes[fileformat][3] && simexsamplerepinfo[samplerep].packing )
	{
		strcat( name, " " );
		strcat( name, sampledatapackingnames[simexsamplerepinfo[samplerep].packing] );
	}
done:
	return name;
}

static void SIMEXI_buildrelevantattributes()
{
	int i;
	for ( i = 0; i < SIMEX_NUMFILEFORMATS; i++ )
	{
		SIMEXI_buildfileformatattributes( i );
	}
}

static void SIMEXI_buildfileformatattributes( int fileformat )
{
	int i;
	int j;
	int firstvalue[4];
	for ( i = 0; i < 4; i++ )
	{
		firstvalue[i] = 0;
		relevantattributes[fileformat][i] = 0;
	}
	for ( i = 0; i < SIMEX_NUMSAMPLEREPS; i++ )
	{
		if ( SIMEX_samplerepexpsupported( fileformat, i ) )
		{
			for ( j = 0; j < 4; j++ )
			{
				if ( ( &simexsamplerepinfo[i].size )[j] )
				{
					if ( !firstvalue[j] )
					{
						firstvalue[j] = ( &simexsamplerepinfo[i].size )[j];
					}
					else if ( firstvalue[j] != ( &simexsamplerepinfo[i].size )[j] )
					{
						relevantattributes[fileformat][j] = 1;
					}
				}
			}
		}
	}
}

const char *SIMEX_getsamplerepname( int samplerep )
{
	if ( samplerep < 0 || samplerep >= SIMEX_NUMSAMPLEREPS )
	{
		return samplerepnames[SIMEX_NUMSAMPLEREPS];
	}
	if ( simexgplcodeavailable )
	{
		return samplerepnames[samplerep];
	}
	else if ( samplerep == SIMEX_EALAYER3 || samplerep == SIMEX_LAYER1 || samplerep == SIMEX_LAYER2 || samplerep == SIMEX_LAYER3 || samplerep == 17 )
	{
		return NULL;
	}
	else
	{
		return samplerepnames[samplerep];
	}
}

int SIMEX_samplerepexpsupported( int fileformat, int samplerep )
{
	SABOUT about;
	if ( SIMEX_about( fileformat, &about ) )
	{
		for ( int i = 0; about.exportsamplereps[i] >= 0; ++i )
		{
			if ( samplerep == about.exportsamplereps[i] )
				return 1;
		}
	}
	return 0;
}

int SIMEXI_rendermodesupported( int fileformat, SSOUND *sound )
{
	SABOUT about;
	int numlocs;
	if ( !SIMEX_about( fileformat, &about ) )
		return 0;
	numlocs = about.playlocdefault + about.playlocspu + about.playlocmaincpu + about.playlociopcpu + about.playlocds2dhw +
		about.playlocds3dhw + about.playlocdsp + about.playlocram + about.playlocstream + about.playlocgigasample;
	if ( numlocs > 1 &&
		( ( sound->playloc & SIMEX_PLAYLOC_SPU ) && !about.playlocspu ||
		( sound->playloc & SIMEX_PLAYLOC_MAINCPU ) && !about.playlocmaincpu ||
		( sound->playloc & SIMEX_PLAYLOC_IOPCPU ) && !about.playlociopcpu ||
		( sound->playloc & SIMEX_PLAYLOC_DSP ) && !about.playlocdsp ||
		( sound->playloc & SIMEX_PLAYLOC_DS2DHW ) && !about.playlocds2dhw ||
		( sound->playloc & SIMEX_PLAYLOC_DS3DHW ) && !about.playlocds3dhw ||
		( sound->playloc & SIMEX_PLAYLOC_RAM ) && !about.playlocram ||
		( sound->playloc & SIMEX_PLAYLOC_STREAM ) && !about.playlocstream ||
		( sound->playloc & SIMEX_PLAYLOC_GIGASAMPLE ) && !about.playlocgigasample ) )
	{
		SIMEXI_setlasterr( "The specified playloc is not supported by this exporter." );
		return 0;
	}
	return 1;
}

void SIMEX_defaultssound( SSOUND *sound )
{
	int i;
	memset( sound, 0, sizeof( SSOUND ) );
	sound->Unknown040 = -1;
	sound->highvelocity = 127;
	sound->highnote = 127;
	sound->basenote = 60;
	sound->Unknown1E8 = 64;
	sound->Unknown1EA = 1;
	sound->Unknown1EB = 127;
	sound->Unknown1F2 = 1;
	sound->Unknown1F3 = -1;
	sound->Unknown1EE = 127;
	sound->Unknown1F0 = 64;
	sound->samplerep = -1;
	sound->Unknown1F7 = 1;
	sound->loopstart = -1;
	sound->loopend = -1;
	sound->envelope[0].duration = 0x7FFFFFFF;
	sound->quality = 50;
	sound->envelope[0].volume = 127;
	for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
	{
		sound->azimuth[i] = -1;
	}
	sound->loopoffset[0] = 0;
	sound->loopoffset[1] = 0;
	sound->loopoffset[2] = 0;
	sound->loopoffset[3] = 0;
	sound->loopoffset[4] = 0;
	sound->loopoffset[5] = 0;
	sound->irfsamplesperblock = 1024;
	sound->irfpercentfreqcut = 0;
	sound->nochannelreordering = 0;
}

int SIMEXI_addssound( SINFO *info, int element )
{
	if ( !info->sound[element] )
	{
		info->sound[element] = (SSOUND *)Simex::Allocator::Alloc( sizeof( SSOUND ) );
		if ( !info->sound[element] )
		{
			SIMEXI_setlasterr( "Not enough memory for SSOUND allocation." );
			return -1;
		}
		SIMEX_defaultssound( info->sound[element] );
	}
	return 0;
}

int PlatformToCodecVer( int platform, unsigned char version, signed char samplerep )
{
	int codecversion = 0;
	if ( samplerep == SIMEX_EAXA_BLK || samplerep == SIMEX_MT_BLK || samplerep == SIMEX_MT5_BLK )
	{
		if ( platform == 8 )
		{
			if ( version > 2 )
			{
				codecversion = 1;
			}
		}
		else if ( platform == 0 )
		{
			if ( version > 1 )
			{
				codecversion = 1;
			}
		}
		else if ( platform == 7 )
		{
			if ( version > 2 )
			{
				codecversion = 1;
			}
		}
		else if ( platform == 5 )
		{
			if ( version > 2 )
			{
				codecversion = 1;
			}
		}
		else if ( platform == 6 )
		{
			if ( version > 2 )
			{
				codecversion = 1;
			}
		}
		else if ( platform == 9 )
		{
			codecversion = 1;
		}
		else if ( platform == 14 )
		{
			codecversion = 1;
		}
		else if ( platform == 10 )
		{
			codecversion = 1;
		}
	}
	return codecversion;
}

void SIMEX_defaultsinfo( SINFO *info )
{
	int i;
	memset( info, 0, sizeof( SINFO ) );
	info->fps = 15.0f;
	info->defaultfps = 1;
	info->numsounds = 1;
	info->sound[0] = (SSOUND *)Simex::Allocator::Alloc( sizeof( SSOUND ) );
	if ( !info->sound[0] )
	{
		info->numsounds = 0;
		return;
	}
	SIMEX_defaultssound( info->sound[0] );
	for ( i = 1; i < SIMEX_MAXSOUNDS; i++ )
	{
		info->sound[i] = NULL;
	}
}

int SIMEX_copysinfo( SINFO *dst, SINFO *src )
{
	int i;
	int j;
	int k;
	SSOUND *dstsound;
	SSOUND *srcsound;
	*dst = *src;
	for ( i = 0; i < src->numsounds; i++ )
	{
		srcsound = src->sound[i];
		dst->sound[i] = (SSOUND *)Simex::Allocator::Alloc( sizeof( SSOUND ) );
		dstsound = dst->sound[i];
		memcpy( dstsound, srcsound, sizeof( SSOUND ) );
		for ( j = 0; j < SIMEX_MAXUSERDATA; j++ )
		{
			dstsound->userdatasize[j] = srcsound->userdatasize[j];
			if ( srcsound->userdatasize[j] )
			{
				dstsound->userdata[j] = Simex::Allocator::Alloc( srcsound->userdatasize[j] );
				if ( !dstsound->userdata[j] )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
					return 0;
				}
				memcpy( dstsound->userdata[j], srcsound->userdata[j], srcsound->userdatasize[j] );
			}
		}
		for ( j = 0; j < SIMEX_MAXMARKERLISTS; j++ )
		{
			if ( srcsound->markerlist[j] )
			{
				dstsound->markerlist[j] = (SMARKERLIST *)Simex::Allocator::Alloc( sizeof( SMARKERLIST ) );
				if ( !dstsound->markerlist[j] )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
					return 0;
				}
				memset( dstsound->markerlist[j], 0, sizeof( SMARKERLIST ) );
				dstsound->markerlist[j]->nummarkers = srcsound->markerlist[j]->nummarkers;
				for ( k = 0; k < srcsound->markerlist[j]->nummarkers; k++ )
				{
					if ( srcsound->markerlist[j]->marker[k] )
					{
						dstsound->markerlist[j]->marker[k] = (SMARKER *)Simex::Allocator::Alloc( sizeof( SMARKER ) );
						if ( !dstsound->markerlist[j]->marker[k] )
						{
							SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
							return 0;
						}
						dstsound->markerlist[j]->marker[k]->id = srcsound->markerlist[j]->marker[k]->id;
						dstsound->markerlist[j]->marker[k]->position = srcsound->markerlist[j]->marker[k]->position;
						dstsound->markerlist[j]->marker[k]->datasize = srcsound->markerlist[j]->marker[k]->datasize;
						if ( srcsound->markerlist[j]->marker[k]->datasize )
						{
							dstsound->markerlist[j]->marker[k]->data = Simex::Allocator::Alloc( srcsound->markerlist[j]->marker[k]->datasize );
							if ( !dstsound->markerlist[j]->marker[k]->data )
							{
								SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
								return 0;
							}
							memcpy( dstsound->markerlist[j]->marker[k]->data, srcsound->markerlist[j]->marker[k]->data,
								srcsound->markerlist[j]->marker[k]->datasize );
						}
					}
					else
					{
						dstsound->markerlist[j]->marker[k] = NULL;
					}
				}
			}
			else
			{
				dstsound->markerlist[j] = NULL;
			}
		}
		if ( srcsound->Unknown1F8 )
		{
			dstsound->Unknown1F8 = (SSCALINGTABLE *)Simex::Allocator::Alloc( sizeof( SSCALINGTABLE ) );
			if ( !dstsound->Unknown1F8 )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
				return 0;
			}
			memcpy( dstsound->Unknown1F8, srcsound->Unknown1F8, sizeof( SSCALINGTABLE ) );
		}
		if ( srcsound->Unknown1FC )
		{
			dstsound->Unknown1FC = (SSCALINGTABLE *)Simex::Allocator::Alloc( sizeof( SSCALINGTABLE ) );
			if ( !dstsound->Unknown1FC )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
				return 0;
			}
			memcpy( dstsound->Unknown1FC, srcsound->Unknown1FC, sizeof( SSCALINGTABLE ) );
		}
		if ( srcsound->Unknown208 )
		{
			dstsound->Unknown208 = (SSCALINGTABLE *)Simex::Allocator::Alloc( sizeof( SSCALINGTABLE ) );
			if ( !dstsound->Unknown208 )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
				return 0;
			}
			memcpy( dstsound->Unknown208, srcsound->Unknown208, sizeof( SSCALINGTABLE ) );
		}
		if ( srcsound->Unknown20C )
		{
			dstsound->Unknown20C = (SSCALINGTABLE *)Simex::Allocator::Alloc( sizeof( SSCALINGTABLE ) );
			if ( !dstsound->Unknown20C )
			{
				SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
				return 0;
			}
			memcpy( dstsound->Unknown20C, srcsound->Unknown20C, sizeof( SSCALINGTABLE ) );
		}
		for ( j = 0; j < srcsound->channels; j++ )
		{
			if ( srcsound->sample[j] )
			{
				dstsound->sample[j] = (short *)Simex::Allocator::Alloc( srcsound->numsamples * 2 );
				if ( !dstsound->sample[j] )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
					return 0;
				}
				memcpy( dstsound->sample[j], srcsound->sample[j], srcsound->numsamples * 2 );
			}
		}
		for ( j = 0; j < SIMEX_MAXTSCHANNELS; j++ )
		{
			if ( srcsound->tsdata[j] )
			{
				dstsound->tsdata[j] = Simex::Allocator::Alloc( srcsound->tssize );
				if ( !dstsound->tsdata[j] )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
					return 0;
				}
				memcpy( dstsound->tsdata[j], srcsound->tsdata[j], srcsound->tssize );
			}
			if ( srcsound->codebook[j] )
			{
				dstsound->codebook[j] = Simex::Allocator::Alloc( srcsound->codebooksize[j] );
				if ( !dstsound->codebook[j] )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
					return 0;
				}
				memcpy( dstsound->codebook[j], srcsound->codebook[j], srcsound->codebooksize[j] );
			}
			if ( srcsound->loopstate[j] )
			{
				dstsound->loopstate[j] = Simex::Allocator::Alloc( srcsound->loopstatesize[j] );
				if ( !dstsound->loopstate[j] )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for copysinfo.\n" );
					return 0;
				}
				memcpy( dstsound->loopstate[j], srcsound->loopstate[j], srcsound->loopstatesize[j] );
			}
		}
	}
	return 1;
}

int SIMEX_freessound( SINFO *info, int element )
{
	int i;
	int j;
	int shift;
	SSOUND *sound = info->sound[element];
	if ( !sound )
	{
		return 0;
	}
	if ( sound->Unknown1F8 )
	{
		Simex::Allocator::Free( sound->Unknown1F8 );
	}
	if ( sound->Unknown1FC )
	{
		Simex::Allocator::Free( sound->Unknown1FC );
	}
	if ( sound->Unknown208 )
	{
		Simex::Allocator::Free( sound->Unknown208 );
	}
	if ( sound->Unknown20C )
	{
		Simex::Allocator::Free( sound->Unknown20C );
	}
	for ( i = 0; i < SIMEX_MAXUSERDATA; i++ )
	{
		if ( sound->userdata[i] )
		{
			Simex::Allocator::Free( sound->userdata[i] );
		}
	}
	for ( i = 0; i < sound->nummarkerlists; i++ )
	{
		if ( sound->markerlist[i] )
		{
			for ( j = 0; j < sound->markerlist[i]->nummarkers; j++ )
			{
				if ( sound->markerlist[i]->marker[j] )
				{
					if ( sound->markerlist[i]->marker[j]->datasize > 0 )
					{
						Simex::Allocator::Free( sound->markerlist[i]->marker[j]->data );
					}
					Simex::Allocator::Free( sound->markerlist[i]->marker[j] );
					sound->markerlist[i]->marker[j] = NULL;
				}
			}
			Simex::Allocator::Free( sound->markerlist[i] );
		}
	}
	for ( i = 0; i < sound->channels && i < SIMEX_MAXCHANNELS; i++ )
	{
		if ( sound->sample[i] )
		{
			Simex::Allocator::Free( sound->sample[i] );
		}
	}
	for ( i = 0; i < SIMEX_MAXTSCHANNELS; i++ )
	{
		if ( sound->tsdata[i] )
		{
			Simex::Allocator::Free( sound->tsdata[i] );
		}
		if ( sound->codebook[i] )
		{
			Simex::Allocator::Free( sound->codebook[i] );
		}
		if ( sound->loopstate[i] )
		{
			Simex::Allocator::Free( sound->loopstate[i] );
		}
	}
	Simex::Allocator::Free( sound );
	info->sound[element] = NULL;
	info->numsounds--;
	shift = 0;
	for ( i = 0; i < info->numsounds; i++ )
	{
		if ( !info->sound[i] )
		{
			while ( !info->sound[i + shift] )
			{
				shift++;
			}
			info->sound[i] = info->sound[i + shift];
			info->sound[i + shift] = NULL;
		}
	}
	return 1;
}

int SIMEX_freesinfo( SINFO *info )
{
	if ( !info )
	{
		return 0;
	}
	while ( info->numsounds )
	{
		if ( !SIMEX_freessound( info, info->numsounds - 1 ) )
		{
			return 0;
		}
	}
	Simex::Allocator::Free( info );
	return 1;
}

SINFO *SIMEXI_allocatesinfo()
{
	SINFO *info = (SINFO *)Simex::Allocator::Alloc( sizeof( SINFO ) );
	if ( !info )
		return NULL;
	SIMEX_defaultsinfo( info );
	if ( !info->sound[0] )
	{
		Simex::Allocator::Free( info );
		return NULL;
	}
	return info;
}

int SIMEXI_allocatetracks( SSOUND *sound )
{
	int i;
	if ( sound->channels <= 0 || sound->channels > SIMEX_MAXCHANNELS ||
		 (unsigned int)sound->numsamples > 0x7fffffff / sizeof( short ) )
	{
		SIMEXI_setlasterr( "Invalid channel count or number of samples." );
		return -1;
	}
	for ( i = 0; i < sound->channels; i++ )
	{
		sound->sample[i] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
		if ( !sound->sample[i] )
		{
			for ( i = i - 1; i >= 0; i-- )
			{
				Simex::Allocator::Free( sound->sample[i] );
				sound->sample[i] = NULL;
			}
			SIMEXI_setlasterr( "Couldn't allocate memory for audio samples." );
			return -1;
		}
	}
	return 0;
}

static inline void SIMEXI_resetcompstate( SCOMPSTATE *compstate )
{
	compstate->history1 = 0;
	compstate->stepindex = 0;
	compstate->history2 = 0;
	compstate->loopstart = -1;
	compstate->loopend = -1;
	compstate->error1 = 0.0;
	compstate->error2 = 0.0;
	compstate->streamed = 0;
	compstate->samplerate = 0;
	compstate->Unknown0030 = 0;
	compstate->loopoffset = -1;
	compstate->decoder = 0;
}

int SIMEXI_allocatecompstate( SCOMPSTATE *compstate[], int channels )
{
	int i;
	for ( i = 0; i < channels; i++ )
	{
		compstate[i] = (SCOMPSTATE *)Simex::Allocator::Alloc( sizeof( SCOMPSTATE ) );
		if ( !compstate[i] )
		{
			for ( i = i - 1; i >= 0; i-- )
			{
				Simex::Allocator::Free( compstate[i] );
			}
			SIMEXI_setlasterr( "Couldn't allocate memory for compression state info." );
			return -1;
		}
		SIMEXI_resetcompstate( compstate[i] );
	}
	return 0;
}

void SIMEXI_freecompstate( SCOMPSTATE *compstate[], int channels )
{
	int i;
	for ( i = 0; i < channels; i++ )
	{
		if ( compstate[i] )
		{
			Simex::Allocator::Free( compstate[i] );
		}
	}
}

void sdefaultazimuths( SSOUND *sound )
{
	int i;
	if ( sound->azimuth[0] != -1 )
	{
		return;
	}
	if ( sound->channels > SIMEX_MAXTSCHANNELS )
	{
		SIMEXI_setlasterr( "No azimuth allowed in files over 6 channels." );
	}
	else
	{
		for ( i = 0; i < sound->channels; i++ )
		{
			sound->azimuth[i] = schancfg3d[sound->channels - 1][i];
		}
	}
}

int puttagmv( Simex::FileHandle *g, unsigned char tag, int defaultvalue, int value )
{
	unsigned char nbytes;
	unsigned char b;
	unsigned int v;
	if ( defaultvalue == value )
	{
		return 0;
	}
	if ( !value )
	{
		nbytes = 0;
	}
	else if ( value <= 127 && value >= -128 )
	{
		nbytes = 1;
	}
	else if ( value <= 32767 && value >= -32768 )
	{
		nbytes = 2;
	}
	else if ( value <= 8388352 && value >= -8388608 )
	{
		nbytes = 3;
	}
	else
	{
		nbytes = 4;
	}
	Simex::FileHandle::Write( g, &tag, 1 );
	Simex::FileHandle::Write( g, &nbytes, 1 );
	v = value;
	while ( nbytes )
	{
		nbytes--;
		b = (unsigned char)( v >> ( nbytes << 3 ) );
		Simex::FileHandle::Write( g, &b, 1 );
	}
	return 0;
}

int puttagm( Simex::FileHandle *g, unsigned char tag, int defaultvalue, int value, int size )
{
	unsigned char nbytes;
	unsigned char b;
	unsigned int v;
	if ( defaultvalue == value )
	{
		return 0;
	}
	nbytes = (unsigned char)size;
	Simex::FileHandle::Write( g, &tag, 1 );
	Simex::FileHandle::Write( g, &nbytes, 1 );
	v = value;
	while ( size )
	{
		size--;
		b = (unsigned char)( v >> ( size << 3 ) );
		Simex::FileHandle::Write( g, &b, 1 );
	}
	return 0;
}

int puttagdata( Simex::FileHandle *g, unsigned char tag, void *data, int size )
{
	unsigned char b;
	unsigned int uv;
	int i;
	if ( !data || !size )
	{
		return 0;
	}
	Simex::FileHandle::Write( g, &tag, 1 );
	if ( size < 255 )
	{
		b = (unsigned char)size;
		Simex::FileHandle::Write( g, &b, 1 );
	}
	else
	{
		b = 255;
		Simex::FileHandle::Write( g, &b, 1 );
		uv = size;
		for ( i = 3; i >= 0; i-- )
		{
			b = (unsigned char)( uv >> ( i << 3 ) );
			Simex::FileHandle::Write( g, &b, 1 );
		}
	}
	Simex::FileHandle::Write( g, data, size );
	return 0;
}

int putmarker( Simex::FileHandle *g, unsigned char marker )
{
	Simex::FileHandle::Write( g, &marker, 1 );
	return 0;
}

void SIMEXI_progresscb( int percent )
{
	if ( SIMEXprogresscb )
	{
		SIMEXprogresscb( percent );
	}
}

void SIMEXI_warningcb( char *format, ... )
{
	char buffer[512];
	va_list args;
	if ( SIMEXwarningcb )
	{
		if ( !format )
		{
			return;
		}
		va_start( args, format );
		vsprintf( buffer, format, args );
		va_end( args );
		SIMEXwarningcb( buffer );
	}
}

void SIMEXI_setlasterr( char *error )
{
	int i = 0;
	while ( error[i] )
	{
		errorstr[i] = error[i];
		i++;
		if ( i >= 256 )
		{
			i--;
			break;
		}
	}
	errorstr[i] = 0;
}

char *SIMEX_getlasterr()
{
	return errorstr;
}
