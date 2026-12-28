#pragma once

#include <simex.h>
#include <ftoi.h>
#include "utalk.h"

inline int RoundToInt( float value )
{
	return rw::audio::core::FToI::Fast( value );
}

struct SFILEDRIVER
{
	SABOUT *( *about )();
	int ( *is )( GSTREAM *g );
	int ( *open )( SINSTANCE *instance );
	int ( *info )( SINSTANCE *instance, SINFO **info, int element );
	int ( *read )( SINSTANCE *instance, SINFO *info, int element );
	int ( *close )( SINSTANCE *instance );
	int ( *wopen )( SINSTANCE **instance, GSTREAM *g );
	int ( *write )( SINSTANCE *instance, SINFO *info, int element );
	int ( *wclose )( SINSTANCE *instance );
	int enabled;
};

struct SAMPLEREPINFO
{
	int samplerep;
	int type;
	int size;
	int sign;
	int byteorder;
	int packing;
};

struct SSTREAM
{
	GSTREAM *g;
	unsigned char *p;
};

void SIMEXI_streamwrite( SSTREAM *stream, void *data, int size );

struct SCOMPSTATE
{
	int history1;
	int history2;
	double error1;
	double error2;
	int stepindex;
	int loopstart;
	int loopend;
	int streamed;
	int samplerate;
	int fileoffset;
	int Unknown0030;
	int version;
	char Unknown0038[4096];
	int Unknown1038;
	UTENCODESTATE mtencoder;
	int Unknown15DC;
	char Unknown15E0[3392];
	void *mtdecoder;
	char Unknown2324[40];
	int mpegchunksize;
	char Unknown2350[6200];
	int decodedframes;
	void *ealayer3decoder;
	int Unknown3B90;
	int ealayer3chunksize;
	void *decoder;
	int loopoffset;
};

struct CHUNKHEADER
{
	int id;
	int size;
};

struct PATCHHEADER
{
	unsigned short id;
	unsigned char platform;
	unsigned char version;
	int Unknown04;
};

struct BANKHEADER
{
	int id;
	unsigned char version;
	unsigned char Unknown05;
	short numpatches;
	int Unknown08;
	int Unknown0C;
	int Unknown10;
	int patchoffset[512];
};

struct NEWENV
{
	SINFO *info[512];
	int numtables;
	SSCALINGTABLE *table[512];
	int numenvelopes;
	unsigned char envelopesize[4096];
	SENVELOPE *envelope[4096];
	int numtracks;
	int trackplayloc[4096];
	int tracksize[4096];
	void *trackdata[4096];
	int trackoffsets[4096][SIMEX_MAXTSCHANNELS];
};

struct MPEGAUDIOHDR
{
	int bitrate;
	unsigned short samplerate;
	unsigned short framesamples;
	unsigned short framesize;
	char Unknown0A[2];
	unsigned char version;
	unsigned char layer;
	unsigned char channels;
	unsigned char mode;
	unsigned char modeext;
	unsigned char crc;
	unsigned char padding;
	unsigned char samplerateindex;
	unsigned char bitrateindex;
};

extern SFILEDRIVER sfiledriver[];
extern char *samplerepnames[];
extern char *samplerepswitches[];
extern char sampledatapackingnames[][32];
extern SAMPLEREPINFO simexsamplerepinfo[];
extern int relevantattributes[][4];
extern char shortsamplerepnamebuf[];
extern char SIMEXfilename[];
extern int SIMEXallowillegal;
extern int SIMEXauditionabouts;
extern int relevantbuilt;
extern int simexgplcodeavailable;
extern const int schancfg3d[][6];
extern void ( *SIMEXwarningcb )( char *message );
extern void ( *SIMEXprogresscb )( int percent );
extern int ( *simexfilter[] )( SSOUND *sound, SIMEXFILTERPARAM *params );
extern int simexfiltersregistered;
extern char *simexfiltertypestrings[];
extern SIMEXFILTERABOUT simexfilterabout[];

namespace Simex
{
	int ImportOpenStub( SINSTANCE *instance );

