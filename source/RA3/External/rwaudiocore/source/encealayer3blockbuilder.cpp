#include "rw/audio/core/encealayer3blockbuilder.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoderextended.h"
#include "rw/audio/core/decoders/decealayer32.h"

#include "lame.h"
#include "lame_global_flags.h"
#include "rw/audio/core/gpllamecmn.h"
#include "rw/audio/core/mp3toea.h"
#include "rw/audio/core/layer3shared.h"
#include "endian.h"
#include "decoders/ealayer31/ealayer32block.h"
#include <string.h>

namespace rw
{
namespace audio
{
namespace core
{

void EaLayer32BlockBuilder::Init(int numChannels, int sampleRate, float quality, StartupMode startupMode, int crossFadeSamples, System* pSystem)
{
	system = pSystem;
	numchannels = numChannels;
	samplerate = sampleRate;
	vbrquality = quality;
	startupmode = startupMode;
	crossfadeinit = crossFadeSamples;
	lameenc = 0;
	mp3buffer = 0;
	mp3buffersize = 0;
	converter = 0;
	pcmbuffersize = crossfadeinit;

	if (startupmode == MODE_USEPCM)
	{
		pcmbuffersize += GplLame::LAYER3_LATENCY_SAMPLES;
	}

	pcmbuffer = static_cast<float*>(system->Alloc(pcmbuffersize * numchannels * sizeof(float), 0, 16));
	converter = static_cast<GplLame::MP3toEA*>(system->Alloc(sizeof(GplLame::MP3toEA), 0, 16));
	Reset();
}


void EaLayer32BlockBuilder::Reset()
{
	residualsamples = 0;
	lastsample0 = 0;
	lastsample1 = 0;
	mp3bufferstart = 0;
	mp3bufferend = 0;

	if (startupmode == MODE_USEPCM)
	{
		latencytotal = GplLame::LAYER3_LATENCY_SAMPLES;
	}
	else
	{
		latencytotal = 0;
	}

	latencycollected = 0;
	pcmused = 0;

	crossfadetotal = crossfadeinit;
	crossfadecollected = 0;
	iscrossfadeready = false;
	isflushed = false;

	if (lameenc)
	{
		lame_close(lameenc);
	}

	lameenc = lame_init();
	failed = !lameenc || !converter || (pcmbuffersize && !pcmbuffer);
	if (failed)
		return;
	converter->reset();
	numconvertedgranules = 0;
	nextconvertedgranule = 0;
	blockswritten = 0;
	lameenc->VBR_q = static_cast<int>(9 * (1 - vbrquality));
	lameenc->VBR = vbr_mtrh;
	lameenc->in_samplerate  = samplerate;
	lameenc->out_samplerate = samplerate;
	lameenc->quality = 2;
	lameenc->bWriteVbrTag = 0;
	lameenc->lowpassfreq = 0;
	lameenc->num_channels = numchannels;

	if (lameenc->num_channels == 2)
	{
		lameenc->mode = JOINT_STEREO;
	}
	else
	{
		lameenc->mode = MONO;
	}

	if (lame_init_params(lameenc) < 0)
	{
		failed = true;
		return;
	}
	mp3version = lameenc->version;
}


void EaLayer32BlockBuilder::Release()
{
	if (lameenc)
	{
		lame_close(lameenc);
	}

	if (pcmbuffer)
	{
		system->Free(pcmbuffer);
	}

	if (mp3buffer)
	{
		system->Free(mp3buffer);
	}

	if (converter)
	{
		system->Free(converter);

	}
}

void EaLayer32BlockBuilder::ResizeMp3Buffer(int samples)
{
	unsigned int neededSpace = static_cast<unsigned int>(1.25f * samples + 7200);
	unsigned int usableSpace = mp3buffersize - mp3bufferend;
	unsigned int bufferedBytes = mp3bufferend - mp3bufferstart;
	unsigned int availableSpace = mp3buffersize - bufferedBytes;

	if (availableSpace < neededSpace)
	{
		unsigned int newSize = mp3buffersize + 4096 + AlignUp(neededSpace, 4096);
		unsigned char* pOldBuffer = mp3buffer;
		mp3buffer = static_cast<unsigned char*>(system->Alloc(newSize, 0, 16));
		if (!mp3buffer)
		{
			mp3buffer = pOldBuffer;
			failed = true;
			return;
		}
		mp3buffersize = newSize;

		if (pOldBuffer != 0)
		{
			memcpy(mp3buffer, &pOldBuffer[mp3bufferstart], bufferedBytes);
			mp3bufferend = bufferedBytes;
			mp3bufferstart = 0;
			system->Free(pOldBuffer);
		}
	}
	else if (usableSpace < neededSpace)
	{
		memmove(mp3buffer, &mp3buffer[mp3bufferstart], bufferedBytes);
		mp3bufferend = bufferedBytes;
		mp3bufferstart = 0;
	}
}

int EaLayer32BlockBuilder::CopyLatency(float* pSrc0, float* pSrc1, int numSamples)
{
	int latencyCopied = 0;

	if (0 < numSamples && startupmode == MODE_USEPCM && latencycollected < latencytotal)
	{
		latencyCopied = GplLame::Min(numSamples, latencytotal - latencycollected);
		float* pDst = &pcmbuffer[latencycollected];
		memcpy(pDst, pSrc0, latencyCopied * sizeof(float));

		if (numchannels == 2)
		{
			pDst = &pcmbuffer[pcmbuffersize + latencycollected];
			memcpy(pDst, pSrc1, latencyCopied * sizeof(float));
		}

		latencycollected += latencyCopied;
	}

	return latencyCopied;
}

void EaLayer32BlockBuilder::CopyCrossfade(float* pSrc0, float* pSrc1, int numSamples)
{
	if (0 < numSamples && crossfadecollected < crossfadetotal)
	{
		int crossFadeNeeded = crossfadetotal - crossfadecollected;
		int crossFadeCopy = GplLame::Min(numSamples, crossFadeNeeded);
		float* pDst = &pcmbuffer[latencycollected + crossfadecollected];
		memcpy(pDst, pSrc0, crossFadeCopy * sizeof(float));

		if (numchannels == 2)
		{
			pDst = &pcmbuffer[pcmbuffersize + latencycollected + crossfadecollected];
			memcpy(pDst, pSrc1, crossFadeCopy * sizeof(float));
		}

		crossfadecollected += crossFadeCopy;
	}
}

void EaLayer32BlockBuilder::FeedLame(float* pSrc0, float* pSrc1, int numSamples)
{
	if (!failed && 0 < numSamples)
	{
		ResizeMp3Buffer(numSamples);
		if (failed)
			return;
		int maxBytes = static_cast<int>(mp3buffersize - mp3bufferend);
		int bytesWritten = lame_encode_buffer_float(lameenc, pSrc0, pSrc1, numSamples, &mp3buffer[mp3bufferend], maxBytes);
		if (bytesWritten < 0)
		{
			failed = true;
			return;
		}
		mp3bufferend += bytesWritten;
		lastsample0 = pSrc0[numSamples - 1];

		if (numchannels == 2)
		{
			lastsample1 = pSrc1[numSamples - 1];
		}
	}
}

void EaLayer32BlockBuilder::FinishLame()
{
	if (failed)
		return;
	ResizeMp3Buffer(0);
	if (failed)
		return;
	int maxBytes = static_cast<int>(mp3buffersize - mp3bufferend);
	int bytesWritten = lame_encode_finish(lameenc, &mp3buffer[mp3bufferend], maxBytes);
	lameenc = 0;
	if (bytesWritten < 0)
	{
		failed = true;
		return;
	}
	mp3bufferend += bytesWritten;
}

void EaLayer32BlockBuilder::Feed(float* pSampleData0, float* pSampleData1, int numSamples)
{
	if (failed || numSamples <= 0)
		return;
	residualsamples += numSamples;
	int latencyRemoved = CopyLatency(pSampleData0, pSampleData1, numSamples);
	int encodeSamples = numSamples - latencyRemoved;

	if (encodeSamples <= 0)
	{
		return;
	}

	float* pSrc0 = &pSampleData0[latencyRemoved];
	float* pSrc1 = numchannels == 2 ? &pSampleData1[latencyRemoved] : pSrc0;
	CopyCrossfade(pSrc0, pSrc1, encodeSamples);
	FeedLame(pSrc0, pSrc1, encodeSamples);

	if (iscrossfadeready == false && crossfadecollected == crossfadetotal)
	{
		DecodeCrossfade();
	}
}

void EaLayer32BlockBuilder::Flush()
{
	latencytotal = latencycollected;
	crossfadetotal = crossfadecollected;

	if (0 < crossfadecollected)
	{
		const int samplesPerFeed = GplLame::LAYER3_GRANULE_SAMPLES / 4;
		float tempBuffer[samplesPerFeed * 2];
		float* pTemp0 = &tempBuffer[0];
		float* pTemp1 = &tempBuffer[samplesPerFeed];

		for (int i = 0; i < samplesPerFeed; i++)
		{
			pTemp0[i] = lastsample0;
		}

		if (numchannels == 2)
		{
			for (int i = 0; i < samplesPerFeed; i++)
			{
				pTemp1[i] = lastsample1;
			}
		}

		for (int samplesFed = 0; samplesFed < 2 * GplLame::LAYER3_GRANULE_SAMPLES; samplesFed += samplesPerFeed)
		{
			FeedLame(pTemp0, pTemp1, samplesPerFeed);
		}

		FinishLame();
	}

	isflushed = true;

	if (iscrossfadeready == false)
	{
		DecodeCrossfade();
	}
}

void EaLayer32BlockBuilder::DecodeCrossfade()
{
	if (failed || iscrossfadeready || latencycollected < latencytotal || crossfadecollected < crossfadetotal)
	{
		return; 
	}

	if (crossfadetotal == 0)
	{
		iscrossfadeready = true;
		return;
	}

	int samplesNeeded = crossfadetotal + GplLame::LAYER3_LATENCY_SAMPLES;
	int granulesNeeded = (samplesNeeded + GplLame::LAYER3_GRANULE_SAMPLES - 1) / GplLame::LAYER3_GRANULE_SAMPLES;
	samplesNeeded = granulesNeeded * GplLame::LAYER3_GRANULE_SAMPLES;
	unsigned int index = mp3bufferstart;
	int samplesAvailable = 0;

	while (index + GplLame::LAYER3_HEADER_BYTES - 1 < mp3bufferend)
	{
		unsigned int packedHeader;
		ENDIAN::FromBig(packedHeader, *reinterpret_cast<int*>(&mp3buffer[index]));
		GplLame::MPEGAUDIOHDR parsedHeader;
		parsedHeader.version = static_cast<unsigned char>(mp3version);
		if (!GplLame::ParseMP3header(packedHeader, &parsedHeader))
		{
			failed = true;
			return;
		}
		index += parsedHeader.framebytes;

		if (index <= mp3bufferend)
		{
			samplesAvailable += parsedHeader.numframes;
		}
	}

	if (samplesNeeded <= samplesAvailable)
	{
		unsigned char* pTempBlockBuffer = static_cast<unsigned char*>(system->Alloc(static_cast<unsigned int>(granulesNeeded * EaLayer32Block::MAX_BLOCK_SIZE_BYTES), 0, 16));
		GplLame::MP3toEA* pTempConverter = static_cast<GplLame::MP3toEA*>(system->Alloc(sizeof(GplLame::MP3toEA), 0, 16));
		if (!pTempBlockBuffer || !pTempConverter)
		{
			if (pTempBlockBuffer)
				system->Free(pTempBlockBuffer);
			if (pTempConverter)
				system->Free(pTempConverter);
			failed = true;
			return;
		}
		pTempConverter->reset();
		unsigned int mp3BufferPos = mp3bufferstart;
		int blockBufferPos = 0;
		int numConvertedGranules = 0;
		int nextConvertedGranule = 0;
		int latencyRemaining = GplLame::LAYER3_LATENCY_SAMPLES;

		for (int i = 0; i < granulesNeeded; i++)
		{
			if (nextConvertedGranule == numConvertedGranules)
			{
				int bytesConsumed = pTempConverter->parse(&mp3buffer[mp3BufferPos]);
				if (bytesConsumed <= 0)
				{
					system->Free(pTempBlockBuffer);
					system->Free(pTempConverter);
					failed = true;
					return;
				}
				mp3BufferPos += bytesConsumed;
				numConvertedGranules = pTempConverter->getgranulecount();
				nextConvertedGranule = 0;
			}

			unsigned char* pGranuleData;
			int granuleSize;
			pTempConverter->getgranule(nextConvertedGranule, pGranuleData, granuleSize);
			nextConvertedGranule++;
			int offsetSamples = GplLame::Min(latencyRemaining, EaLayer32Block::MAX_BLOCK_SIZE_SAMPLES);
			latencyRemaining -= offsetSamples;
			BlockOffsetMode offsetMode = BLOCKOFFSETMODE_IGNORE;
			blockBufferPos += EaLayer32Block::Write(&pTempBlockBuffer[blockBufferPos], pGranuleData, granuleSize, 0, 0, 0, numchannels, offsetMode, offsetSamples, system);
		}

		system->Free(pTempConverter);
		pTempConverter = 0;
		system->Lock();
		DecoderRegistry *pDecoderRegistry = system->GetDecoderRegistry();
		DecoderRegistry::DecoderHandle decoderHandle = pDecoderRegistry->GetDecoderHandle(EaLayer32SpikeDec::GUID);
		DecoderExtended* pDecoder = pDecoderRegistry->DecoderExtendedFactory(decoderHandle, static_cast<unsigned int>(numchannels), 1, system);
		system->Unlock();
		float* pTempDecodeBuffer = static_cast<float*>(system->Alloc(crossfadecollected * numchannels * sizeof(float), 0, 16));
		if (!pDecoder || !pTempDecodeBuffer)
		{
			if (pDecoder)
				pDecoder->Release();
			if (pTempDecodeBuffer)
				system->Free(pTempDecodeBuffer);
			system->Free(pTempBlockBuffer);
			failed = true;
			return;
		}
		pDecoder->Feed(pTempBlockBuffer, crossfadecollected, Decoder::FEEDTYPE_NEW);
		pDecoder->Decode(pTempDecodeBuffer, crossfadecollected);
		pDecoder->Release();
		pDecoder = 0;
		system->Free(pTempBlockBuffer);
		ApplyCrossFade(pTempDecodeBuffer);
		system->Free(pTempDecodeBuffer);
		iscrossfadeready = true;
	}
}

void EaLayer32BlockBuilder::ApplyCrossFade(float* pDecodedData)
{
	static const float scaleFactor = 32768.0f;

	for (int i = 0; i < crossfadecollected * numchannels; i++)
	{
		pDecodedData[i] *= scaleFactor;
	}

	float fadeRate = 1.0f / crossfadecollected;
	float fadeIn  = 0.0f;
	float fadeOut = 1.0f;

	if (numchannels == 2)
	{
		float* pSrc0 = &pDecodedData[0];
		float* pSrc1 = &pDecodedData[1];
		float* pDst0 = &pcmbuffer[latencycollected];
		float* pDst1 = &pcmbuffer[pcmbuffersize + latencycollected];

		for (int i = 0; i < crossfadecollected; i++)
		{
			*pDst0 = *pDst0 * fadeOut + *pSrc0 * fadeIn;
			*pDst1 = *pDst1 * fadeOut + *pSrc1 * fadeIn;
			fadeIn  += fadeRate;
			fadeOut -= fadeRate;
			pDst0++;
			pDst1++;
			pSrc0 += 2;
			pSrc1 += 2;
		}
	}
	else
	{
		float* pSrc = &pDecodedData[0];
		float* pDst = &pcmbuffer[latencycollected];

		for (int i = 0; i < crossfadecollected; i++)
		{
			*pDst = *pDst * fadeOut + *pSrc * fadeIn;
			fadeIn  += fadeRate;
			fadeOut -= fadeRate;
			pDst++;
			pSrc++;
		}
	}

	static const float maxValue = scaleFactor - 1;
	static const float minValue = -scaleFactor;
	for (int channel = 0; channel < numchannels; channel++)
	{
		float* pValues = &pcmbuffer[channel * pcmbuffersize + latencycollected];
		for (int i = 0; i < crossfadecollected; i++)
		{
			if (pValues[i] < minValue)
				pValues[i] = minValue;
			else if (maxValue < pValues[i])
				pValues[i] = maxValue;
		}
	}
}

bool EaLayer32BlockBuilder::GetMp3FrameSize(unsigned int offset, int* pFrameSize, int* pSamples)
{
	if (pFrameSize)
		*pFrameSize = 0;
	if (pSamples)
		*pSamples = 0;
	if (!mp3buffer || offset > mp3bufferend || mp3bufferend - offset < GplLame::LAYER3_HEADER_BYTES)
		return false;

	unsigned int packedHeader;
	ENDIAN::FromBig(packedHeader, *reinterpret_cast<int*>(&mp3buffer[offset]));
	GplLame::MPEGAUDIOHDR parsedHeader;
	parsedHeader.version = static_cast<unsigned char>(mp3version);
	if (!GplLame::ParseMP3header(packedHeader, &parsedHeader))
	{
		failed = true;
		return false;
	}
	if (pFrameSize)
		*pFrameSize = parsedHeader.framebytes;
	if (pSamples)
		*pSamples = parsedHeader.numframes;
	return parsedHeader.framebytes <= mp3bufferend - offset;
}

bool EaLayer32BlockBuilder::IsBlockAvailable()
{
	if (failed || residualsamples <= 0)
	{
		return false;
	}

	if (isflushed)
	{
		return true;
	}

	if (latencycollected < latencytotal)
	{
		return false;
	}

	if (iscrossfadeready == false)
	{
		return false;
	}

	int granulesNeeded = 1;

	if (startupmode == MODE_CPUSPIKE && blockswritten == 0)
	{
		granulesNeeded = 2;
	}

	int granulesAvailable = numconvertedgranules - nextconvertedgranule;

	unsigned int frameOffset = mp3bufferstart;
	int bytes;
	int samples;
	while (granulesAvailable < granulesNeeded && GetMp3FrameSize(frameOffset, &bytes, &samples))
	{
		granulesAvailable += samples / GplLame::LAYER3_GRANULE_SAMPLES;
		frameOffset += bytes;
	}

	return granulesNeeded <= granulesAvailable;
}

void EaLayer32BlockBuilder::ConvertGranules()
{
	int bytesConsumed = converter->parse(&mp3buffer[mp3bufferstart]);
	if (bytesConsumed <= 0)
	{
		failed = true;
		return;
	}
	numconvertedgranules = converter->getgranulecount();
	nextconvertedgranule = 0;
	mp3bufferstart += bytesConsumed;

	if (mp3bufferstart == mp3bufferend)
	{
		mp3bufferstart = 0;
		mp3bufferend = 0;
	}
}

void EaLayer32BlockBuilder::GetNextGranule(unsigned char** ppGranule, int* pSize)
{
	*ppGranule = 0;
	*pSize = 0;

	if (nextconvertedgranule == numconvertedgranules && GetMp3FrameSize(mp3bufferstart, 0, 0))
	{
		ConvertGranules();
	}

	if (nextconvertedgranule < numconvertedgranules)
	{
		converter->getgranule(nextconvertedgranule, *ppGranule, *pSize);
		nextconvertedgranule++;
	}
}

int EaLayer32BlockBuilder::GetNextGranuleSize()
{
	if (nextconvertedgranule == numconvertedgranules && GetMp3FrameSize(mp3bufferstart, 0, 0))
	{
		ConvertGranules();
	}

	int size = 0;

	if (nextconvertedgranule < numconvertedgranules)
	{
		size = converter->getgranulesize(nextconvertedgranule);
	}

	return size;
}

void EaLayer32BlockBuilder::GetNextBlockSampleInfo(int* pNumSamples, int* pNumPcmSamples, int* pOffsetSamples, BlockOffsetMode* pBlockOffsetMode)
{
	int pcmAvailable = latencycollected + crossfadecollected - pcmused;
	int pcmSamples = GplLame::Min(pcmAvailable, EaLayer32Block::MAX_BLOCK_SIZE_SAMPLES);
	int numSamples = GplLame::Min(residualsamples, EaLayer32Block::MAX_BLOCK_SIZE_SAMPLES);
	BlockOffsetMode  offsetMode = BLOCKOFFSETMODE_IGNORE;
	int offsetSamples = 0;

	if (startupmode == MODE_CPUSPIKE)
	{
		if (blockswritten == 0)
		{
			numSamples = 0;
			pcmSamples = 0;
			offsetSamples = EaLayer32Block::MAX_BLOCK_SIZE_SAMPLES;
		}
		else if (blockswritten == 1)
		{
			static const int maxSamples = 47;
			numSamples = GplLame::Min(numSamples, maxSamples);
			pcmSamples = GplLame::Min(pcmSamples, maxSamples);
			offsetSamples = EaLayer32Block::MAX_BLOCK_SIZE_SAMPLES - pcmSamples;
		}
	}

	*pNumSamples = numSamples;
	*pNumPcmSamples = pcmSamples;
	*pOffsetSamples = offsetSamples;
	*pBlockOffsetMode = offsetMode;
}

void EaLayer32BlockBuilder::GetNextBlockInfo(int* pNumSamples, int* pNumBytes)
{
	int pcmSamples;
	int offsetSamples;
	BlockOffsetMode offsetMode;
	GetNextBlockSampleInfo(pNumSamples, &pcmSamples, &offsetSamples, &offsetMode);
	int granuleSize = GetNextGranuleSize();
	*pNumBytes = EaLayer32Block::CalcSize(granuleSize, pcmSamples, numchannels, offsetSamples);
}

void EaLayer32BlockBuilder::WriteNextBlock(void* pDst)
{
	int numSamples;
	int pcmSamples;
	int offsetSamples;
	BlockOffsetMode offsetMode;
	GetNextBlockSampleInfo(&numSamples, &pcmSamples, &offsetSamples, &offsetMode);
	unsigned char* pGranule;
	int granuleSize;
	GetNextGranule(&pGranule, &granuleSize);
	float* pPcmData0 = 0;
	float* pPcmData1 = 0;

	if (0 < pcmSamples)
	{
		int index = pcmused;
		pPcmData0 = &pcmbuffer[index];
		if (numchannels == 2)
		{
			pPcmData1 = &pcmbuffer[pcmbuffersize + pcmused];
		}
	}

	pcmused += pcmSamples;
	blockswritten++;
	residualsamples -= numSamples;
	EaLayer32Block::Write(pDst, pGranule, granuleSize, pPcmData0, pPcmData1, pcmSamples, numchannels, offsetMode, offsetSamples, system);
}

}
}
}
