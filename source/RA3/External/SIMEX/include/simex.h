#pragma once

#define SIMEX_AIFF 0
#define SIMEX_WAVE 1
#define SIMEX_CDXA 3
#define SIMEX_VAG 4
#define SIMEX_RAW 5
#define SIMEX_PCBANK 7
#define SIMEX_PCSTREAM 9
#define SIMEX_PS2BANK 19
#define SIMEX_PS2STREAM 20
#define SIMEX_GCBANK 21
#define SIMEX_GCSTREAM 22
#define SIMEX_XBOXBANK 23
#define SIMEX_XBOXSTREAM 24
#define SIMEX_QUICKTIME 30
#define SIMEX_MPEG 34
#define SIMEX_SNDSTREAM 35
#define SIMEX_XENONBANK 36
#define SIMEX_PSPBANK 37
#define SIMEX_XENONSTREAM 38
#define SIMEX_SNDPLAYER 39
#define SIMEX_PSPSTREAM 40
#define SIMEX_IMPRESPONSE 41
#define SIMEX_PCBANKINT 42
#define SIMEX_PCSTREAMINT 43
#define SIMEX_XENONBANKINT 44
#define SIMEX_XENONSTREAMINT 45
#define SIMEX_PSPBANKINT 46
#define SIMEX_PSPSTREAMINT 47
#define SIMEX_PS3BANK 48
#define SIMEX_PS3STREAM 49
#define SIMEX_PS3BANKINT 50
#define SIMEX_PS3STREAMINT 51
#define SIMEX_WIIBANK 52
#define SIMEX_WIISTREAM 53
#define SIMEX_WIIBANKINT 54
#define SIMEX_WIISTREAMINT 55
#define SIMEX_NUMFILEFORMATS 56

#define SIMEX_S16L_INT 0
#define SIMEX_S16B_INT 1
#define SIMEX_S8_INT 2
#define SIMEX_MT_BLK 4
#define SIMEX_VAG_BLK 5
#define SIMEX_S16B_BLK 7
#define SIMEX_S16L_BLK 8
#define SIMEX_S8_BLK 9
#define SIMEX_EAXA_BLK 10
#define SIMEX_U8_INT 11
#define SIMEX_CDXA_INT 12
#define SIMEX_DVI_INT 13
#define SIMEX_LAYER1 14
#define SIMEX_LAYER2 15
#define SIMEX_LAYER3 16
#define SIMEX_GCADPCM 18
#define SIMEX_S24L_INT 19
#define SIMEX_XBOXADPCM 20
#define SIMEX_S24B_INT 21
#define SIMEX_MT5_BLK 22
#define SIMEX_EALAYER3 23
#define SIMEX_XAS0_INT 24
#define SIMEX_EALAYER30_INT 25
#define SIMEX_ATRAC3_INT 26
#define SIMEX_ATRAC3PLUS_INT 27
#define SIMEX_EAXMA 28
#define SIMEX_XAS_INT 29
#define SIMEX_EALAYER3_INT 30
#define SIMEX_EALAYER3PCM_INT 31
#define SIMEX_EALAYER3SPIKE_INT 32
#define SIMEX_NUMSAMPLEREPS 33

#define SIMEX_PLAYLOC_DEFAULT 0x0000
#define SIMEX_PLAYLOC_MAINCPU 0x0004
#define SIMEX_PLAYLOC_SPU 0x0008
#define SIMEX_PLAYLOC_DS3DHW 0x0010
#define SIMEX_PLAYLOC_IOPCPU 0x0100
#define SIMEX_PLAYLOC_DSP 0x0200
#define SIMEX_PLAYLOC_DS2DHW 0x0400
#define SIMEX_PLAYLOC_RAM 0x0800
#define SIMEX_PLAYLOC_STREAM 0x1000
#define SIMEX_PLAYLOC_GIGASAMPLE 0x2000