	SABOUT *aboutpcbank();
	int ispcbank( GSTREAM *g );
	int OpenPcBank( SINSTANCE *instance );
	int infopcbank( SINSTANCE *instance, SINFO **info, int element );
	int readpcbank( SINSTANCE *instance, SINFO *info, int element );
	int CloseBankCmn( SINSTANCE *instance );
	int WOpenBankCmn( SINSTANCE **instance, GSTREAM *g );
	int writepctimbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writepcbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosepcbank( SINSTANCE *instance );

	SABOUT *aboutpcstream();
	int ispcstream( GSTREAM *g );
	int infopcstream( SINSTANCE *instance, SINFO **info, int element );
	int readpcstream( SINSTANCE *instance, SINFO *info, int element );
	int CloseStreamCmn( SINSTANCE *instance );
	int WOpenStreamCmn( SINSTANCE **instance, GSTREAM *g );
	int writepcstreamtimbre( GSTREAM *g, SINFO *info );
	int writepcstream( SINSTANCE *instance, SINFO *info, int element );
	int WCloseStreamCmn( SINSTANCE *instance );

	SABOUT *aboutps2bank();
	int isps2bank( GSTREAM *g );
	int OpenPs2Bank( SINSTANCE *instance );
	int infops2bank( SINSTANCE *instance, SINFO **info, int element );
	int readps2bank( SINSTANCE *instance, SINFO *info, int element );
	int writeps2timbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writeps2bank( SINSTANCE *instance, SINFO *info, int element );
	int wcloseps2bank( SINSTANCE *instance );

