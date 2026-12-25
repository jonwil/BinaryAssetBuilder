#pragma once

namespace GplLame
{

static const int LAYER3_HEADER_BYTES	= 4;
static const int LAYER3_GRANULE_SAMPLES = 576;
static const int LAYER3_LATENCY_SAMPLES = 1105;

struct MPEGAUDIOHDR
{
	unsigned int bitrate;
	unsigned short samplerate;
	unsigned short numframes;
	unsigned short framebytes;
	unsigned short padshort;
	unsigned char version;
	unsigned char layer;
	unsigned char channels;
	unsigned char mode;
	unsigned char modeext;
	unsigned char crc;
	unsigned char padded;
	unsigned char samplerateindex;
	unsigned char bitrateindex;
	char padchar[3];
};

int ParseMP3header(unsigned int hdr, MPEGAUDIOHDR *pmah);

}
