#include <stdio.h>
#include <string.h>

#include "simexi.h"

int ( *simexfilter[SIMEX_NUMFILTERS] )( SSOUND *sound, SIMEXFILTERPARAM *params );
int simexfiltersregistered;
char *simexfiltertypestrings[SIMEX_NUMFILTERS];
SIMEXFILTERABOUT simexfilterabout[SIMEX_NUMFILTERS];

int SIMEX_filterifnoloopstart( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	if ( sound->loopstart < 0 || params->value < 0 )
		sound->loopstart = params->value;
	if ( sound->loopstart > sound->numsamples - 1 )
		sound->loopstart = sound->numsamples - 1;
	return 0;
}

void SIMEXI_filterregisterifnoloopstart()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_IFNOLOOPSTART];

	about->name = "If No Loop Start";
	about->switchname = "ifnoloops";
	about->description = "The loop start is set to the value given, if there isn't one currently in the file. -1 means no loop start point.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Sample";
	sfpd[0].switchname = "sample";
	sfpd[0].description = "Specify the sample to begin the loop section, -1 means no loop start point";
	sfpd[0].min = -1;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_IFNOLOOPSTART] = SIMEX_filterifnoloopstart;
	simexfiltertypestrings[SIMEX_FILTER_IFNOLOOPSTART] = "SIMEX_FILTER_IFNOLOOPSTART";
}

int SIMEX_filterifnoloopend( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	if ( sound->loopend < 0 || params->value < 0 )
		sound->loopend = params->value;
	if ( sound->loopend > sound->numsamples - 1 )
		sound->loopend = sound->numsamples - 1;
	return 0;
}

void SIMEXI_filterregisterifnoloopend()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_IFNOLOOPEND];

	about->name = "If No Loop End";
	about->switchname = "ifnoloope";
	about->description = "The loop end is set to the value given, if there isn't one currently in the file. -1 means no loop end point";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Sample";
	sfpd[0].switchname = "sample";
	sfpd[0].description = "Specify the sample to end the loop section, -1 means no loop end point.";
	sfpd[0].min = -1;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_IFNOLOOPEND] = SIMEX_filterifnoloopend;
	simexfiltertypestrings[SIMEX_FILTER_IFNOLOOPEND] = "SIMEX_FILTER_IFNOLOOPEND";
}

int SIMEX_filtermarktouser( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	int i;
	SMARKER *curmarker;
	int numbytes;
	int k;
	unsigned char *data;
	unsigned int timestamp;
	int j;
	float rate;
	SMARKERLIST *plist;

	numbytes = 0;
	rate = (float)sound->samplerate;
	if ( sound->nummarkerlists <= 0 )
		return 0;
	for ( i = 0; i < sound->nummarkerlists; i++ )
	{
		plist = sound->markerlist[i];
		numbytes += 4;
		for ( j = 0; j < plist->nummarkers; j++ )
		{
			curmarker = plist->marker[j];
			if ( curmarker )
				numbytes += plist->marker[j]->datasize + 12;
		}
	}
	for ( i = 0; i < SIMEX_MAXUSERDATA; i++ )
	{
		if ( !sound->userdata[i] )
		{
			sound->userdata[i] = Simex::Allocator::Alloc( numbytes );
			if ( !sound->userdata[i] )
			{
				SIMEXI_setlasterr( "Couldn't allocate mem to copy user data chunk." );
				return -1;
			}
			memset( sound->userdata[i], 0, numbytes );
			data = (unsigned char *)sound->userdata[i];
			for ( j = 0; j < sound->nummarkerlists; j++ )
			{
				plist = sound->markerlist[j];
				Simex::FileHandle::PutM( data, plist->nummarkers, 4 );
				data += 4;
				for ( k = 0; k < plist->nummarkers; k++ )
				{
					curmarker = plist->marker[k];
					if ( curmarker )
					{
						Simex::FileHandle::PutM( data, curmarker->id, 4 );
						data += 4;
						timestamp = (unsigned int)( ( curmarker->position * 1000000.0f ) / rate );
						Simex::FileHandle::PutM( data, timestamp, 4 );
						data += 4;
						Simex::FileHandle::PutM( data, curmarker->datasize, 4 );
						data += 4;
						memcpy( data, curmarker->data, curmarker->datasize );
						data += curmarker->datasize;
					}
				}
			}
			sound->userdatasize[i] = numbytes;
			return 0;
		}
	}
	SIMEXI_setlasterr( "Out of list space for user data." );
	return -1;
}

void SIMEXI_filterregistermarktouser()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_MARKTOUSER];

	about->name = "Markers to User Data";
	about->switchname = "markertouser";
	about->description = "Explicitly transfer all the AIFF markers to user data. This is not done by default";
	about->paramcount = 0;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	simexfilter[SIMEX_FILTER_MARKTOUSER] = SIMEX_filtermarktouser;
	simexfiltertypestrings[SIMEX_FILTER_MARKTOUSER] = "SIMEX_FILTER_MARKTOUSER";
}

int SIMEX_filterseekable( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->seekable = 1;
	return 0;
}

void SIMEXI_filterregisterseekable()
{
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_SEEKABLE];

	about->name = "seek table creation filter";
	about->switchname = "seekable";
	about->description = "Indicates that a seek table should be created for the generated asset. This option is only available for SndPlayer assets with playloc ram or stream. By default this option is disabled.";
	about->paramcount = 0;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = NULL;
	simexfilter[SIMEX_FILTER_SEEKABLE] = SIMEX_filterseekable;
	simexfiltertypestrings[SIMEX_FILTER_SEEKABLE] = "SIMEX_FILTER_SEEKABLE";
}

int SIMEX_filterloopstart( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->loopstart = params->value;
	if ( sound->loopstart < -1 )
		sound->loopstart = -1;
	else if ( sound->loopstart > sound->numsamples - 1 )
		sound->loopstart = sound->numsamples - 1;
	return 0;
}

void SIMEXI_filterregisterloopstart()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_LOOPSTART];

	about->name = "Loop Start";
	about->switchname = "loops";
	about->description = "The loop start value sets which sample the loop section begins on.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Sample";
	sfpd[0].switchname = "sample";
	sfpd[0].description = "Specify the sample to begin the loop section, -1 indicates no loop start point.";
	sfpd[0].min = -1;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_LOOPSTART] = SIMEX_filterloopstart;
	simexfiltertypestrings[SIMEX_FILTER_LOOPSTART] = "SIMEX_FILTER_LOOPSTART";
}

int SIMEX_filterloopend( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->loopend = params->value;
	if ( sound->loopend < -1 )
		sound->loopend = -1;
	else if ( sound->loopend > sound->numsamples - 1 )
		sound->loopend = sound->numsamples - 1;
	return 0;
}