#define SIMEX_FILTER_LOOPSTART 30
#define SIMEX_FILTER_LOOPEND 31
#define SIMEX_FILTER_IFNOLOOPSTART 32
#define SIMEX_FILTER_IFNOLOOPEND 33
#define SIMEX_FILTER_MARKTOUSER 34
#define SIMEX_FILTER_SEEKABLE 35
#define SIMEX_FILTER_FILEFORMATVERSION 36
#define SIMEX_FILTER_CHUNKSPERSECOND 37
#define SIMEX_FILTER_CBR 44
#define SIMEX_FILTER_VBR 46
#define SIMEX_FILTER_PLAYLOC 50
#define SIMEX_FILTER_PRIORITY 60
#define SIMEX_FILTER_GIGASAMPLEPERIOD 61
#define SIMEX_FILTER_IRFSAMPLESPERFFTBLOCK 63
#define SIMEX_FILTER_IRFPERCENTFREQCUT 64
#define SIMEX_FILTER_EMBEDUSERDATA 92
#define SIMEX_FILTER_EMBEDTIMESTRETCH 94
#define SIMEX_FILTER_REMOVEUSERDATA_BY_ID 95
#define SIMEX_FILTER_REMOVEUSERDATA_BY_VAL 96
#define SIMEX_FILTER_REMOVEUSERDATA_ALL 97
#define SIMEX_FILTER_RESAMPLE 120
#define SIMEX_FILTER_DOWNSAMPLETOFIT 122
#define SIMEX_FILTER_ALIGNLOOP 124
#define SIMEX_FILTER_PADLOOP 126
#define SIMEX_FILTER_SCALEAMPLITUDE 130
#define SIMEX_FILTER_FADEIN 140
#define SIMEX_FILTER_FADEOUT 142
#define SIMEX_FILTER_CROP 150
#define SIMEX_FILTER_NOCHANNELREORDERING 166
#define SIMEX_FILTER_REMIX 169
#define SIMEX_FILTER_COPYCHAN 174
#define SIMEX_FILTER_CUTCHAN 175
#define SIMEX_FILTER_DISTORT 180
#define SIMEX_FILTER_REVERB 190
#define SIMEX_FILTER_RESAMPFILTER 220
#define SIMEX_NUMFILTERS 300

#define SIMEX_PARAM_INT 0
#define SIMEX_PARAM_STRING 1
#define SIMEX_PARAM_DATA 2
#define SIMEX_PARAM_FLOAT 3

#define SIMEX_MAXSOUNDS 32
#define SIMEX_MAXCHANNELS 64
#define SIMEX_MAXENVELOPE 8
#define SIMEX_MAXTSCHANNELS 6
#define SIMEX_MAXUSERDATA 4
#define SIMEX_MAXMARKERLISTS 200
#define SIMEX_MAXMARKERS 200

namespace Simex
{
class FileHandle;
}

struct SABOUT
{
	signed char Unknown000[8];
	signed char Unknown008[8];
	signed char importsamplereps[16];
	signed char Unknown020[8];
	signed char Unknown028[8];
	signed char exportsamplereps[16];
	int Unknown040;
	int Unknown044;
	unsigned int maxchannels;
	char name[16];
	char description[40];
	unsigned int canimport : 1;
	unsigned int canexport : 1;
	unsigned int Unknown084_2 : 1;
	unsigned int Unknown084_3 : 1;
	unsigned int Unknown084_4 : 1;
	unsigned int Unknown084_5 : 1;
	unsigned int Unknown084_6 : 1;
	unsigned int Unknown084_7 : 1;
	unsigned int Unknown084_8 : 1;
	unsigned int Unknown084_9 : 1;
	unsigned int Unknown084_10 : 1;
	unsigned int Unknown084_11 : 1;
	unsigned int Unknown084_12 : 1;
	unsigned int Unknown084_13 : 1;
	unsigned int Unknown084_14 : 1;
	unsigned int Unknown084_15 : 1;
	unsigned int Unknown084_16 : 1;
	unsigned int Unknown084_17 : 1;
	unsigned int Unknown084_18 : 1;
	unsigned int Unknown084_19 : 1;
	unsigned int Unknown084_20 : 1;
	unsigned int Unknown084_21 : 1;
	unsigned int Unknown084_22 : 1;
	unsigned int Unknown084_23 : 1;
	unsigned int playlocdefault : 1;
	unsigned int playlocmaincpu : 1;
	unsigned int playlocspu : 1;
	unsigned int playlociopcpu : 1;
	unsigned int playlocds2dhw : 1;
	unsigned int playlocds3dhw : 1;
	unsigned int playlocdsp : 1;
	unsigned int playlocram : 1;
	unsigned int playlocstream : 1;
	unsigned int playlocgigasample : 1;
	unsigned int Unknown088_2 : 1;
	unsigned int Unknown088_3 : 29;
	int Unknown08C;
};

struct SMARKER
{
	int id;
	int position;
	int datasize;
	void *data;
};

struct SMARKERLIST
{
	int nummarkers;
	SMARKER *marker[SIMEX_MAXMARKERS];
};

struct SENVELOPE
{
	int duration;
	int volume;
};

struct SSCALINGTABLE
{
	char Unknown00[128];
};

