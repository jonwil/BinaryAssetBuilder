#pragma once

struct lame_global_struct;
typedef struct lame_global_struct lame_global_flags;

namespace GplLame
{
	class MP3toEA;
}

namespace rw
{
namespace audio
{
namespace core
{

class System;
class EaLayer32Block;
enum BlockOffsetMode;

class EaLayer32BlockBuilder
{
public:

	enum StartupMode
	{
		MODE_USEPCM   = 0,
		MODE_CPUSPIKE = 1,
		MODE_MAX,
	};

	void Init(int numChannels, int sampleRate, float quality, StartupMode startupMode, int crossFadeSamples, System* pSystem);
	void Release();
	void Reset();
	void Feed(float* pSampleData0, float* pSampleData1, int numSamples);
	void Flush();
	bool IsBlockAvailable();
	bool HasFailed() const { return failed; }
	void GetNextBlockInfo(int* pNumSamples, int* pNumBytes);
	void WriteNextBlock(void* pDst);

private:
	void ResizeMp3Buffer(int samples);
	void SetSentinel();
	bool CheckSentinel();
	int CopyLatency(float* pSampleData0, float* pSampleData1, int numSamples);
	void CopyCrossfade(float* pSrc0, float* pSrc1, int numSamples);
	void FeedLame(float* pSrc0, float* pSrc1, int numSamples);
	void FinishLame();
	void ApplyCrossFade(float* pDecodedData);
	void DecodeCrossfade();
	bool GetMp3FrameSize(unsigned int offset, int* pBytes, int* pSamples);
	void ConvertGranules();
	void GetNextGranule(unsigned char** ppGranule, int* pSize);
	int GetNextGranuleSize();
	void GetNextBlockSampleInfo(int* pNumSamples, int* pNumPcmSamples, int* pOffsetSamples, BlockOffsetMode* pOffsetMode);

	System* system;
	lame_global_flags* lameenc;
	GplLame::MP3toEA* converter;
	float* pcmbuffer;
	unsigned char *mp3buffer;
	float lastsample0;
	float lastsample1;
	float vbrquality;
	StartupMode startupmode;
	int numconvertedgranules;
	int nextconvertedgranule;
	int pcmbuffersize;
	int pcmused;
	int latencytotal;
	int latencycollected;
	int crossfadeinit;
	int crossfadetotal;
	int crossfadecollected;
	int blockswritten;
	unsigned int mp3buffersize;
	unsigned int mp3bufferstart;
	unsigned int mp3bufferend;
	int mp3version;
	int numchannels;
	int samplerate;
	int residualsamples;
	bool iscrossfadeready;
	bool isflushed;
	bool failed;
};

}
}
}