void SIMEXI_filterregisterloopend()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_LOOPEND];

	about->name = "Loop End";
	about->switchname = "loope";
	about->description = "The loop end value sets which sample the loop section ends on.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Sample";
	sfpd[0].switchname = "sample";
	sfpd[0].description = "Specify the sample to end the loop section, -1 indicates no loop end point.";
	sfpd[0].min = -1;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_LOOPEND] = SIMEX_filterloopend;
	simexfiltertypestrings[SIMEX_FILTER_LOOPEND] = "SIMEX_FILTER_LOOPEND";
}

int SIMEX_FilterNoChannelReordering( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->nochannelreordering = 1;
	return 0;
}

void SIMEXI_FilterRegisterNoChannelReordering()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_NOCHANNELREORDERING];

	about->name = "No Channel Reordering";
	about->switchname = "nochannelreordering";
	about->description = "Disables the remapping of channel ordering during reading or writing of files to or from the ITU channel mapping standard used to represent sample data internally. By default when file formats with well defined channel mapping standards are read and written in supported configurations (for example quad and 5.1 configurations in WAVE files), they are reordered if not in the ITU standard as necessary. This allows the channel configurations for surround material to be preserved as expected when the asset is converted. In some cases it is desirable to not have channel order remapping occur. For example, a 6 channel file may not represent the typical 5.1 configuration, but instead be a representation of 3 stereo pairs.";
	about->paramcount = 0;
	about->Unknown010 = 1;
	about->Unknown011 = 1;
	about->params = sfpd;
	simexfilter[SIMEX_FILTER_NOCHANNELREORDERING] = SIMEX_FilterNoChannelReordering;
	simexfiltertypestrings[SIMEX_FILTER_NOCHANNELREORDERING] = "SIMEX_FILTER_NOCHANNELREORDERING";
}

float SIMEXI_getalignratio( int samplerate, int loopstart, int loopend, int alignment, int step, int tolerance )
{
	int halfalign;
	int newrate;
	float scale;
	int newloopstart;
	int newloopend;
	int err;

	if ( !( ( loopend + 1 - loopstart ) % alignment ) )
		return 1.0f;
	newrate = samplerate;
	halfalign = alignment / 2;
	do
	{
		newrate += step;
		scale = (float)newrate / (float)samplerate;
		newloopstart = (int)( loopstart * scale + 0.5f );
		newloopend = (int)( loopend * scale + 0.5f );
		err = newloopend + 1 - newloopstart;
		err = err % alignment;
		if ( err > halfalign )
			err = alignment - err;
	} while ( err > tolerance && newrate > 100 && newrate < 65536 );
	return scale;
}

int SIMEXI_filteralignloop( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	float lorate;
	float hirate;
	int startpad;
	int tolerance;
	char errbuf[80];
	SIMEXFILTERPARAM padarg;
	SIMEXFILTERPARAM resamplearg;
	SIMEXFILTERPARAM croparg[2];

	if ( params->value < 2 || params->value > 1024 )
	{
		sprintf( errbuf, "Alignment of %i is invalid.\n", params->value );
		SIMEXI_setlasterr( errbuf );
		return -1;
	}
	if ( sound->loopstart < 0 || sound->loopend < 1 )
		return 0;
	tolerance = -1;
	do
	{
		tolerance++;
		hirate = SIMEXI_getalignratio( sound->samplerate, sound->loopstart, sound->loopend, params->value, 1, tolerance );
		lorate = SIMEXI_getalignratio( sound->samplerate, sound->loopstart, sound->loopend, params->value, -1, tolerance );
	} while ( hirate > 1.1f && lorate < 0.9f );
	if ( tolerance )
		SIMEXI_warningcb( "Couldn't align loop points perfectly." );
	padarg.value = 16384;
	SIMEX_filterssound( sound, SIMEX_FILTER_PADLOOP, &padarg );
	if ( hirate - 1.0f < 1.0f - lorate )
		resamplearg.value = (int)( sound->samplerate * hirate + 0.5f );
	else
		resamplearg.value = (int)( sound->samplerate * lorate + 0.5f );
	SIMEX_filterssound( sound, SIMEX_FILTER_RESAMPLE, &resamplearg );
	startpad = params->value - sound->loopstart % params->value;
	if ( startpad != params->value )
	{
		croparg[0].value = -startpad;
		croparg[1].value = sound->numsamples + startpad;
		SIMEX_filterssound( sound, SIMEX_FILTER_CROP, croparg );
	}
	return 0;
}

void SIMEXI_filterregisteralignloop()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_ALIGNLOOP];

	about->name = "Align Loop";
	about->switchname = "alignloop";
	about->description = "Resample and insert silence to line loop points up to alignment restrictions.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Alignment";
	sfpd[0].switchname = "alignment";
	sfpd[0].description = "Specify the alignment restriction.";
	sfpd[0].min = 2;
	sfpd[0].max = 1024;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_ALIGNLOOP] = SIMEXI_filteralignloop;
	simexfiltertypestrings[SIMEX_FILTER_ALIGNLOOP] = "SIMEX_FILTER_ALIGNLOOP";
}

int SIMEXI_filterpadloop( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	short *sample;
	int i;
	int srcpos;
	char errbuf[80];
	int offset;
	int left;
	int len;

	if ( params->value < 0 )
	{
		sprintf( errbuf, "Padding of %i is invalid.\n", params->value );
		SIMEXI_setlasterr( errbuf );
		return -1;
	}
	if ( sound->loopstart < 0 || sound->loopend < 1 )
		return 0;
	sound->numsamples = sound->loopend + params->value + 1;
	for ( i = 0; i < sound->channels; i++ )
	{
		sample = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
		if ( !sample )
		{
			SIMEXI_setlasterr( "Couldn't allocate memory to pad loop." );
			return -1;
		}
		memcpy( sample, sound->sample[i], sound->loopend * 2 + 2 );
		left = params->value;
		srcpos = sound->loopstart;
		offset = sound->loopend + 1;
		while ( left > 0 )
		{
			len = sound->loopend + 1 - srcpos;
			if ( len <= 0 )
			{
				srcpos = sound->loopstart;
				len = sound->loopend + 1 - srcpos;
			}
			if ( left < len )
				len = left;
			memcpy( sample + offset, sound->sample[i] + srcpos, len * 2 );
			left -= len;
			offset += len;
			srcpos += len;
		}
		if ( sound->sample[i] )
			Simex::Allocator::Free( sound->sample[i] );
		sound->sample[i] = sample;
	}
	return 0;
}

