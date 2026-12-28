#pragma once

#include <simex.h>
#include <rw/audio/core/ftoi.h>
#include "utalk.h"

#include "allocator.h"
#include "filehandle.h"

struct SFILEDRIVER
{
	int ( *about )( SABOUT *about );
	int ( *is )( const char *filename, __int64 offset, Simex::FileHandle *g );
	int ( *open )( SINSTANCE *instance );
	int ( *info )( SINSTANCE *instance, SINFO **info, int element );
	int ( *read )( SINSTANCE *instance, SINFO *info, int element );
	int ( *close )( SINSTANCE *instance );
	int ( *wopen )( SINSTANCE *instance );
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
	Simex::FileHandle *g;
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

int SIMEXI_mpegparseheader( unsigned int header, MPEGAUDIOHDR *mpegheader );

extern SFILEDRIVER sfiledriver[];
extern char *samplerepnames[];
extern char *samplerepswitches[];
extern char sampledatapackingnames[][32];
extern SAMPLEREPINFO simexsamplerepinfo[];
extern int relevantattributes[][4];
extern char shortsamplerepnamebuf[];
extern int relevantbuilt;
extern int SIMEXallowillegal;
extern int SIMEXauditionabouts;
extern int simexgplcodeavailable;
extern void ( *SIMEXwarningcb )( char *message );
extern void ( *SIMEXprogresscb )( int percent );

int SIMEXI_addssound( SINFO *info, int element );
int PlatformToCodecVer( int platform, unsigned char version, signed char samplerep );
SINFO *SIMEXI_allocatesinfo();
int SIMEXI_allocatetracks( SSOUND *sound );
int SIMEXI_allocatecompstate( SCOMPSTATE *compstate[], int channels );
void SIMEXI_freecompstate( SCOMPSTATE *compstate[], int channels );
void sdefaultazimuths( SSOUND *sound );
int puttagmv( Simex::FileHandle *g, unsigned char tag, int defaultvalue, int value );
int puttagm( Simex::FileHandle *g, unsigned char tag, int defaultvalue, int value, int size );
int puttagdata( Simex::FileHandle *g, unsigned char tag, void *data, int size );
int putmarker( Simex::FileHandle *g, unsigned char marker );
int SIMEXI_rendermodesupported( int fileformat, SSOUND *sound );
void SIMEXI_setlasterr( char *error );
void SIMEXI_warningcb( char *format, ... );
void SIMEXI_progresscb( int percent );

namespace Simex
{
	int ImportOpenStub( SINSTANCE *instance );
	int WOpenStreamCmn( SINSTANCE *instance );
	int WCloseStreamCmn( SINSTANCE *instance );
	int writesndstreamtimbre( Simex::FileHandle *g, SINFO *info );
	int aboutpcbank( SABOUT *about );
	int ispcbank( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenPcBank( SINSTANCE *instance );
	int infopcbank( SINSTANCE *instance, SINFO **info, int element );
	int readpcbank( SINSTANCE *instance, SINFO *info, int element );
	int CloseBankCmn( SINSTANCE *instance );
	int WOpenBankCmn( SINSTANCE *instance );
	int writepctimbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writepcbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosepcbank( SINSTANCE *instance );
	int aboutpcstream( SABOUT *about );
	int ispcstream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infopcstream( SINSTANCE *instance, SINFO **info, int element );
	int readpcstream( SINSTANCE *instance, SINFO *info, int element );
	int CloseStreamCmn( SINSTANCE *instance );
	int writepcstreamtimbre( Simex::FileHandle *g, SINFO *info );
	int writepcstream( SINSTANCE *instance, SINFO *info, int element );
	int aboutps2bank( SABOUT *about );
	int isps2bank( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenPs2Bank( SINSTANCE *instance );
	int infops2bank( SINSTANCE *instance, SINFO **info, int element );
	int readps2bank( SINSTANCE *instance, SINFO *info, int element );
	int writeps2timbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writeps2bank( SINSTANCE *instance, SINFO *info, int element );
	int wcloseps2bank( SINSTANCE *instance );
	int aboutps2stream( SABOUT *about );
	int isps2stream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infops2stream( SINSTANCE *instance, SINFO **info, int element );
	int readps2stream( SINSTANCE *instance, SINFO *info, int element );
	int writeps2streamtimbre( Simex::FileHandle *g, SINFO *info );
	int writeps2stream( SINSTANCE *instance, SINFO *info, int element );
	int aboutgcbank( SABOUT *about );
	int isgcbank( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenGcBank( SINSTANCE *instance );
	int infogcbank( SINSTANCE *instance, SINFO **info, int element );
	int readgcbank( SINSTANCE *instance, SINFO *info, int element );
	int writegctimbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writegcbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosegcbank( SINSTANCE *instance );
	int aboutgcstream( SABOUT *about );
	int isgcstream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infogcstream( SINSTANCE *instance, SINFO **info, int element );
	int readgcstream( SINSTANCE *instance, SINFO *info, int element );
	int writegcstreamtimbre( Simex::FileHandle *g, SINFO *info );
	int writegcstream( SINSTANCE *instance, SINFO *info, int element );
	int aboutxboxbank( SABOUT *about );
	int isxboxbank( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenXboxBank( SINSTANCE *instance );
	int infoxboxbank( SINSTANCE *instance, SINFO **info, int element );
	int readxboxbank( SINSTANCE *instance, SINFO *info, int element );
	int writexboxtimbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writexboxbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosexboxbank( SINSTANCE *instance );
	int aboutxboxstream( SABOUT *about );
	int isxboxstream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infoxboxstream( SINSTANCE *instance, SINFO **info, int element );
	int readxboxstream( SINSTANCE *instance, SINFO *info, int element );
	int writexboxstreamtimbre( Simex::FileHandle *g, SINFO *info );
	int writexboxstream( SINSTANCE *instance, SINFO *info, int element );
	int aboutsndstream( SABOUT *about );
	int issndstream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infosndstream( SINSTANCE *instance, SINFO **info, int element );
	int readsndstream( SINSTANCE *instance, SINFO *info, int element );
	int writesndstream( SINSTANCE *instance, SINFO *info, int element );
	int aboutxenonbank( SABOUT *about );
	int isxenonbank( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenXenonBank( SINSTANCE *instance );
	int infoxenonbank( SINSTANCE *instance, SINFO **info, int element );
	int readxenonbank( SINSTANCE *instance, SINFO *info, int element );
	int writexenontimbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writexenonbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosexenonbank( SINSTANCE *instance );
	int aboutpspbank( SABOUT *about );
	int ispspbank( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenPspBank( SINSTANCE *instance );
	int infopspbank( SINSTANCE *instance, SINFO **info, int element );
	int readpspbank( SINSTANCE *instance, SINFO *info, int element );
	int writepsptimbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int writepspbank( SINSTANCE *instance, SINFO *info, int element );
	int wclosepspbank( SINSTANCE *instance );
	int aboutxenonstream( SABOUT *about );
	int isxenonstream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infoxenonstream( SINSTANCE *instance, SINFO **info, int element );
	int readxenonstream( SINSTANCE *instance, SINFO *info, int element );
	int writexenonstreamtimbre( Simex::FileHandle *g, SINFO *info );
	int writexenonstream( SINSTANCE *instance, SINFO *info, int element );
	int AboutSndPlayer( SABOUT *about );
	int ImportIsSndPlayer( const char *filename, __int64 offset, Simex::FileHandle *g );
	int ImportInfoSndPlayer( SINSTANCE *instance, SINFO **info, int element );
	int ImportReadSndPlayer( SINSTANCE *instance, SINFO *info, int element );
	int ImportCloseSndPlayer( SINSTANCE *instance );
	int ExportOpenSndPlayer( SINSTANCE *instance );
	int ExportWriteSndPlayer( SINSTANCE *instance, SINFO *info, int element );
	int aboutpspstream( SABOUT *about );
	int ispspstream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infopspstream( SINSTANCE *instance, SINFO **info, int element );
	int readpspstream( SINSTANCE *instance, SINFO *info, int element );
	int writepspstreamtimbre( Simex::FileHandle *g, SINFO *info );
	int writepspstream( SINSTANCE *instance, SINFO *info, int element );
	int AboutImpResponse( SABOUT *about );
	int ImportIsImpResponse( const char *filename, __int64 offset, Simex::FileHandle *g );
	int ImportInfoImpResponse( SINSTANCE *instance, SINFO **info, int element );
	int ImportReadImpResponse( SINSTANCE *instance, SINFO *info, int element );
	int ImportCloseImpResponse( SINSTANCE *instance );
	int ExportWriteImpResponse( SINSTANCE *instance, SINFO *info, int element );
	int aboutpcbankIntermediate( SABOUT *about );
	int ispcbankIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenPcBankIntermediate( SINSTANCE *instance );
	int infopcbankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readpcbankIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int aboutpcstreamIntermediate( SABOUT *about );
	int ispcstreamIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infopcstreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readpcstreamIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int aboutxenonbankIntermediate( SABOUT *about );
	int isxenonbankIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenXenonBankIntermediate( SINSTANCE *instance );
	int infoxenonbankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readxenonbankIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int aboutxenonstreamIntermediate( SABOUT *about );
	int isxenonstreamIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infoxenonstreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readxenonstreamIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int aboutpspbankIntermediate( SABOUT *about );
	int ispspbankIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenPspBankIntermediate( SINSTANCE *instance );
	int infopspbankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readpspbankIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int aboutpspstreamIntermediate( SABOUT *about );
	int ispspstreamIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int infopspstreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int readpspstreamIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int AboutPs3Bank( SABOUT *about );
	int IsPs3Bank( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenPs3Bank( SINSTANCE *instance );
	int InfoPs3Bank( SINSTANCE *instance, SINFO **info, int element );
	int ReadPs3Bank( SINSTANCE *instance, SINFO *info, int element );
	int WritePs3Timbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int WritePs3Bank( SINSTANCE *instance, SINFO *info, int element );
	int WClosePs3Bank( SINSTANCE *instance );
	int AboutPs3Stream( SABOUT *about );
	int IsPs3Stream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int InfoPs3Stream( SINSTANCE *instance, SINFO **info, int element );
	int ReadPs3Stream( SINSTANCE *instance, SINFO *info, int element );
	int WritePs3StreamTimbre( Simex::FileHandle *g, SINFO *info );
	int WritePs3Stream( SINSTANCE *instance, SINFO *info, int element );
	int AboutPs3BankIntermediate( SABOUT *about );
	int IsPs3BankIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenPs3BankIntermediate( SINSTANCE *instance );
	int InfoPs3BankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int ReadPs3BankIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int AboutPs3StreamIntermediate( SABOUT *about );
	int IsPs3StreamIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int InfoPs3StreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int ReadPs3StreamIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int AboutWiiBank( SABOUT *about );
	int IsWiiBank( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenWiiBank( SINSTANCE *instance );
	int InfoWiiBank( SINSTANCE *instance, SINFO **info, int element );
	int ReadWiiBank( SINSTANCE *instance, SINFO *info, int element );
	int WriteWiiTimbre( Simex::FileHandle *g, NEWENV *env, int element, int track, int pass, int *sampleoffsets, int dataoffset );
	int WriteWiiBank( SINSTANCE *instance, SINFO *info, int element );
	int WCloseWiiBank( SINSTANCE *instance );
	int AboutWiiStream( SABOUT *about );
	int IsWiiStream( const char *filename, __int64 offset, Simex::FileHandle *g );
	int InfoWiiStream( SINSTANCE *instance, SINFO **info, int element );
	int ReadWiiStream( SINSTANCE *instance, SINFO *info, int element );
	int WriteWiiStreamTimbre( Simex::FileHandle *g, SINFO *info );
	int WriteWiiStream( SINSTANCE *instance, SINFO *info, int element );
	int AboutWiiBankIntermediate( SABOUT *about );
	int IsWiiBankIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int OpenWiiBankIntermediate( SINSTANCE *instance );
	int InfoWiiBankIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int ReadWiiBankIntermediate( SINSTANCE *instance, SINFO *info, int element );
	int AboutWiiStreamIntermediate( SABOUT *about );
	int IsWiiStreamIntermediate( const char *filename, __int64 offset, Simex::FileHandle *g );
	int InfoWiiStreamIntermediate( SINSTANCE *instance, SINFO **info, int element );
	int ReadWiiStreamIntermediate( SINSTANCE *instance, SINFO *info, int element );
}

int aboutaiff( SABOUT *about );
int isaiff( const char *filename, __int64 offset, Simex::FileHandle *g );
int infoaiff( SINSTANCE *instance, SINFO **info, int element );
int readaiff( SINSTANCE *instance, SINFO *info, int element );
int closeaiff( SINSTANCE *instance );
int writeaiff( SINSTANCE *instance, SINFO *info, int element );
int aboutwave( SABOUT *about );
int iswave( const char *filename, __int64 offset, Simex::FileHandle *g );
int infowave( SINSTANCE *instance, SINFO **info, int element );
int readwave( SINSTANCE *instance, SINFO *info, int element );
int closewave( SINSTANCE *instance );
int writewave( SINSTANCE *instance, SINFO *info, int element );
int aboutcdxa( SABOUT *about );
int iscdxa( const char *filename, __int64 offset, Simex::FileHandle *g );
int infocdxa( SINSTANCE *instance, SINFO **info, int element );
int readcdxa( SINSTANCE *instance, SINFO *info, int element );
int closecdxa( SINSTANCE *instance );
int writecdxa( SINSTANCE *instance, SINFO *info, int element );
int aboutvag( SABOUT *about );
int isvag( const char *filename, __int64 offset, Simex::FileHandle *g );
int infovag( SINSTANCE *instance, SINFO **info, int element );
int readvag( SINSTANCE *instance, SINFO *info, int element );
int closevag( SINSTANCE *instance );
int writevag( SINSTANCE *instance, SINFO *info, int element );
int aboutraw( SABOUT *about );
int israw( const char *filename, __int64 offset, Simex::FileHandle *g );
int inforaw( SINSTANCE *instance, SINFO **info, int element );
int readraw( SINSTANCE *instance, SINFO *info, int element );
int closeraw( SINSTANCE *instance );
int writeraw( SINSTANCE *instance, SINFO *info, int element );
int aboutqtime( SABOUT *about );
int isqtime( const char *filename, __int64 offset, Simex::FileHandle *g );
int infoqtime( SINSTANCE *instance, SINFO **info, int element );
int readqtime( SINSTANCE *instance, SINFO *info, int element );
int closeqtime( SINSTANCE *instance );
int aboutmpeg( SABOUT *about );
int ismpeg( const char *filename, __int64 offset, Simex::FileHandle *g );
int infompeg( SINSTANCE *instance, SINFO **info, int element );
int readmpeg( SINSTANCE *instance, SINFO *info, int element );
int closempeg( SINSTANCE *instance );
int writempeg( SINSTANCE *instance, SINFO *info, int element );

extern int ( *simexfilter[] )( SSOUND *sound, SIMEXFILTERPARAM *params );
extern int simexfiltersregistered;
extern char *simexfiltertypestrings[];
extern SIMEXFILTERABOUT simexfilterabout[];
void SIMEXI_registerfilters();
void SIMEXI_filterregisterresample();
void SIMEXI_filterregisterresampfilter();
int SIMEX_filtertimestretchgensbsound( SSOUND *sound, int window );
int SIMEX_filterscaleamplitudesound( SSOUND *sound, int amplitude );
int SIMEX_filterfadeinsound( SSOUND *sound, int time );
int SIMEX_filterfadeoutsound( SSOUND *sound, int time );
int SIMEX_filterdownsampletofitsound( SSOUND *sound, int frames );
int SIMEX_filterclipsectionsound( SSOUND *sound, int startframe, int frames );
int SIMEX_filterreverbsound( SSOUND *sound, int preset, int level );
int SIMEX_filtertruncatesustainendsinfo( SINFO *info );
int SIMEX_filtertruncatesustainendsound( SSOUND *sound );
int SIMEX_filtercalcpsxnumframes( SSOUND *sound );
int SIMEX_filterremovesilentvagblocks( SSOUND *sound );

extern const int schancfg3d[][6];
void SIMEXI_aligntag( Simex::FileHandle *g, int size, int alignment );
int isstream( Simex::FileHandle *g, int platform, int bigendian );
int infostream( SINSTANCE *instance, SINFO **info, int platform, int bigendian );
int readstream( SINSTANCE *instance, SINFO *info, int platform, int fileformat, int bigendian );
int writestream( SINSTANCE *instance, SINFO *info, int bigendian, int platform, int version );
int isbank( Simex::FileHandle *g, int bigendian, int platform );
int OpenBank( SINSTANCE *instance, int bigendian );
int infobank( SINSTANCE *instance, SINFO **info, int element, int platform, int bigendian );
int readbank( SINSTANCE *instance, SINFO *info, int element, int platform, int fileformat, int bigendian );
int SIMEXI_envaddsinfo( SINSTANCE *instance, NEWENV *env, SINFO *info, int element );
int wclosebank( SINSTANCE *instance, int bigendian, int platform );

int SIMEXI_exportsamplesfile( SINSTANCE *instance, Simex::FileHandle *g, int startsample, int numsamples, int version,
	SCOMPSTATE *compstate[], int offsets[], SSOUND *sound );
int writeheaderchunk( Simex::FileHandle *g, SINFO *info, int bigendian, int platform, int version );
__int64 writenumchunkschunk( Simex::FileHandle *g, int bigendian );
int writeendchunk( Simex::FileHandle *g, int bigendian );
int iinfopatch( SINSTANCE *instance, SINFO **info, int platform, int bigendian, __int64 offset );
int SIMEXI_importsamples( Simex::FileHandle *g, __int64 offsets[], int startframedisk, int startframe, int numframes, int channels,
	int samplerep, int param, SCOMPSTATE *compstate[], short *sample[], SSOUND *sound );
int SIMEXI_exportsamplesmem( SINSTANCE *instance, void **data, int numsamples, int version, SCOMPSTATE *compstate[],
	int offsets[], SSOUND *sound );

inline int RoundToInt( float value )
{
	return rw::audio::core::FToI::Fast( value );
}