	SABOUT *aboutps2stream();
	int isps2stream( GSTREAM *g );
	int infops2stream( SINSTANCE *instance, SINFO **info, int element );
	int readps2stream( SINSTANCE *instance, SINFO *info, int element );
	int writeps2streamtimbre( GSTREAM *g, SINFO *info );
	int writeps2stream( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutgcbank();
	int isgcbank( GSTREAM *g );
	int OpenGcBank( SINSTANCE *instance );
	int infogcbank( SINSTANCE *instance, SINFO **info, int element );
	int readgcbank( SINSTANCE *instance, SINFO *info, int element );
	int writegctimbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writegcbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosegcbank( SINSTANCE *instance );

	SABOUT *aboutgcstream();
	int isgcstream( GSTREAM *g );
	int infogcstream( SINSTANCE *instance, SINFO **info, int element );
	int readgcstream( SINSTANCE *instance, SINFO *info, int element );
	int writegcstreamtimbre( GSTREAM *g, SINFO *info );
	int writegcstream( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutxboxbank();
	int isxboxbank( GSTREAM *g );
	int OpenXboxBank( SINSTANCE *instance );
	int infoxboxbank( SINSTANCE *instance, SINFO **info, int element );
	int readxboxbank( SINSTANCE *instance, SINFO *info, int element );
	int writexboxtimbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writexboxbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosexboxbank( SINSTANCE *instance );

	SABOUT *aboutxboxstream();
	int isxboxstream( GSTREAM *g );
	int infoxboxstream( SINSTANCE *instance, SINFO **info, int element );
	int readxboxstream( SINSTANCE *instance, SINFO *info, int element );
	int writexboxstreamtimbre( GSTREAM *g, SINFO *info );
	int writexboxstream( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutsndstream();
	int issndstream( GSTREAM *g );
	int infosndstream( SINSTANCE *instance, SINFO **info, int element );
	int readsndstream( SINSTANCE *instance, SINFO *info, int element );
	int writesndstreamtimbre( GSTREAM *g, SINFO *info );
	int writesndstream( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutxenonbank();
	int isxenonbank( GSTREAM *g );
	int OpenXenonBank( SINSTANCE *instance );
	int infoxenonbank( SINSTANCE *instance, SINFO **info, int element );
	int readxenonbank( SINSTANCE *instance, SINFO *info, int element );
	int writexenontimbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writexenonbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosexenonbank( SINSTANCE *instance );

	SABOUT *aboutpspbank();
	int ispspbank( GSTREAM *g );
	int OpenPspBank( SINSTANCE *instance );
	int infopspbank( SINSTANCE *instance, SINFO **info, int element );
	int readpspbank( SINSTANCE *instance, SINFO *info, int element );
	int writepsptimbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writepspbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosepspbank( SINSTANCE *instance );

	SABOUT *aboutxenonstream();
	int isxenonstream( GSTREAM *g );
	int infoxenonstream( SINSTANCE *instance, SINFO **info, int element );
	int readxenonstream( SINSTANCE *instance, SINFO *info, int element );
	int writexenonstreamtimbre( GSTREAM *g, SINFO *info );
	int writexenonstream( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *AboutSndPlayer();
	int ImportIsSndPlayer( GSTREAM *g );
	int ImportInfoSndPlayer( SINSTANCE *instance, SINFO **info, int element );
	int ImportReadSndPlayer( SINSTANCE *instance, SINFO *info, int element );
	int ImportCloseSndPlayer( SINSTANCE *instance );
	int ExportOpenSndPlayer( SINSTANCE **instance, GSTREAM *g );
	int ExportWriteSndPlayer( SINSTANCE *instance, SINFO *info, int element );
	int ExportCloseSndPlayer( SINSTANCE *instance );

	SABOUT *aboutpspstream();
	int ispspstream( GSTREAM *g );
	int infopspstream( SINSTANCE *instance, SINFO **info, int element );
	int readpspstream( SINSTANCE *instance, SINFO *info, int element );
	int writepspstreamtimbre( GSTREAM *g, SINFO *info );
	int writepspstream( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *AboutImpResponse();
	int ImportIsImpResponse( GSTREAM *g );
	int ImportInfoImpResponse( SINSTANCE *instance, SINFO **info, int element );
	int ImportReadImpResponse( SINSTANCE *instance, SINFO *info, int element );
	int ImportCloseImpResponse( SINSTANCE *instance );
	int ExportOpenImpResponse( SINSTANCE **instance, GSTREAM *g );
	int ExportWriteImpResponse( SINSTANCE *instance, SINFO *info, int element );
	int ExportCloseImpResponse( SINSTANCE *instance );

	SABOUT *aboutpcbankIntermediate();
	int ispcbankIntermediate( GSTREAM *g );
	int OpenPcBankIntermediate( SINSTANCE *instance );
	int infopcbankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readpcbankIntermediate( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutpcstreamIntermediate();
	int ispcstreamIntermediate( GSTREAM *g );
	int infopcstreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readpcstreamIntermediate( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutxenonbankIntermediate();
	int isxenonbankIntermediate( GSTREAM *g );
	int OpenXenonBankIntermediate( SINSTANCE *instance );
	int infoxenonbankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readxenonbankIntermediate( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutxenonstreamIntermediate();
	int isxenonstreamIntermediate( GSTREAM *g );
	int infoxenonstreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readxenonstreamIntermediate( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutpspbankIntermediate();
	int ispspbankIntermediate( GSTREAM *g );
	int OpenPspBankIntermediate( SINSTANCE *instance );
	int infopspbankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readpspbankIntermediate( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *aboutpspstreamIntermediate();
	int ispspstreamIntermediate( GSTREAM *g );
	int infopspstreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readpspstreamIntermediate( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *AboutPs3Bank();
	int IsPs3Bank( GSTREAM *g );
	int OpenPs3Bank( SINSTANCE *instance );
	int InfoPs3Bank( SINSTANCE *instance, SINFO **info, int element );
	int ReadPs3Bank( SINSTANCE *instance, SINFO *info, int element );
	int WritePs3Timbre( GSTREAM *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int WritePs3Bank( SINSTANCE *instance, SINFO *info, int element );
	int WClosePs3Bank( SINSTANCE *instance );

	SABOUT *AboutPs3Stream();
	int IsPs3Stream( GSTREAM *g );
	int InfoPs3Stream( SINSTANCE *instance, SINFO **info, int element );
	int ReadPs3Stream( SINSTANCE *instance, SINFO *info, int element );
	int WritePs3StreamTimbre( GSTREAM *g, SINFO *info );
	int WritePs3Stream( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *AboutPs3BankIntermediate();
	int IsPs3BankIntermediate( GSTREAM *g );
	int OpenPs3BankIntermediate( SINSTANCE *instance );
	int InfoPs3BankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int ReadPs3BankIntermediate( SINSTANCE *instance, SINFO *info, int element );

	SABOUT *AboutPs3StreamIntermediate();
	int IsPs3StreamIntermediate( GSTREAM *g );
	int InfoPs3StreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int ReadPs3StreamIntermediate( SINSTANCE *instance, SINFO *info, int element );
}

SABOUT *aboutaiff();
int isaiff( GSTREAM *g );
int infoaiff( SINSTANCE *instance, SINFO **info, int element );
int readaiff( SINSTANCE *instance, SINFO *info, int element );
int closeaiff( SINSTANCE *instance );
int wopenaiff( SINSTANCE **instance, GSTREAM *g );
int writeaiff( SINSTANCE *instance, SINFO *info, int element );
int wcloseaiff( SINSTANCE *instance );

SABOUT *aboutwave();
int iswave( GSTREAM *g );
int infowave( SINSTANCE *instance, SINFO **info, int element );
int readwave( SINSTANCE *instance, SINFO *info, int element );
int closewave( SINSTANCE *instance );
int wopenwave( SINSTANCE **instance, GSTREAM *g );
int writewave( SINSTANCE *instance, SINFO *info, int element );
int wclosewave( SINSTANCE *instance );

SABOUT *aboutcdxa();
int iscdxa( GSTREAM *g );
int infocdxa( SINSTANCE *instance, SINFO **info, int element );
int readcdxa( SINSTANCE *instance, SINFO *info, int element );
int closecdxa( SINSTANCE *instance );
int wopencdxa( SINSTANCE **instance, GSTREAM *g );
int writecdxa( SINSTANCE *instance, SINFO *info, int element );
int wclosecdxa( SINSTANCE *instance );

SABOUT *aboutvag();
int isvag( GSTREAM *g );
int infovag( SINSTANCE *instance, SINFO **info, int element );
int readvag( SINSTANCE *instance, SINFO *info, int element );
int closevag( SINSTANCE *instance );
int wopenvag( SINSTANCE **instance, GSTREAM *g );
int writevag( SINSTANCE *instance, SINFO *info, int element );
int wclosevag( SINSTANCE *instance );

SABOUT *aboutraw();
int israw( GSTREAM *g );
int inforaw( SINSTANCE *instance, SINFO **info, int element );
int readraw( SINSTANCE *instance, SINFO *info, int element );
int closeraw( SINSTANCE *instance );
int wopenraw( SINSTANCE **instance, GSTREAM *g );
int writeraw( SINSTANCE *instance, SINFO *info, int element );
int wcloseraw( SINSTANCE *instance );

SABOUT *aboutqtime();
int isqtime( GSTREAM *g );
int infoqtime( SINSTANCE *instance, SINFO **info, int element );
int readqtime( SINSTANCE *instance, SINFO *info, int element );
int closeqtime( SINSTANCE *instance );

SABOUT *aboutmpeg();
int ismpeg( GSTREAM *g );
int infompeg( SINSTANCE *instance, SINFO **info, int element );
int readmpeg( SINSTANCE *instance, SINFO *info, int element );
int closempeg( SINSTANCE *instance );
int wopenmpeg( SINSTANCE **instance, GSTREAM *g );
int writempeg( SINSTANCE *instance, SINFO *info, int element );
int wclosempeg( SINSTANCE *instance );

void SIMEXI_setlasterr( char *error );
void SIMEXI_warningcb( char *format, ... );
void SIMEXI_progresscb( int percent );
int SIMEXI_rendermodesupported( int fileformat, SSOUND *sound );
int SIMEXI_addssound( SINFO *info, int element );
SINFO *SIMEXI_allocatesinfo();
int SIMEXI_allocatetracks( SSOUND *sound );
void SIMEXI_resetcompstate( SCOMPSTATE *compstate );
int SIMEXI_allocatecompstate( SCOMPSTATE *compstate[], int channels );
void SIMEXI_freecompstate( SCOMPSTATE *compstate[], int channels );
void SIMEXI_registerfilters();
void SIMEXI_filterregisterresample();
void SIMEXI_filterregisterresampfilter();
int SIMEX_filtertimestretchgensbsound( SSOUND *sound, int window );
SINFO *SIMEX_filtersplitsinfo( SINFO *info );
int SIMEX_filterscaleamplitudesound( SSOUND *sound, int amplitude );
int SIMEX_filterfadeinsound( SSOUND *sound, int time );
int SIMEX_filterfadeoutsound( SSOUND *sound, int time );
int SIMEX_filterdownsampletofitsound( SSOUND *sound, int frames );
int SIMEX_filterclipsectionsound( SSOUND *sound, int startframe, int frames );
int SIMEX_filterscaleamplitudesinfo( SINFO *info, int amplitude );
int SIMEX_filterfadeinsinfo( SINFO *info, int time );
int SIMEX_filterfadeoutsinfo( SINFO *info, int time );
int SIMEX_filterdownsampletofitsinfo( SINFO *info, int frames );
int SIMEX_filterclipsectionsinfo( SINFO *info, int startframe, int frames );
int SIMEX_filterresamplesound( SSOUND *sound, int rate );
int SIMEX_filterresamplesinfo( SINFO *info, int rate );
int SIMEX_filterreverbsound( SSOUND *sound, int preset, int level );
int SIMEX_filtertruncatesustainendsound( SSOUND *sound );
int SIMEX_filtertruncatesustainendsinfo( SINFO *info );
int SIMEX_filtertruncatesustainsectionsinfo( SINFO *info );
int SIMEX_filtercalcpsxnumframes( SSOUND *sound );
int SIMEX_filterremovesilentvagblocks( SSOUND *sound );
int PlatformToCodecVer( int platform, unsigned char version, signed char samplerep );
void sdefaultazimuths( SSOUND *sound );
int puttagmv( GSTREAM *g, unsigned char tag, int defaultvalue, int value );
int puttagm( GSTREAM *g, unsigned char tag, int defaultvalue, int value, int size );
int puttagdata( GSTREAM *g, unsigned char tag, void *data, int size );
int putmarker( GSTREAM *g, unsigned char marker );
void SIMEXI_aligntag( GSTREAM *g, int size, int alignment );
int iinfopatch( SINSTANCE *instance, SINFO **info, int platform, int bigendian, __int64 offset );
int SIMEXI_importsamples( GSTREAM *g, __int64 offsets[], int startframedisk, int startframe, int numframes, int channels,
	int samplerep, int param, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound );
int SIMEXI_exportsamplesmem( SINSTANCE *instance, void **data, int numsamples, int version, SCOMPSTATE *compstate[],
	int offsets[], SSOUND *sound );
int SIMEXI_exportsamplesfile( SINSTANCE *instance, GSTREAM *g, int startsample, int numsamples, int version,
	SCOMPSTATE *compstate[], int offsets[], SSOUND *sound );
int SIMEXI_mpegparseheader( unsigned int header, MPEGAUDIOHDR *mpegheader );
int isstream( GSTREAM *g, int platform, int bigendian );
int infostream( SINSTANCE *instance, SINFO **info, int platform, int bigendian );
int readstream( SINSTANCE *instance, SINFO *info, int platform, int fileformat, int bigendian );
int writeheaderchunk( GSTREAM *g, SINFO *info, int bigendian, int platform, int version );
__int64 writenumchunkschunk( GSTREAM *g, int bigendian );
int writeendchunk( GSTREAM *g, int bigendian );
int writestream( SINSTANCE *instance, SINFO *info, int bigendian, int platform, int version );
int isbank( GSTREAM *g, int bigendian, int platform );
int OpenBank( SINSTANCE *instance, int bigendian );
int infobank( SINSTANCE *instance, SINFO **info, int element, int platform, int bigendian );
int readbank( SINSTANCE *instance, SINFO *info, int element, int platform, int fileformat, int bigendian );
int SIMEXI_envaddsinfo( SINSTANCE *instance, NEWENV *env, SINFO *info, int element );
int wclosebank( SINSTANCE *instance, int bigendian, int platform );