void SIMEXI_filterregisterpadloop()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_PADLOOP];

	about->name = "Pad Loop";
	about->switchname = "padloop";
	about->description = "Extend and/or replace samples after loop end point with the samples that begin at the loop start point.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Padding";
	sfpd[0].switchname = "padding";
	sfpd[0].description = "Specify the amount of samples to pad out after the loop end point.";
	sfpd[0].min = 0;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_PADLOOP] = SIMEXI_filterpadloop;
	simexfiltertypestrings[SIMEX_FILTER_PADLOOP] = "SIMEX_FILTER_PADLOOP";
}

int SIMEX_filtercbr( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->quality = params->value;
	return 0;
}

void SIMEXI_filterregistercbr()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_CBR];

	about->name = "Constant Bit Rate";
	about->switchname = "cbr";
	about->description = "The constant bit rate is used to set the level of compression. Note that VBR (variable bit rate) should be used instead when supported as it is superior in both interface usability and compression results.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Bit Rate";
	sfpd[0].switchname = "bitrate";
	sfpd[0].description = "Specify in bits per second, which will be divided among all channels.";
	sfpd[0].min = 8000;
	sfpd[0].max = 960000;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_CBR] = SIMEX_filtercbr;
	simexfiltertypestrings[SIMEX_FILTER_CBR] = "SIMEX_FILTER_CBR";
}

int SIMEX_filtervbr( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->quality = params->value;
	return 0;
}

void SIMEXI_filterregistervbr()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_VBR];

	about->name = "Compression Quality";
	about->switchname = "vbr";
	about->description = "The variable bitrate quality is used to set the level of compression. If no CBR or VBR rate is ever specified or determined from a source file, a default VBR of 50 will be chosen.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Variable Bit Rate Compression Quality";
	sfpd[0].switchname = "quality";
	sfpd[0].description = "Specify compression quality, 0 = highest compression (bad sound quality), 100 = lowest compression (good sound quality)";
	sfpd[0].min = 0;
	sfpd[0].max = 100;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_VBR] = SIMEX_filtervbr;
	simexfiltertypestrings[SIMEX_FILTER_VBR] = "SIMEX_FILTER_VBR";
}

int SIMEX_filtergigasampleperiod( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->gigasampleperiod = (float)params->fvalue;
	return 0;
}

void SIMEXI_filterregistergigasampleperiod()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_GIGASAMPLEPERIOD];

	about->name = "Gigasample In-RAM Period";
	about->switchname = "gigaram";
	about->description = "Portion of gigasample data that reside in RAM.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Period";
	sfpd[0].switchname = "period";
	sfpd[0].description = "Specified in seconds.";
	sfpd[0].min = 0;
	sfpd[0].max = 10000;
	sfpd[0].type = SIMEX_PARAM_FLOAT;
	simexfilter[SIMEX_FILTER_GIGASAMPLEPERIOD] = SIMEX_filtergigasampleperiod;
	simexfiltertypestrings[SIMEX_FILTER_GIGASAMPLEPERIOD] = "SIMEX_FILTER_GIGASAMPLEPERIOD";
}

int SIMEX_filterIrfSamplesPerFFTBlock( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->irfsamplesperblock = (short)params->value;
	return 0;
}

void SIMEXI_filterRegisterIrfSamplesPerFFTBlock()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_IRFSAMPLESPERFFTBLOCK];

	about->name = "Impulse Response File (irf) Samples per FFT Block";
	about->switchname = "irfsamplesperblock";
	about->description = "Number of samples per FFT Block in an impulse response file (-impresponse).";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Samples";
	sfpd[0].switchname = "samples";
	sfpd[0].description = "Must be integer multiple of platform mixer frame size.";
	sfpd[0].min = 256;
	sfpd[0].max = 8192;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_IRFSAMPLESPERFFTBLOCK] = SIMEX_filterIrfSamplesPerFFTBlock;
	simexfiltertypestrings[SIMEX_FILTER_IRFSAMPLESPERFFTBLOCK] = "SIMEX_FILTER_IRFSAMPLESPERFFTBLOCK";
}

int SIMEX_filterIrfPercentFreqCut( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	sound->irfpercentfreqcut = (short)params->value;
	return 0;
}

void SIMEXI_filterRegisterIrfPercentFreqCut()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_IRFPERCENTFREQCUT];

	about->name = "Impulse Response File (irf) Percentage Cut of the Spectrum (from max frequency down)";
	about->switchname = "irfpercentfreqcut";
	about->description = "Percentage Cut of the Spectrum in an impulse response file (-impresponse).";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Percent Cut";
	sfpd[0].switchname = "percent";
	sfpd[0].description = "Percentage Cut of the Spectrum.";
	sfpd[0].min = 0;
	sfpd[0].max = 99;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_IRFPERCENTFREQCUT] = SIMEX_filterIrfPercentFreqCut;
	simexfiltertypestrings[SIMEX_FILTER_IRFPERCENTFREQCUT] = "SIMEX_FILTER_IRFPERCENTFREQCUT";
}

int SIMEX_filterplayloc( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	char errbuf[80];

	if ( !strcmp( params->string, "spu" ) )
		sound->playloc = SIMEX_PLAYLOC_SPU;
	else if ( !strcmp( params->string, "maincpu" ) )
		sound->playloc = SIMEX_PLAYLOC_MAINCPU;
	else if ( !strcmp( params->string, "iopcpu" ) )
		sound->playloc = SIMEX_PLAYLOC_IOPCPU;
	else if ( !strcmp( params->string, "ds2dhw" ) )
		sound->playloc = SIMEX_PLAYLOC_DS2DHW;
	else if ( !strcmp( params->string, "ds3dhw" ) )
		sound->playloc = SIMEX_PLAYLOC_DS3DHW;
	else if ( !strcmp( params->string, "dsp" ) )
		sound->playloc = SIMEX_PLAYLOC_DSP;
	else if ( !strcmp( params->string, "ram" ) )
		sound->playloc = SIMEX_PLAYLOC_RAM;
	else if ( !strcmp( params->string, "stream" ) )
		sound->playloc = SIMEX_PLAYLOC_STREAM;
	else if ( !strcmp( params->string, "gigasample" ) )
		sound->playloc = SIMEX_PLAYLOC_GIGASAMPLE;
	else if ( !strcmp( params->string, "default" ) )
		sound->playloc = SIMEX_PLAYLOC_DEFAULT;
	else
	{
		sprintf( errbuf, "Play-back location of %s is unknown.\n", params->string );
		SIMEXI_setlasterr( errbuf );
		return -1;
	}
	return 0;
}