struct SSOUND
{
	SENVELOPE envelope[SIMEX_MAXENVELOPE];
	__int64 Unknown040;
	int codecversion;
	int Unknown04C;
	int azimuth[SIMEX_MAXTSCHANNELS];
	short *sample[SIMEX_MAXCHANNELS];
	void *tsdata[SIMEX_MAXTSCHANNELS];
	void *codebook[SIMEX_MAXTSCHANNELS];
	int codebooksize[SIMEX_MAXTSCHANNELS];
	void *loopstate[SIMEX_MAXTSCHANNELS];
	int loopstatesize[SIMEX_MAXTSCHANNELS];
	char lowvelocity;
	char highvelocity;
	char lownote;
	char highnote;
	short detune;
	short Unknown1E6;
	char Unknown1E8;
	char Unknown1E9;
	char Unknown1EA;
	char Unknown1EB;
	unsigned char version;
	char Unknown1ED;
	char Unknown1EE;
	char basenote;
	char Unknown1F0;
	char Unknown1F1;
	char Unknown1F2;
	char Unknown1F3;
	char priority;
	char samplerep;
	char channels;
	char Unknown1F7;
	SSCALINGTABLE *Unknown1F8;
	SSCALINGTABLE *Unknown1FC;
	unsigned char Unknown200;
	unsigned char Unknown201;
	unsigned char Unknown202;
	unsigned char Unknown203;
	short Unknown204;
	unsigned short playloc;
	SSCALINGTABLE *Unknown208;
	SSCALINGTABLE *Unknown20C;
	int quality;
	int samplerate;
	int numsamples;
	int loopstart;
	int loopend;
	int tssize;
	float gigasampleperiod;
	short irfsamplesperblock;
	short irfpercentfreqcut;
	void *userdata[SIMEX_MAXUSERDATA];
	int userdatasize[SIMEX_MAXUSERDATA];
	SMARKERLIST *markerlist[SIMEX_MAXMARKERLISTS];
	int nummarkerlists;
	int loopoffset[6];
	int sustainloopmode;
	int sustainloopstartid;
	int sustainloopendid;
	int seekable;
	unsigned char nochannelreordering;
	char Unknown59D[3];
};

struct SINFO
{
	SSOUND *sound[SIMEX_MAXSOUNDS];
	float fps;
	short Unknown084;
	unsigned char numsounds;
	unsigned char defaultfps;
};

struct NEWENV;

struct SINSTANCE
{
	int numelements;
	int fileformat;
	int Unknown008;
	int version;
	Simex::FileHandle *g;
	Simex::FileHandle *output;
	char filename[1024];
	__int64 startpos;
	NEWENV *env;
	int Unknown424;
	int Unknown428;
	int Unknown42C;
	int Unknown430;
	int Unknown434;
	int Unknown438;
	int Unknown43C;
};

struct SIMEXFILTERPARAM
{
	int value;
	double fvalue;
	char string[28];
	void *data;
	int datasize;
};

struct SIMEXPARAMABOUT
{
	const char *name;
	const char *switchname;
	const char *description;
	int Unknown00C;
	double min;
	double max;
	const char **stringlist;
	int type;
};

struct SIMEXFILTERABOUT
{
	const char *name;
	const char *switchname;
	const char *description;
	int paramcount;
	char Unknown010;
	char Unknown011;
	SIMEXPARAMABOUT *params;
};

#ifdef __cplusplus
extern "C" {
#endif

void SIMEX_defaultssound( SSOUND *sound );
void SIMEX_defaultsinfo( SINFO *info );
int SIMEX_copysinfo( SINFO *dst, SINFO *src );
int SIMEX_freessound( SINFO *info, int element );
int SIMEX_samplerepexpsupported( int fileformat, int samplerep );
int SIMEX_about( int fileformat, SABOUT *about );
int SIMEX_id( const char *filename, __int64 offset );
int SIMEX_open( const char *filename, __int64 offset, int type, SINSTANCE **instance );
int SIMEX_info( SINSTANCE *instance, SINFO **info, int element );
int SIMEX_read( SINSTANCE *instance, SINFO *info, int element );
int SIMEX_freesinfo( SINFO *info );
int SIMEX_close( SINSTANCE *instance );
int SIMEX_create( const char *filename, int type, SINSTANCE **instance );
int SIMEX_write( SINSTANCE *instance, SINFO *info, int element );
int SIMEX_wclose( SINSTANCE *instance );
char *SIMEX_getshortsamplerepname( int fileformat, int samplerep );
const char *SIMEX_getsamplerepname( int samplerep );
SIMEXFILTERABOUT *SIMEX_filterabout( int filter );
SIMEXFILTERABOUT *SIMEX_filterabout( int filter );
int SIMEX_filterssound( SSOUND *sound, int filter, SIMEXFILTERPARAM *params );
char *SIMEX_getlasterr();

#ifdef __cplusplus
}
#endif
