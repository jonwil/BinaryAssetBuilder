#include <string.h>
#include "rw/audio/core/system.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoders/decealayer32.h"
#include "rw/audio/core/encealayer32.h"
#include "endian.h"
#include "decoders/ealayer31/ealayer32block.h"
#include "rw/audio/core/gpllamecmn.h"
#include "rw/audio/core/layer3shared.h"
#include "rw/audio/core/encealayer3blockbuilder.h"
#include "lame.h"
#include "lame_global_flags.h"
#include "rw/audio/core/mp3toea.h"

namespace rw
{
namespace audio
{
namespace core
{

EncoderDesc EaLayer32PcmEnc::encoderdesc = {'L32P', CreateInstance, 0, 576 * 3, 0, true};

EncoderDesc EaLayer32SpikeEnc::encoderdesc = {'L32S', CreateInstance, 0, 576 * 3, 0, true};

EncoderDesc* EaLayer32PcmEnc::GetEncoderDesc()
{
	System *pSndSystem = System::GetInstance();
	DecoderRegistry *pDecoderRegistry = pSndSystem->GetDecoderRegistry();
	pDecoderRegistry->RegisterDecoder(EaLayer32SpikeDec::GetDecoderDesc());
	return &encoderdesc;
}

EncoderDesc* EaLayer32SpikeEnc::GetEncoderDesc()
{
	System *pSndSystem = System::GetInstance();
	DecoderRegistry *pDecoderRegistry = pSndSystem->GetDecoderRegistry();
	pDecoderRegistry->RegisterDecoder(EaLayer32SpikeDec::GetDecoderDesc());
	return &encoderdesc;
}

Encoder* EaLayer32PcmEnc::CreateInstance(int numChannels, int sampleRate, System* pSystem)
{
	char startupType = static_cast<char>(EaLayer32BlockBuilder::MODE_USEPCM);
	return EaLayer32Enc::CreateInstance(numChannels, sampleRate, startupType, pSystem);
}

Encoder* EaLayer32SpikeEnc::CreateInstance(int numChannels, int sampleRate, System* pSystem)
{
	char startupType = static_cast<char>(EaLayer32BlockBuilder::MODE_CPUSPIKE);
	return EaLayer32Enc::CreateInstance(numChannels, sampleRate, startupType, pSystem);
}

Encoder* EaLayer32Enc::CreateInstance(int numChannels, int sampleRate, char startupType, System* pSystem)
{
	if (numChannels <= 0 || sampleRate <= 0)
		return 0;
	GplLame::DisplayVersion();
	EaLayer32Enc* pThis;
	pSystem->New(&pThis, 0, 16);

	if (!pThis)
	{
		goto abort;
	}

	pThis->numchannelpairs = (numChannels + 1) / 2;
	pThis->mAverageDataRate = static_cast<float>(EALAYER3_AVERAGEDATARATE * numChannels);
	pThis->mVbrQuality = 0.0f;
	pThis->mCbrRate = 4000;
	pThis->isbuilderinitdone = false;
	pThis->startuptype = startupType;
	pThis->blockbuilder = 0;
	pThis->tempsamplebuffer = 0;
	pThis->blockbuilder = static_cast<EaLayer32BlockBuilder*>(pSystem->Alloc(pThis->numchannelpairs * sizeof(EaLayer32BlockBuilder), 0, 16));

	if (!pThis->blockbuilder)
	{
		goto abort;
	}

	pThis->tempsamplebuffer = static_cast<float*>(pSystem->Alloc(2 * TEMP_BUFFER_SIZE_SAMPLES * sizeof(float), 0, 16));

	if (!pThis->tempsamplebuffer)
	{
		goto abort;
	}

	return static_cast<Encoder*>(pThis);

abort:
	if (pThis && pThis->blockbuilder)
	{
		pSystem->Free(pThis->blockbuilder);
	}

	if (pThis && pThis->tempsamplebuffer)
	{
		pSystem->Free(pThis->tempsamplebuffer);
	}

	if (pThis)
	{
		pSystem->Delete(pThis);
	}

	return 0;
}

void EaLayer32Enc::InitBuilders()
{
	isbuilderinitdone = true;
	EaLayer32BlockBuilder::StartupMode startUpMode = static_cast<EaLayer32BlockBuilder::StartupMode>(startuptype);
	int totalChannels = GetChannels();
	int channelsDone = 0;

	for (int i = 0; i < numchannelpairs; i++)
	{
		int numChannels = GplLame::Min(totalChannels - channelsDone, 2);
		blockbuilder[i].Init(numChannels, GetSampleRate(), mVbrQuality, startUpMode, EALAYER32_CROSSFADE_SAMPLES, GetSystem());
		channelsDone += numChannels;
	}
}

void EaLayer32Enc::Reset()
{
	if (!isbuilderinitdone)
	{
		InitBuilders();
	}

	for (int i = 0; i < numchannelpairs; i++)
	{
		blockbuilder[i].Reset();
	}
}

void EaLayer32Enc::Release()
{
	if (isbuilderinitdone)
	{
		isbuilderinitdone = false;

		for (int i = 0; i < numchannelpairs; i++)
		{
			blockbuilder[i].Release();
		}
	}

	if (blockbuilder)
	{
		GetSystem()->Free(blockbuilder);
	}

	if (tempsamplebuffer)
	{
		GetSystem()->Free(tempsamplebuffer);
	}

	GetSystem()->Delete(this);
}

inline float EaLayer32Enc::ScaleSample(const float&  value)
{
	static const float scaleFactor = 32768.0f;
	static const float maxValue = scaleFactor - 1;
	static const float minValue = -scaleFactor;
	float scaledValue = value * scaleFactor;

	if (maxValue < scaledValue)
	{
		return maxValue;
	}
	else if (scaledValue < minValue)
	{
		return minValue;
	}

	return scaledValue;
}

inline void EaLayer32Enc::SampleCopyDeinterleaveScaleClip(float* pDst, int dstSize, int numChannels, float* pSrc, int numSamples, int stride)
{
	for (int sample = 0; sample < numSamples; sample++)
	{
		for (int channel = 0; channel < numChannels; channel++)
		{
			pDst[channel * dstSize + sample] = ScaleSample(pSrc[sample * stride + channel]);
		}
	}
}

void EaLayer32Enc::FeedBlockBuilders(float* pSampleData, int numSamples)
{
	if (!isbuilderinitdone)
	{
		InitBuilders();
	}

	int samplesFed = 0;

	while (samplesFed < numSamples)
	{
		int samplesRemaining = numSamples - samplesFed;
		int currentSamples = GplLame::Min(samplesRemaining, TEMP_BUFFER_SIZE_SAMPLES);
		int totalChannels = GetChannels();
		int channelsDone = 0;

		for (int i = 0; i < numchannelpairs; i++)
		{
			int numChannels = GplLame::Min(totalChannels - channelsDone, 2);
			float* pSrc = &pSampleData[samplesFed * totalChannels + channelsDone];
			SampleCopyDeinterleaveScaleClip(tempsamplebuffer, TEMP_BUFFER_SIZE_SAMPLES, numChannels, pSrc, currentSamples, totalChannels);
			float* pSrc0 = &tempsamplebuffer[0];
			float* pSrc1 = 0;

			if (numChannels == 2)
			{
				pSrc1 = &tempsamplebuffer[TEMP_BUFFER_SIZE_SAMPLES];
			}

			blockbuilder[i].Feed(pSrc0, pSrc1, currentSamples);
			channelsDone += numChannels;
		}

		samplesFed += currentSamples;
	}
}

void EaLayer32Enc::FlushBlockBuilders()
{
	for (int i = 0; i < numchannelpairs; i++)
	{
		blockbuilder[i].Flush();
	}
}

bool EaLayer32Enc::IsBlockSetReady()
{
	bool result = true;

	for (int i = 0; i < numchannelpairs; i++)
	{
		result &= blockbuilder[i].IsBlockAvailable();
	}

	return result;
}

void EaLayer32Enc::WriteBlockSet(unsigned char* pDst, int* pBytesWritten, int* pSamplesWritten)
{
	int totalBytesWritten = 0;
	int samplesWritten = 0;

	for (int i = 0; i < numchannelpairs; i++)
	{
		int bytes;
		int samples;
		blockbuilder[i].GetNextBlockInfo(&samples, &bytes);
		blockbuilder[i].WriteNextBlock(&pDst[totalBytesWritten]);
		totalBytesWritten += bytes;
		samplesWritten = samples;
	}

	*pBytesWritten = totalBytesWritten;
	*pSamplesWritten = samplesWritten;
}

int EaLayer32Enc::Encode(float* pSrc, unsigned char* pDst, int samples, int* pBytesEncoded, void* pSeekData, int* pSeekDataBytes)
{
	FeedBlockBuilders(pSrc, samples);
	int totalBytesWritten = 0;
	int totalSamplesWritten = 0;
	bool isSeekable = (pSeekData != 0 && pSeekDataBytes != 0);
	short *pCurrentSeekData = static_cast<short *>(pSeekData);
	
	if (pSeekDataBytes != NULL)
	{
		*pSeekDataBytes = 0;
	}

	while (IsBlockSetReady())
	{
		int bytesWritten;
		int samplesWritten;
		WriteBlockSet(&pDst[totalBytesWritten], &bytesWritten, &samplesWritten);
		totalBytesWritten += bytesWritten;
		totalSamplesWritten += samplesWritten;

		if (isSeekable)
		{
			short packetLength = static_cast<short>(bytesWritten);
			ENDIAN::FromBig(*pCurrentSeekData++, packetLength);
			*pSeekDataBytes += sizeof(short);
		}
	}

	for (int i = 0; i < numchannelpairs; i++)
	{
		if (blockbuilder[i].HasFailed())
		{
			*pBytesEncoded = 0;
			if (pSeekDataBytes)
				*pSeekDataBytes = 0;
			return -1;
		}
	}
	*pBytesEncoded = totalBytesWritten;
	return totalSamplesWritten;
}

int EaLayer32Enc::Flush(unsigned char* pDst, int* pBytesEncoded, void* pSeekData, int* pSeekDataBytes)
{
	if (!isbuilderinitdone)
	{
		*pBytesEncoded = 0;
		if (pSeekDataBytes)
			*pSeekDataBytes = 0;
		return 0;
	}
	FlushBlockBuilders();
	float* pSrc = 0;
	int samples = 0;
	int samplesFlushed = Encode(pSrc, pDst, samples, pBytesEncoded, pSeekData, pSeekDataBytes);
	Reset();
	return samplesFlushed;
}

int EaLayer32Enc::GetSeekMemoryRequired(int numSamples)
{
	int numBlocks = numSamples / EaLayer32Block::MAX_BLOCK_SIZE_SAMPLES;
	static const int EXTRA_PADDING = 8 * 1024;
	return numBlocks * EaLayer32Block::MAX_BLOCK_SIZE_BYTES + EXTRA_PADDING;
}

}
}
}