void SIMEXI_filterregisterplayloc()
{
	static SIMEXPARAMABOUT sfpd[1];
	static const char *stringlist[] = { "default", "spu", "maincpu", "iopcpu", "ds2dhw", "ds3dhw", "dsp", "ram", "stream", "gigasample", "" };
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_PLAYLOC];

	about->name = "Play-back Location";
	about->switchname = "playloc";
	about->description = "The play-back location determines what system a sound will be played from.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Play-back Location";
	sfpd[0].switchname = "location";
	sfpd[0].description = "Location can be one of 'default', 'spu', 'maincpu', 'iopcpu', 'ds2dhw', 'ds3dhw', 'dsp', 'ram', 'stream', or 'gigasample'.";
	sfpd[0].type = SIMEX_PARAM_STRING;
	sfpd[0].stringlist = stringlist;
	simexfilter[SIMEX_FILTER_PLAYLOC] = SIMEX_filterplayloc;
	simexfiltertypestrings[SIMEX_FILTER_PLAYLOC] = "SIMEX_FILTER_PLAYLOC";
}

int SIMEX_filterpriority( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	if ( params->value < 0 || params->value > 100 )
	{
		SIMEXI_setlasterr( "Priority must be in range 0..100." );
		return -1;
	}
	sound->priority = (char)params->value;
	return 0;
}

void SIMEXI_filterregisterpriority()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_PRIORITY];

	about->name = "Voice Priority";
	about->switchname = "priority";
	about->description = "Set priority for voice allocation.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Value";
	sfpd[0].switchname = "value";
	sfpd[0].description = "Specify priority for playback (default is 0, 100 is highest).";
	sfpd[0].min = 0;
	sfpd[0].max = 100;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_PRIORITY] = SIMEX_filterpriority;
	simexfiltertypestrings[SIMEX_FILTER_PRIORITY] = "SIMEX_FILTER_PRIORITY";
}

int SIMEX_filterembeduserdata( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	int i;

	for ( i = 0; i < SIMEX_MAXUSERDATA; i++ )
	{
		if ( !sound->userdata[i] )
		{
			sound->userdata[i] = Simex::Allocator::Alloc( params->datasize );
			if ( !sound->userdata[i] )
			{
				SIMEXI_setlasterr( "Couldn't allocate mem to copy user data chunk." );
				return -1;
			}
			memcpy( sound->userdata[i], params->data, params->datasize );
			sound->userdatasize[i] = params->datasize;
			return 0;
		}
	}
	SIMEXI_setlasterr( "Out of list space for user data." );
	return -1;
}

void SIMEXI_filterregisterembeduserdata()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_EMBEDUSERDATA];

	about->name = "Embed User Data";
	about->switchname = "embeduser";
	about->description = "Attach user data to a sample.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "User Data";
	sfpd[0].switchname = "data";
	sfpd[0].description = "Specify user data to attach to sample.";
	sfpd[0].min = 0;
	sfpd[0].max = 0;
	sfpd[0].type = SIMEX_PARAM_DATA;
	simexfilter[SIMEX_FILTER_EMBEDUSERDATA] = SIMEX_filterembeduserdata;
	simexfiltertypestrings[SIMEX_FILTER_EMBEDUSERDATA] = "SIMEX_FILTER_EMBEDUSERDATA";
}

int SIMEX_filterremoveuserdata_all( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	int i;

	for ( i = 0; i < SIMEX_MAXUSERDATA; i++ )
	{
		if ( sound->userdata[i] )
		{
			Simex::Allocator::Free( sound->userdata[i] );
			sound->userdata[i] = NULL;
			sound->userdatasize[i] = 0;
		}
	}
	return 0;
}

void SIMEXI_filterregisterremoveuserdata_all()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_REMOVEUSERDATA_ALL];

	about->name = "Remove All User Data";
	about->switchname = "removeuserall";
	about->description = "Remove all user data from a sample. (No parameter is required)";
	about->paramcount = 0;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	simexfilter[SIMEX_FILTER_REMOVEUSERDATA_ALL] = SIMEX_filterremoveuserdata_all;
	simexfiltertypestrings[SIMEX_FILTER_REMOVEUSERDATA_ALL] = "SIMEX_FILTER_REMOVEUSERDATA_ALL";
}

int SIMEX_filterremoveuserdata_by_id( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	char *id;
	int i;
	char *revid;
	int j;
	int max;
	char swap[5] = { 0 };

	id = params->string;
	j = 3;
	for ( i = 0; i < 4; i++ )
		swap[j--] = params->string[i];
	revid = swap;
	for ( i = 0; i < SIMEX_MAXUSERDATA; i++ )
	{
		if ( sound->userdata[i] && ( !memcmp( sound->userdata[i], id, 4 ) || !memcmp( sound->userdata[i], revid, 4 ) ) )
		{
			Simex::Allocator::Free( sound->userdata[i] );
			sound->userdata[i] = NULL;
			sound->userdatasize[i] = 0;
		}
	}
	max = SIMEX_MAXUSERDATA - 1;
	for ( i = 0; i < max; i++ )
	{
		if ( !sound->userdatasize[i] )
		{
			sound->userdata[i] = sound->userdata[i + 1];
			sound->userdata[i + 1] = NULL;
			sound->userdatasize[i] = sound->userdatasize[i + 1];
			sound->userdatasize[i + 1] = 0;
		}
	}
	return 0;
}

void SIMEXI_filterregisterremoveuserdata_by_id()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_REMOVEUSERDATA_BY_ID];

	about->name = "Remove User Data By ID";
	about->switchname = "removeuserbyid";
	about->description = "Remove user data chunks from a sample, which ID matches the given value.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Chunk ID";
	sfpd[0].switchname = "id";
	sfpd[0].description = "Specified as the id of the chunk(s) to be removed.  It must be a four-letter id. (eg. MYID)";
	sfpd[0].min = 0;
	sfpd[0].max = 0;
	sfpd[0].type = SIMEX_PARAM_STRING;
	simexfilter[SIMEX_FILTER_REMOVEUSERDATA_BY_ID] = SIMEX_filterremoveuserdata_by_id;
	simexfiltertypestrings[SIMEX_FILTER_REMOVEUSERDATA_BY_ID] = "SIMEX_FILTER_REMOVEUSERDATA_BY_ID";
}

int SIMEX_filterremoveuserdata_by_value( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	char *value;
	int i;
	int j;
	int max;
	char swap[5] = { 0 };
	char *revvalue;

	value = (char *)&params->value;
	j = 3;
	for ( i = 0; i < 4; i++ )
		swap[j--] = value[i];
	revvalue = swap;
	for ( i = 0; i < SIMEX_MAXUSERDATA; i++ )
	{
		if ( sound->userdata[i] && ( !memcmp( sound->userdata[i], value, 4 ) || !memcmp( sound->userdata[i], revvalue, 4 ) ) )
		{
			Simex::Allocator::Free( sound->userdata[i] );
			sound->userdata[i] = NULL;
			sound->userdatasize[i] = 0;
		}
	}
	max = SIMEX_MAXUSERDATA - 1;
	for ( i = 0; i < max; i++ )
	{
		if ( !sound->userdatasize[i] )
		{
			sound->userdata[i] = sound->userdata[i + 1];
			sound->userdata[i + 1] = NULL;
			sound->userdatasize[i] = sound->userdatasize[i + 1];
			sound->userdatasize[i + 1] = 0;
		}
	}
	return 0;
}

void SIMEXI_filterregisterremoveuserdata_by_value()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_REMOVEUSERDATA_BY_VAL];

	about->name = "Remove User Data By Value";
	about->switchname = "removeuserbyvalue";
	about->description = "Remove user data chunks from a sample, which ID matches the given value.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Chunk ID in any format.";
	sfpd[0].switchname = "value";
	sfpd[0].description = "Specified as the id of the chunk(s) to be removed.  The value entered can be of any standard format, but you must specify it clearly. (eg. 0x4F64EA6C)";
	sfpd[0].min = -2147483647 - 1;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_REMOVEUSERDATA_BY_VAL] = SIMEX_filterremoveuserdata_by_value;
	simexfiltertypestrings[SIMEX_FILTER_REMOVEUSERDATA_BY_VAL] = "SIMEX_FILTER_REMOVEUSERDATA_BY_VAL";
}

int SIMEX_filterembedtimestretch( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	return SIMEX_filtertimestretchgensbsound( sound, params->value );
}

void SIMEXI_filterregisterembedtimestretch()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_EMBEDTIMESTRETCH];

	about->name = "Embed Time Stretch Data";
	about->switchname = "embedts";
	about->description = "Generate and embed additional data needed to perform run-time time stretch.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Window Size";
	sfpd[0].switchname = "window";
	sfpd[0].description = "Window size to use to correlate sample data, specified in microseconds. 9000 is a good default.";
	sfpd[0].min = 1000;
	sfpd[0].max = 100000;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_EMBEDTIMESTRETCH] = SIMEX_filterembedtimestretch;
	simexfiltertypestrings[SIMEX_FILTER_EMBEDTIMESTRETCH] = "SIMEX_FILTER_EMBEDTIMESTRETCH";
}

int SIMEX_filterdownsampletofit( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	if ( SIMEX_filterdownsampletofitsound( sound, params->value ) )
		return 0;
	return -1;
}

void SIMEXI_filterregisterdownsampletofit()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_DOWNSAMPLETOFIT];

	about->name = "Down-sample To Fit";
	about->switchname = "dstofit";
	about->description = "Ensure sample uses no more than N frames by reducing sample rate until it fits.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Frames";
	sfpd[0].switchname = "frames";
	sfpd[0].description = "Specify maximum amount of frames allowable in sample.";
	sfpd[0].min = 1;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_DOWNSAMPLETOFIT] = SIMEX_filterdownsampletofit;
	simexfiltertypestrings[SIMEX_FILTER_DOWNSAMPLETOFIT] = "SIMEX_FILTER_DOWNSAMPLETOFIT";
}

int SIMEX_filterscaleamplitude( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	SIMEX_filterscaleamplitudesound( sound, (int)params->fvalue );
	return 0;
}

void SIMEXI_filterregisterscaleamplitude()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_SCALEAMPLITUDE];

	about->name = "Scale Amplitude";
	about->switchname = "sa";
	about->description = "Scale amplitude of sample.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Amplitude";
	sfpd[0].switchname = "amplitude";
	sfpd[0].description = "Specified as percentage of original volume.";
	sfpd[0].min = -10000;
	sfpd[0].max = 10000;
	sfpd[0].type = SIMEX_PARAM_FLOAT;
	simexfilter[SIMEX_FILTER_SCALEAMPLITUDE] = SIMEX_filterscaleamplitude;
	simexfiltertypestrings[SIMEX_FILTER_SCALEAMPLITUDE] = "SIMEX_FILTER_SCALEAMPLITUDE";
}

int SIMEX_filterfadein( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	SIMEX_filterfadeinsound( sound, params->value );
	return 0;
}

void SIMEXI_filterregisterfadein()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_FADEIN];

	about->name = "Fade In";
	about->switchname = "fadein";
	about->description = "Apply linear fade-in to sample.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Time";
	sfpd[0].switchname = "time";
	sfpd[0].description = "Specified as milliseconds into sample to achieve full amplitude.";
	sfpd[0].min = 0;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_FADEIN] = SIMEX_filterfadein;
	simexfiltertypestrings[SIMEX_FILTER_FADEIN] = "SIMEX_FILTER_FADEIN";
}

int SIMEX_filterfadeout( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	SIMEX_filterfadeoutsound( sound, params->value );
	return 0;
}

void SIMEXI_filterregisterfadeout()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_FADEOUT];

	about->name = "Fade Out";
	about->switchname = "fadeout";
	about->description = "Apply linear fade-out to sample.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Time";
	sfpd[0].switchname = "time";
	sfpd[0].description = "Specified as milliseconds to end of sample to begin fade to zero amplitude.";
	sfpd[0].min = 0;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_FADEOUT] = SIMEX_filterfadeout;
	simexfiltertypestrings[SIMEX_FILTER_FADEOUT] = "SIMEX_FILTER_FADEOUT";
}

int SIMEX_filtercrop( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	if ( SIMEX_filterclipsectionsound( sound, params[0].value, params[1].value ) )
		return 1;
	return -1;
}

void SIMEXI_filterregistercrop()
{
	static SIMEXPARAMABOUT sfpd[2];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_CROP];

	about->name = "Crop";
	about->switchname = "crop";
	about->description = "Crop a section of a sample.";
	about->paramcount = 2;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Start Frame";
	sfpd[0].switchname = "startframe";
	sfpd[0].description = "Specify frame to begin crop at. Negative values insert silence at start of crop.";
	sfpd[0].min = -2147483647;
	sfpd[0].max = 2147483647;
	sfpd[0].type = SIMEX_PARAM_INT;
	sfpd[1].name = "Frames";
	sfpd[1].switchname = "frames";
	sfpd[1].description = "Specify number of frames to crop. Specifying past original sample will insert silence at end of crop.";
	sfpd[1].min = 1;
	sfpd[1].max = 2147483647;
	sfpd[1].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_CROP] = SIMEX_filtercrop;
	simexfiltertypestrings[SIMEX_FILTER_CROP] = "SIMEX_FILTER_CROP";
}

int SIMEX_FilterRemix( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	int i;
	char errbuf[80];
	float left;
	float right;
	int channelcount;
	float sum;
	int j;

	if ( !strcmp( params->string, "mono" ) )
	{
		channelcount = sound->channels;
		if ( channelcount == 6 )
			channelcount = 5;
		for ( i = 0; i < sound->numsamples; i++ )
		{
			sum = 0.0f;
			for ( j = 0; j < channelcount; j++ )
				sum += sound->sample[j][i];
			if ( sum > 32767.0f )
				sum = 32767.0f;
			else if ( sum < -32768.0f )
				sum = -32768.0f;
			sound->sample[0][i] = (short)sum;
		}
		for ( i = 1; i < sound->channels; i++ )
		{
			Simex::Allocator::Free( sound->sample[i] );
			sound->sample[i] = NULL;
		}
		sound->channels = 1;
	}
	else if ( !strcmp( params->string, "stereo" ) )
	{
		if ( sound->channels == 6 )
		{
			for ( i = 0; i < sound->numsamples; i++ )
			{
				left = sound->sample[0][i] + sound->sample[3][i] + sound->sample[1][i] * 0.707f;
				right = sound->sample[2][i] + sound->sample[4][i] + sound->sample[1][i] * 0.707f;
				if ( left > 32767.0f )
					left = 32767.0f;
				else if ( left < -32768.0f )
					left = -32768.0f;
				if ( right > 32767.0f )
					right = 32767.0f;
				else if ( right < -32768.0f )
					right = -32768.0f;
				sound->sample[0][i] = (short)left;
				sound->sample[1][i] = (short)right;
			}
			Simex::Allocator::Free( sound->sample[2] );
			sound->sample[2] = NULL;
			Simex::Allocator::Free( sound->sample[3] );
			sound->sample[3] = NULL;
			Simex::Allocator::Free( sound->sample[4] );
			sound->sample[4] = NULL;
			Simex::Allocator::Free( sound->sample[5] );
			sound->sample[5] = NULL;
		}
		else if ( sound->channels == 4 )
		{
			for ( i = 0; i < sound->numsamples; i++ )
			{
				left = sound->sample[0][i] + sound->sample[2][i];
				right = sound->sample[1][i] + sound->sample[3][i];
				if ( left > 32767.0f )
					left = 32767.0f;
				else if ( left < -32768.0f )
					left = -32768.0f;
				if ( right > 32767.0f )
					right = 32767.0f;
				else if ( right < -32768.0f )
					right = -32768.0f;
				sound->sample[0][i] = (short)left;
				sound->sample[1][i] = (short)right;
			}
			Simex::Allocator::Free( sound->sample[2] );
			sound->sample[2] = NULL;
			Simex::Allocator::Free( sound->sample[3] );
			sound->sample[3] = NULL;
		}
		else if ( sound->channels == 2 )
		{
		}
		else if ( sound->channels == 1 )
		{
			sound->sample[1] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			for ( i = 0; i < sound->numsamples; i++ )
			{
				left = sound->sample[0][i] * 0.707f;
				sound->sample[0][i] = (short)left;
				sound->sample[1][i] = sound->sample[0][i];
			}
		}
		else
			goto unsupported;
		sound->channels = 2;
	}
	else if ( !strcmp( params->string, "quad" ) )
	{
		if ( sound->channels == 6 )
		{
			for ( i = 0; i < sound->numsamples; i++ )
			{
				sum = sound->sample[1][i] * 0.707f;
				left = sound->sample[0][i] + sum;
				right = sound->sample[2][i] + sum;
				if ( left > 32767.0f )
					left = 32767.0f;
				else if ( left < -32768.0f )
					left = -32768.0f;
				if ( right > 32767.0f )
					right = 32767.0f;
				else if ( right < -32768.0f )
					right = -32768.0f;
				sound->sample[0][i] = (short)left;
				sound->sample[1][i] = (short)right;
				sound->sample[2][i] = sound->sample[3][i];
				sound->sample[3][i] = sound->sample[4][i];
			}
			Simex::Allocator::Free( sound->sample[4] );
			sound->sample[4] = NULL;
			Simex::Allocator::Free( sound->sample[5] );
			sound->sample[5] = NULL;
		}
		else if ( sound->channels == 4 )
		{
		}
		else if ( sound->channels == 2 )
		{
			sound->sample[2] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			memset( sound->sample[2], 0, sound->numsamples * 2 );
			sound->sample[3] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			memset( sound->sample[3], 0, sound->numsamples * 2 );
		}
		else if ( sound->channels == 1 )
		{
			sound->sample[1] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			sound->sample[2] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			memset( sound->sample[2], 0, sound->numsamples * 2 );
			sound->sample[3] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			memset( sound->sample[3], 0, sound->numsamples * 2 );
			for ( i = 0; i < sound->numsamples; i++ )
			{
				left = sound->sample[0][i] * 0.707f;
				sound->sample[0][i] = (short)left;
				sound->sample[1][i] = sound->sample[0][i];
			}
		}
		else
			goto unsupported;
		sound->channels = 4;
	}
	else if ( !strcmp( params->string, "5.1" ) )
	{
		if ( sound->channels == 6 )
		{
		}
		else if ( sound->channels == 4 )
		{
			sound->sample[4] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			sound->sample[5] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			for ( i = 0; i < sound->numsamples; i++ )
			{
				sound->sample[4][i] = sound->sample[3][i];
				sound->sample[3][i] = sound->sample[2][i];
				sound->sample[2][i] = sound->sample[1][i];
			}
			memset( sound->sample[1], 0, sound->numsamples * 2 );
			memset( sound->sample[5], 0, sound->numsamples * 2 );
		}
		else if ( sound->channels == 2 )
		{
			for ( i = 2; i < 6; i++ )
				sound->sample[i] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			for ( i = 0; i < sound->numsamples; i++ )
				sound->sample[2][i] = sound->sample[1][i];
			memset( sound->sample[1], 0, sound->numsamples * 2 );
			memset( sound->sample[3], 0, sound->numsamples * 2 );
			memset( sound->sample[4], 0, sound->numsamples * 2 );
			memset( sound->sample[5], 0, sound->numsamples * 2 );
		}
		else if ( sound->channels == 1 )
		{
			for ( i = 1; i < 6; i++ )
				sound->sample[i] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			for ( i = 0; i < sound->numsamples; i++ )
			{
				sum = sound->sample[0][i] * 0.707f;
				sound->sample[0][i] = (short)sum;
				sound->sample[2][i] = sound->sample[0][i];
			}
			memset( sound->sample[1], 0, sound->numsamples * 2 );
			memset( sound->sample[3], 0, sound->numsamples * 2 );
			memset( sound->sample[4], 0, sound->numsamples * 2 );
			memset( sound->sample[5], 0, sound->numsamples * 2 );
		}
		else
			goto unsupported;
		sound->channels = 6;
	}
	else if ( !strcmp( params->string, "prologic2" ) )
	{
		if ( sound->channels == 6 )
		{
			for ( i = 0; i < sound->numsamples; i++ )
			{
				left = sound->sample[0][i] + sound->sample[1][i] * 0.707f + sound->sample[3][i] * -0.87035573f + sound->sample[4][i] * 0.49242356f;
				right = sound->sample[2][i] + sound->sample[1][i] * 0.707f + sound->sample[3][i] * -0.49242356f + sound->sample[4][i] * 0.87035573f;
				if ( left > 32767.0f )
					left = 32767.0f;
				else if ( left < -32768.0f )
					left = -32768.0f;
				if ( right > 32767.0f )
					right = 32767.0f;
				else if ( right < -32768.0f )
					right = -32768.0f;
				sound->sample[0][i] = (short)left;
				sound->sample[1][i] = (short)right;
			}
			Simex::Allocator::Free( sound->sample[2] );
			sound->sample[2] = NULL;
			Simex::Allocator::Free( sound->sample[3] );
			sound->sample[3] = NULL;
			Simex::Allocator::Free( sound->sample[4] );
			sound->sample[4] = NULL;
			Simex::Allocator::Free( sound->sample[5] );
			sound->sample[5] = NULL;
		}
		else if ( sound->channels == 4 )
		{
			for ( i = 0; i < sound->numsamples; i++ )
			{
				left = sound->sample[0][i] + sound->sample[2][i] * -0.87035573f + sound->sample[3][i] * 0.49242356f;
				right = sound->sample[1][i] + sound->sample[2][i] * -0.49242356f + sound->sample[3][i] * 0.87035573f;
				if ( left > 32767.0f )
					left = 32767.0f;
				else if ( left < -32768.0f )
					left = -32768.0f;
				if ( right > 32767.0f )
					right = 32767.0f;
				else if ( right < -32768.0f )
					right = -32768.0f;
				sound->sample[0][i] = (short)left;
				sound->sample[1][i] = (short)right;
			}
			Simex::Allocator::Free( sound->sample[2] );
			sound->sample[2] = NULL;
			Simex::Allocator::Free( sound->sample[3] );
			sound->sample[3] = NULL;
		}
		else if ( sound->channels == 2 )
		{
		}
		else if ( sound->channels == 1 )
		{
			sound->sample[1] = (short *)Simex::Allocator::Alloc( sound->numsamples * 2 );
			for ( i = 0; i < sound->numsamples; i++ )
			{
				left = sound->sample[0][i] * 0.707f;
				sound->sample[0][i] = (short)left;
				sound->sample[1][i] = sound->sample[0][i];
			}
		}
		else
			goto unsupported;
		sound->channels = 2;
	}
	else
	{
		sprintf( errbuf, "Remix target of type \"%s\" is unknown.\n", params->string );
		SIMEXI_setlasterr( errbuf );
		return -1;
	}
	return 0;

unsupported:
	sprintf( errbuf, "Remix from %i channels to %s is not supported.\n", sound->channels, params->string );
	SIMEXI_setlasterr( errbuf );
	return -1;
}

void SIMEXI_FilterRegisterRemix()
{
	static SIMEXPARAMABOUT sfpd[1];
	static const char *stringlist[] = { "mono", "stereo", "quad", "5.1", "prologic2", "" };
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_REMIX];

	about->name = "Remix";
	about->switchname = "remix";
	about->description = "Remix will either down-mix or up-mix or otherwise remix the source into the new target mix type. For example a 5.1 file could be mixed down to stereo, or even a stereo ProLogic II file. Note that ProLogic encoded files are not decoded when converted to quad or 5.1, they are treated as stereo.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Remix Target";
	sfpd[0].switchname = "target";
	sfpd[0].description = "Remix target can be one of 'mono', 'stereo', 'quad', '5.1', or 'prologic2'.";
	sfpd[0].type = SIMEX_PARAM_STRING;
	sfpd[0].stringlist = stringlist;
	simexfilter[SIMEX_FILTER_REMIX] = SIMEX_FilterRemix;
	simexfiltertypestrings[SIMEX_FILTER_REMIX] = "SIMEX_FILTER_REMIX";
}

int SIMEX_filtercopychan( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	int srcchan;
	int i;
	int size;
	int dstchan;

	srcchan = params[0].value;
	dstchan = params[1].value;
	if ( srcchan < 0 || srcchan >= sound->channels )
	{
		SIMEXI_setlasterr( "Source channel out of range." );
		return -1;
	}
	if ( dstchan < 0 || dstchan >= SIMEX_MAXCHANNELS )
	{
		SIMEXI_setlasterr( "Destination channel out of range." );
		return -1;
	}
	size = sound->numsamples * 2;
	if ( !sound->sample[dstchan] )
	{
		if ( dstchan >= sound->channels )
			sound->channels = (char)( dstchan + 1 );
		for ( i = 0; i < sound->channels; i++ )
		{
			if ( !sound->sample[i] )
			{
				sound->sample[i] = (short *)Simex::Allocator::Alloc( size );
				if ( !sound->sample[i] )
				{
					SIMEXI_setlasterr( "Couldn't allocate memory for channel." );
					return -1;
				}
				memset( sound->sample[i], 0, size );
			}
		}
	}
	memcpy( sound->sample[dstchan], sound->sample[srcchan], size );
	return 0;
}

void SIMEXI_filterregistercopychan()
{
	static SIMEXPARAMABOUT sfpd[2];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_COPYCHAN];

	about->name = "Copy Channel";
	about->switchname = "copychan";
	about->description = "Copy source channel sample data to destination channel.";
	about->paramcount = 2;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Source Channel";
	sfpd[0].switchname = "source";
	sfpd[0].description = "Source channel to copy (channels start at 0).";
	sfpd[0].min = 0;
	sfpd[0].max = 63;
	sfpd[0].type = SIMEX_PARAM_INT;
	sfpd[1].name = "Destination Channel";
	sfpd[1].switchname = "destination";
	sfpd[1].description = "Destination channel to copy to (channels start at 0).";
	sfpd[1].min = 0;
	sfpd[1].max = 63;
	sfpd[1].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_COPYCHAN] = SIMEX_filtercopychan;
	simexfiltertypestrings[SIMEX_FILTER_COPYCHAN] = "SIMEX_FILTER_COPYCHAN";
}

int SIMEX_filtercutchan( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	int srcchan;
	int i;
	int size;

	srcchan = params->value;
	if ( srcchan < 0 || srcchan >= sound->channels )
	{
		SIMEXI_setlasterr( "Source channel out of range." );
		return -1;
	}
	if ( sound->channels <= 1 )
	{
		SIMEXI_setlasterr( "Can't cut channel. Sample is mono." );
		return -1;
	}
	size = sound->numsamples * 2;
	for ( i = srcchan; i < sound->channels - 1; i++ )
		memcpy( sound->sample[i], sound->sample[i + 1], size );
	Simex::Allocator::Free( sound->sample[sound->channels - 1] );
	sound->sample[sound->channels - 1] = NULL;
	sound->channels--;
	return 0;
}

void SIMEXI_filterregistercutchan()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_CUTCHAN];

	about->name = "Cut Channel";
	about->switchname = "cutchan";
	about->description = "Cut source channel sample data out of sample.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Source Channel";
	sfpd[0].switchname = "source";
	sfpd[0].description = "Source channel to cut (channels start at 0).";
	sfpd[0].min = 0;
	sfpd[0].max = 63;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_CUTCHAN] = SIMEX_filtercutchan;
	simexfiltertypestrings[SIMEX_FILTER_CUTCHAN] = "SIMEX_FILTER_CUTCHAN";
}

int SIMEX_filterdistort( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	double sample;
	int i;
	int j;

	for ( i = 0; i < sound->channels; i++ )
	{
		for ( j = 0; j < sound->numsamples; j++ )
		{
			sample = sound->sample[i][j];
			if ( sample > 32767.0 - params->value )
				sample = 32767.0 - params->value;
			else if ( sample < -32768.0 + params->value )
				sample = -32768.0 + params->value;
			sound->sample[i][j] = (short)sample;
		}
	}
	return 0;
}

void SIMEXI_filterregisterdistort()
{
	static SIMEXPARAMABOUT sfpd[1];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_DISTORT];

	about->name = "Distortion";
	about->switchname = "distort";
	about->description = "Distorts the signal by clipping high amplitudes.";
	about->paramcount = 1;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Amount";
	sfpd[0].switchname = "amount";
	sfpd[0].description = "Specify amount of distortion (0 is least distortion).";
	sfpd[0].min = 0;
	sfpd[0].max = 32767;
	sfpd[0].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_DISTORT] = SIMEX_filterdistort;
	simexfiltertypestrings[SIMEX_FILTER_DISTORT] = "SIMEX_FILTER_DISTORT";
}

int SIMEX_filterreverb( SSOUND *sound, SIMEXFILTERPARAM *params )
{
	SIMEX_filterreverbsound( sound, params[0].value, params[1].value );
	return 0;
}

void SIMEXI_filterregisterreverb()
{
	static SIMEXPARAMABOUT sfpd[2];
	SIMEXFILTERABOUT *about = &simexfilterabout[SIMEX_FILTER_REVERB];

	about->name = "Reverb";
	about->switchname = "reverb";
	about->description = "Apply given reverb type to sample.";
	about->paramcount = 2;
	about->Unknown010 = 0;
	about->Unknown011 = 1;
	about->params = sfpd;
	sfpd[0].name = "Preset";
	sfpd[0].switchname = "preset";
	sfpd[0].description = "Specify reverb preset.";
	sfpd[0].min = 0;
	sfpd[0].max = 0;
	sfpd[0].type = SIMEX_PARAM_INT;
	sfpd[1].name = "Level";
	sfpd[1].switchname = "level";
	sfpd[1].description = "Specify reverb level.";
	sfpd[1].min = 0;
	sfpd[1].max = 127;
	sfpd[1].type = SIMEX_PARAM_INT;
	simexfilter[SIMEX_FILTER_REVERB] = SIMEX_filterreverb;
	simexfiltertypestrings[SIMEX_FILTER_REVERB] = "SIMEX_FILTER_REVERB";
}

void SIMEXI_registerfilters()
{
	SIMEXI_filterregisterloopstart();
	SIMEXI_filterregisterloopend();
	SIMEXI_filterregisterifnoloopstart();
	SIMEXI_filterregisterifnoloopend();
	SIMEXI_filterregistermarktouser();
	SIMEXI_filterregisterseekable();
	SIMEXI_FilterRegisterNoChannelReordering();
	SIMEXI_filterregisteralignloop();
	SIMEXI_filterregisterpadloop();
	SIMEXI_filterregistercbr();
	SIMEXI_filterregistervbr();
	SIMEXI_filterregistergigasampleperiod();
	SIMEXI_filterRegisterIrfSamplesPerFFTBlock();
	SIMEXI_filterRegisterIrfPercentFreqCut();
	SIMEXI_filterregisterplayloc();
	SIMEXI_filterregisterpriority();
	SIMEXI_filterregisterembeduserdata();
	SIMEXI_filterregisterremoveuserdata_by_id();
	SIMEXI_filterregisterremoveuserdata_by_value();
	SIMEXI_filterregisterremoveuserdata_all();
	SIMEXI_filterregisterembedtimestretch();
	SIMEXI_filterregisterresample();
	SIMEXI_filterregisterdownsampletofit();
	SIMEXI_filterregisterscaleamplitude();
	SIMEXI_filterregisterfadein();
	SIMEXI_filterregisterfadeout();
	SIMEXI_filterregistercrop();
	SIMEXI_FilterRegisterRemix();
	SIMEXI_filterregistercopychan();
	SIMEXI_filterregistercutchan();
	SIMEXI_filterregisterdistort();
	SIMEXI_filterregisterreverb();
	SIMEXI_filterregisterresampfilter();
}

SIMEXFILTERABOUT *SIMEX_filterabout( int filter )
{
	if ( !simexfiltersregistered )
	{
		SIMEXI_registerfilters();
		simexfiltersregistered = 1;
	}
	if ( filter < 0 || filter >= SIMEX_NUMFILTERS )
	{
		SIMEXI_setlasterr( "Filter type is out of range." );
		return NULL;
	}
	if ( simexfilterabout[filter].name )
		return &simexfilterabout[filter];
	return NULL;
}

int SIMEX_filterssound( SSOUND *sound, int filter, SIMEXFILTERPARAM *params )
{
	if ( !simexfiltersregistered )
	{
		SIMEXI_registerfilters();
		simexfiltersregistered = 1;
	}
	if ( simexfilter[filter] )
		return simexfilter[filter]( sound, params );
	SIMEXI_setlasterr( "Filter type is not implemented." );
	return -1;
}
