#include <string.h>
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoderextended.h"
#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/mp3toea.h"
#include "rw/audio/core/system.h"

#include "endian.h"
#include "rw/audio/core/gpllamecmn.h"
#include "lame.h"
#include "lame_global_flags.h"

namespace GplLame
{

unsigned char MPEG_VER1 = 3;
unsigned char MPEG_VER2 = 2;
unsigned char MPEG_VER2_5 = 0;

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

struct EALAYER3STRUCT
{
	GplLame::MP3toEA converter;
	void *state;
	MPEGAUDIOHDR mah;
	unsigned int hdr;
	unsigned char *mp3buffer;
	unsigned int mp3bufsize;
	unsigned int bufferoffset;
	unsigned char isreset;
	unsigned char isfirstencodeblock;
	rw::audio::core::DecoderExtended *decoder;
	unsigned char rawdataready;
	int rawsamples;
	int rawoffset;
	int rawsamplesbytes;
	short *rawintdata;
	int numchannels;
	int granulecount;
	unsigned char *tempgranule;
	int curgranulelen;
};

double mpegsamplerate[2][4] = { {22.05, 24, 16, 0}, {44.1, 48, 32, 0} };
int mpegbitrate[2][3][15] = { { {0,32,48,56,64,80,96,112,128,144,160,176,192,224,256}, {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160}, {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160} }, { {0,32,64,96,128,160,192,224,256,288,320,352,384,416,448}, {0,32,48,56,64,80,96,112,128,160,192,224,256,320,384}, {0,32,40,48,56,64,80,96,112,128,160,192,224,256,320} } };
}

#include "rw/audio/core/encealayer31.h"

namespace rw
{
namespace audio
{
namespace core
{

EncoderDesc EaLayer3Enc::encoderdesc = {'EL31',CreateInstance,0};

EncoderDesc *EaLayer3Enc::GetEncoderDesc()
{
	System *pSndSystem = System::GetInstance();
	DecoderRegistry *pDecoderRegistry = pSndSystem->GetDecoderRegistry();
	pDecoderRegistry->RegisterDecoder(EaLayer31Dec::GetDecoderDesc());
	return &encoderdesc;
}

int EaLayer3Enc::ParseMP3header(unsigned int hdr, GplLame::MPEGAUDIOHDR *pmah)
{
	if ((hdr & 0xffe00000) != 0xffe00000)
	{
		return (0);
	}

	pmah->layer = static_cast<unsigned char>(4 - ((hdr >> 17) & 3));
	pmah->crc = !((hdr >> 16) & 1);
	pmah->bitrateindex = static_cast<unsigned char>((hdr >> 12) & 15);
	pmah->padded = static_cast<unsigned char>((hdr >> 9) & 0x1);
	pmah->mode = static_cast<unsigned char>((hdr >> 6) & 0x3);
	pmah->modeext = static_cast<unsigned char>((hdr >> 4) & 0x3);

	if (pmah->layer == 4)
	{
		return 0;
	}

	if (pmah->bitrateindex == 15)
	{
		return 0;
	}

	pmah->version = static_cast<unsigned char>((hdr >> 19) & 3);

	if (pmah->version == 1)
	{
		return 0;
	}

	pmah->samplerateindex = static_cast<unsigned char>((hdr >> 10) & 0x3);

	if (pmah->samplerateindex == 3)
	{
		return 0;
	}

	pmah->channels = (pmah->mode == 3) ? 1 : 2;
	pmah->samplerate = static_cast<unsigned short>(GplLame::mpegsamplerate[1][pmah->samplerateindex] * 1000.0);

	if (pmah->version == GplLame::MPEG_VER2)
	{
		pmah->samplerate >>= 1;
	}

	if (pmah->version == GplLame::MPEG_VER2_5)
	{
		pmah->samplerate >>= 2;
	}

	if (!pmah->bitrateindex)
	{
		return 0;
	}

	if (pmah->version == GplLame::MPEG_VER1)
	{
		pmah->bitrate = GplLame::mpegbitrate[1][pmah->layer - 1][pmah->bitrateindex];
	}
	else
	{
		pmah->bitrate = GplLame::mpegbitrate[0][pmah->layer - 1][pmah->bitrateindex];
	}

	if (pmah->layer == 1)
	{
		pmah->framebytes = static_cast<unsigned short>((12000 * pmah->bitrate) / pmah->samplerate);
		pmah->framebytes = (pmah->framebytes + pmah->padded) << 2;
		pmah->numframes = 384;
	}
	else
	{
		pmah->numframes = 1152;
		pmah->framebytes = static_cast<unsigned short>((144000 * pmah->bitrate) / pmah->samplerate);

		if (pmah->layer == 3 && pmah->version != GplLame::MPEG_VER1)
		{
			pmah->framebytes >>= 1;
			pmah->numframes = 576;
		}

		if (pmah->padded)
		{
			pmah->framebytes++;
		}
	}

	return pmah->framebytes;
}

lame_global_flags *EaLayer3Enc::InitLAYER3(GplLame::EALAYER3STRUCT *pLameStruct, int numchannels)
{
	lame_global_flags *pgf = lame_init();
	if (!pgf)
		return 0;
	pLameStruct->state = pgf;
	pLameStruct->hdr = 0;
	pLameStruct->bufferoffset = 0;

	if (numchannels == 2)
	{
		pgf->num_channels = 2;
	}
	else
	{
		pgf->num_channels = 1;
	}

	pgf->VBR_q = (int)((100 - mVbrQuality*100) * 9 / 100);
	pgf->VBR = vbr_mtrh;
	pgf->in_samplerate = GetSampleRate();
	pgf->out_samplerate = GetSampleRate();

	if (pgf->num_channels == 2)
	{
		pgf->mode = JOINT_STEREO;
	}
	else
	{
		pgf->mode = MONO;
	}

	pgf->quality = 2;
	pgf->bWriteVbrTag = 0;
	pgf->lowpassfreq = 0;

	if (lame_init_params(pgf) < 0)
		return 0;

	pLameStruct->mah.version = static_cast<unsigned char>(pgf->version);
	return (lame_global_flags *)(pLameStruct->state);
}

Encoder *EaLayer3Enc::CreateInstance(int numchannels, int sampleRate, System *pSystem)
{
	if (numchannels <= 0 || sampleRate <= 0)
		return 0;
	GplLame::DisplayVersion();
	EaLayer3Enc	*pThis;
	pSystem->New(&pThis, 0, 16);

	if (!pThis)
	{
		goto abort;
	}

	if ((numchannels == 1) || (numchannels == 2))
	{
		pThis->numencoderinstances = 1;
	}
	else if (numchannels % 2)
	{
		pThis->numencoderinstances = (numchannels / 2) + 1;
	}
	else
	{
		pThis->numencoderinstances = numchannels / 2;
	}

	pThis->lamestructarray = (GplLame::EALAYER3STRUCT *)pSystem->Alloc(pThis->numencoderinstances * sizeof(GplLame::EALAYER3STRUCT), 0, 16);
	pThis->sourcedatapadding = 0;
	pThis->granule2tempstorage = 0;
	if (!pThis->lamestructarray)
		goto abort;
	memset(pThis->lamestructarray, 0x00,pThis->numencoderinstances * sizeof(GplLame::EALAYER3STRUCT));
	pThis->sourcedatapadding = (short *)pSystem->Alloc((pThis->numencoderinstances * 2) * sizeof(short), 0, 16);
	unsigned int MAX_BYTES_EALAYER3FRAME = 6000;
	pThis->granule2tempstoragesize = pThis->numencoderinstances * MAX_BYTES_EALAYER3FRAME;
	pThis->granule2tempstorage = (unsigned char *)pSystem->Alloc(pThis->granule2tempstoragesize, 0, 16);
	if (!pThis->sourcedatapadding || !pThis->granule2tempstorage)
		goto abort;
	pThis->granule2bytes = 0;
	pThis->sourcedata = 0;
	pThis->residualsamples = 0;
	pThis->isinitalized = 0;
	pThis->granulesproduced = 0;
	pThis->bufferedencodeddatabytes = 0;
	pThis->mAverageDataRate = (float)(EALAYER3_AVERAGEDATARATE * numchannels);
	pThis->mVbrQuality = 0.0f;
	pThis->mCbrRate = 4000;
	return static_cast<Encoder *>(pThis);

abort:
	if (pThis)
	{
		if (pThis->sourcedatapadding)
			pSystem->Free(pThis->sourcedatapadding);
		if (pThis->granule2tempstorage)
			pSystem->Free(pThis->granule2tempstorage);
		if (pThis->lamestructarray)
			pSystem->Free(pThis->lamestructarray);
		pSystem->Delete(pThis);
	}

	return 0;
}

bool EaLayer3Enc::PreEncodeSetup(float *pSrc, int samples)
{
	lame_global_flags *pgf;
	GplLame::EALAYER3STRUCT *pLameStruct;

	if (!isinitalized)
	{
		isinitalized = 1;
		pLameStruct = lamestructarray;
		int tmpChannels = GetChannels();

		for (int i = 0; i < numencoderinstances; i++)
		{
			int encoderChannels;
			
			if ((tmpChannels > 1) && (tmpChannels > 2))
			{
				encoderChannels = 2;
			}
			else
			{
				encoderChannels = tmpChannels;
			}
			
			pgf = InitLAYER3(pLameStruct, encoderChannels);
			if (!pgf)
				return false;
			pLameStruct->converter.reset();
			pLameStruct->isreset = 1;
			pLameStruct->isfirstencodeblock = 1;
			pLameStruct->rawdataready = 0;
			GetSystem()->Lock();
			DecoderRegistry *pDecoderRegistry = GetSystem()->GetDecoderRegistry();
			DecoderRegistry::DecoderHandle decoderHandle = pDecoderRegistry->GetDecoderHandle('EL31');
			pLameStruct->decoder = pDecoderRegistry->DecoderExtendedFactory(decoderHandle, encoderChannels, 1, GetSystem());
			GetSystem()->Unlock();
			if (!pLameStruct->decoder)
				return false;
			tmpChannels -= 2;
			pLameStruct++;
		}
	}

	pLameStruct = lamestructarray;
	unsigned int newbufsize = (unsigned int)(2.50 * (samples + 7200));

	for (int i = 0; i < numencoderinstances; i++)
	{
		if (pLameStruct->mp3bufsize < (pLameStruct->bufferoffset + newbufsize))
		{
			pLameStruct->mp3bufsize = pLameStruct->bufferoffset + newbufsize;
			unsigned char *pTemp = (unsigned char*)GetSystem()->Alloc(pLameStruct->mp3bufsize, 0, 16);
			if (!pTemp)
				return false;

			if (pLameStruct->mp3buffer)
			{
				memcpy(pTemp, pLameStruct->mp3buffer, pLameStruct->bufferoffset);
				GetSystem()->Free(pLameStruct->mp3buffer);
			}

			pLameStruct->mp3buffer = pTemp;
		}
		pLameStruct++;
	}

	int numTracks;

	if (GetChannels() % 2)
	{
		numTracks = GetChannels() + 1;
	}
	else
	{
		numTracks = GetChannels();
	}

	sourcedata = (short **)GetSystem()->Alloc(numTracks * sizeof(short *), 0, 16);
	if (!sourcedata)
		return false;
	memset(sourcedata, 0, numTracks * sizeof(short *));

	for (int i = 0; i < GetChannels(); i++)
	{
		sourcedata[i] = (short *)GetSystem()->Alloc(samples * sizeof(short), 0, 16);
		if (!sourcedata[i])
			return false;
	}

	if (GetChannels() % 2)
	{
		sourcedata[GetChannels()] = sourcedata[GetChannels() - 1];
	}

	for (int j = 0; j < samples; j++)
	{
		for (int i = 0; i < GetChannels(); i++)
		{
			if (*pSrc >= 1.0f)
				sourcedata[i][j] = 32767;
			else if	(*pSrc < -1.0f)
				sourcedata[i][j] = -32768;
			else
				sourcedata[i][j] = (short)(*pSrc * 32768.0f);

			pSrc++;
		}
	}

	for (int i = 0; i < GetChannels(); i++)
	{
		sourcedatapadding[i] = sourcedata[i][samples - 1];
	}
	return true;
}

int EaLayer3Enc::EncodeBlock(unsigned char *pDst, int numSamples, int *bytesEncoded, int flush)
{
	int errorCode = 0;
	short *pRawPtr = 0;
	lame_global_flags *pgf;
	unsigned char *pStartingDst = pDst;
	GplLame::EALAYER3STRUCT *pLameStruct = lamestructarray;
	int indexArray = 0;
	int framesEncoded = 0;
	*bytesEncoded = 0;

	for (int i = 0; i < numencoderinstances; i++)
	{
		if (pLameStruct->isfirstencodeblock)
		{
			pLameStruct->rawsamples = (EALAYER3_RAW_BLOCKSAMPLES > numSamples) ? numSamples : EALAYER3_RAW_BLOCKSAMPLES;
			pLameStruct->rawoffset = 0;
			pLameStruct->numchannels = (sourcedata[indexArray] == sourcedata[indexArray+1]) ? 1 : 2;
			pLameStruct->granulecount = 0;
			pLameStruct->tempgranule = 0;
			pLameStruct->curgranulelen = 0;
			pLameStruct->rawsamplesbytes = pLameStruct->rawsamples * sizeof(short) * pLameStruct->numchannels;
			pRawPtr = pLameStruct->rawintdata = (short *)GetSystem()->Alloc(pLameStruct->rawsamplesbytes, 0, 16);
			if (!pRawPtr)
				return -1;

			for (int j = 0; j < pLameStruct->rawsamples; j++)
			{
				*pRawPtr++ = sourcedata[indexArray][j];
			}

			if (pLameStruct->numchannels > 1)
			{
				for (int j = 0; j < pLameStruct->rawsamples; j++)
				{
					*pRawPtr++ = sourcedata[indexArray+1][j];
				}
			}

			pLameStruct->rawdataready = 1;
			pLameStruct->isfirstencodeblock = 0;
		}

		pgf = (lame_global_flags *)(pLameStruct->state);

		int bytesWritten;
		if (numSamples)
		{
			pgf->num_samples = numSamples;
			bytesWritten = lame_encode_buffer(pgf, sourcedata[indexArray], sourcedata[indexArray+1], numSamples, &pLameStruct->mp3buffer[pLameStruct->bufferoffset], (pLameStruct->mp3bufsize - pLameStruct->bufferoffset));
		}
		else
		{
			int paddingSamples = (EALAYER3_GRANULESAMPLES * 2) - (residualsamples % (EALAYER3_GRANULESAMPLES * 2));
			short *pPadData0 = (short *)GetSystem()->Alloc(paddingSamples * sizeof(short), 0, 16);
			short *pPadData1 = pPadData0;
			if (!pPadData0)
				return -1;

			for (int padCount = 0; padCount < paddingSamples; padCount++)
			{
				pPadData0[padCount] = sourcedatapadding[indexArray];
			}

			if (!(pLameStruct->numchannels % 2))
			{
				pPadData1 = (short *)GetSystem()->Alloc(paddingSamples * sizeof(short), 0, 16);
				if (!pPadData1)
				{
					GetSystem()->Free(pPadData0);
					return -1;
				}

				for (int padCount = 0; padCount < paddingSamples; padCount++)
				{
					pPadData1[padCount] = sourcedatapadding[indexArray+1];
				}
			}

			pgf->num_samples = paddingSamples;
			bytesWritten = lame_encode_buffer(pgf, pPadData0, pPadData1, paddingSamples, &pLameStruct->mp3buffer[pLameStruct->bufferoffset], (pLameStruct->mp3bufsize - pLameStruct->bufferoffset));
			GetSystem()->Free(pPadData0);

			if (!(pLameStruct->numchannels % 2))
			{
				GetSystem()->Free(pPadData1);
			}
		}

		if (bytesWritten < 0)
			return -1;
		pLameStruct->bufferoffset += bytesWritten;
		if (flush)
		{
			bytesWritten = lame_encode_finish(pgf, &pLameStruct->mp3buffer[pLameStruct->bufferoffset],
				pLameStruct->mp3bufsize - pLameStruct->bufferoffset);
			pLameStruct->state = 0;
			if (bytesWritten < 0)
				return -1;
			pLameStruct->bufferoffset += bytesWritten;
		}

		pLameStruct++;
		indexArray += 2;
	}

	int continueParsing = 1;
	bool trueCondition = true;

	do {
		pLameStruct = lamestructarray;

		for (int i = 0; i < numencoderinstances; i++)
		{
			if (pLameStruct->bufferoffset < 4)
			{
				continueParsing = 0;
			}
			else
			{
				if (pLameStruct->hdr == 0)
				{
					pLameStruct->hdr = (pLameStruct->mp3buffer[0]<<24) + (pLameStruct->mp3buffer[1]<<16) + (pLameStruct->mp3buffer[2]<<8) + pLameStruct->mp3buffer[3];
					if (!ParseMP3header(pLameStruct->hdr, &pLameStruct->mah))
						return -1;
				}
				if (pLameStruct->bufferoffset < pLameStruct->mah.framebytes)
				{
					continueParsing = 0;
				}
			}

			pLameStruct++;
		}

		if (!continueParsing)
		{
			break;
		}

		pLameStruct = lamestructarray;
		int numGranules = 0;
		unsigned char* pGranule2TempStorage = granule2tempstorage;
		granule2bytes = 0;

		for (int i = 0; i < numencoderinstances; i++)
		{
			errorCode = pLameStruct->converter.parse(pLameStruct->mp3buffer);
			if (errorCode <= 0)
				return -1;
			numGranules = pLameStruct->converter.getgranulecount();

			for (int j = 0; j < numGranules; j++)
			{
				int granule_len;
				unsigned char* pGranule;
				pLameStruct->converter.getgranule(j, pGranule, granule_len);
				unsigned char specialBlockTag;

				if ((pLameStruct->rawdataready) && (pLameStruct->granulecount >= 1))
				{
					specialBlockTag = 0xEE;
				}
				else
				{
					specialBlockTag = 0x00;
				}

				if (j == 0)
				{
					*pDst++ = specialBlockTag;
					*bytesEncoded += 1;
				}
				else
				{
					*pGranule2TempStorage++ = specialBlockTag;
					granule2bytes++;
				}

				if (j == 0)
				{
					memcpy(pDst, pGranule, granule_len);
					pDst += granule_len;
					*bytesEncoded += granule_len;
				}
				else
				{
					memcpy(pGranule2TempStorage, pGranule, granule_len);
					pGranule2TempStorage += granule_len;
					granule2bytes += granule_len;
				}

				pLameStruct->granulecount++;

				if (pLameStruct->rawdataready)
				{
					if (pLameStruct->granulecount <= 1)
					{
						if (!pLameStruct->tempgranule)
						{
							pLameStruct->tempgranule = (unsigned char *)GetSystem()->Alloc(2 * 10000 * sizeof(unsigned char), 0, 16);
							if (!pLameStruct->tempgranule)
								return -1;
						}

						pLameStruct->tempgranule[pLameStruct->curgranulelen] = 0;
						memcpy(&pLameStruct->tempgranule[pLameStruct->curgranulelen + 1], pGranule, granule_len);
						pLameStruct->curgranulelen += granule_len + 1;
					}
					else
					{
						int samplesToDecode = pLameStruct->rawsamples;
						float *tempDecodedData = (float *)GetSystem()->Alloc(2 * samplesToDecode * sizeof(float), 0, 16);
						if (!tempDecodedData)
							return -1;
						pLameStruct->tempgranule[pLameStruct->curgranulelen] = 0;
						memcpy(&pLameStruct->tempgranule[pLameStruct->curgranulelen + 1], pGranule, granule_len);
						Decoder::FeedType feedType;

						if (pLameStruct->isreset)
						{
							feedType = Decoder::FEEDTYPE_NEW;
							pLameStruct->isreset = 0;
						}
						else
						{
							feedType = Decoder::FEEDTYPE_CONTINUE;
						}

						pLameStruct->decoder->Feed(pLameStruct->tempgranule, samplesToDecode, feedType);
						pLameStruct->decoder->Decode(tempDecodedData, samplesToDecode);

						for (int k = 0; k < samplesToDecode * pLameStruct->numchannels; k++)
						{
							tempDecodedData[k] *= 32768.0f;
						}

						GetSystem()->Free(pLameStruct->tempgranule);
						pLameStruct->tempgranule = 0;
						pLameStruct->curgranulelen = 0;

						float fadeRate = pLameStruct->rawsamples > 1 ? 1.0f / (pLameStruct->rawsamples - 1) : 0.0f;
						float fade = 0.0f;
						float *pDecodedData = tempDecodedData;
						pRawPtr = pLameStruct->rawintdata;
						short *pRawPtr2 = 0;

						if (pLameStruct->numchannels > 1)
						{
							pRawPtr2 = pLameStruct->rawintdata + pLameStruct->rawsamples;
						}

						for (int k = 0; k < pLameStruct->rawsamples; k++)
						{
							short fadeResult = (short)((*pRawPtr * (1.0f - fade)) + (fade * (*pDecodedData++)));
							ENDIAN::FromBig(*pRawPtr++, fadeResult);

							if (pLameStruct->numchannels > 1)
							{
								fadeResult = (short)((*pRawPtr2 * (1.0f - fade)) + (fade * (*pDecodedData++)));
								ENDIAN::FromBig(*pRawPtr2++, fadeResult);
							}

							fade += fadeRate;
						}

						GetSystem()->Free(tempDecodedData);
						int* pDstTempInt;
						unsigned char* pDstTempChar;

						if (j == 0)
						{
							pDstTempInt = (int *)pDst;
							pDstTempChar = pDst;
						}
						else
						{
							pDstTempInt = (int *)pGranule2TempStorage;
							pDstTempChar = pGranule2TempStorage;
						}

						ENDIAN::FromBig(*pDstTempInt++, pLameStruct->rawsamples);
						pDstTempChar += sizeof(int);

						ENDIAN::FromBig(*pDstTempInt++, pLameStruct->rawoffset);
						pDstTempChar += sizeof(int);

						memcpy(pDstTempChar, pLameStruct->rawintdata, pLameStruct->rawsamplesbytes);
						pDstTempChar += pLameStruct->rawsamplesbytes;

						if (j == 0)
						{
							*bytesEncoded += (2 * sizeof(int)) + pLameStruct->rawsamplesbytes;
							pDst += (2 * sizeof(int)) + pLameStruct->rawsamplesbytes;
						}
						else
						{
							granule2bytes += ((2 * sizeof(int)) + pLameStruct->rawsamplesbytes);
							pGranule2TempStorage += ((2 * sizeof(int)) + pLameStruct->rawsamplesbytes);
						}

						pLameStruct->rawdataready = 0;
						GetSystem()->Free(pLameStruct->rawintdata);
						pLameStruct->rawintdata = 0;
					}
				}
			}

			int bytesToMove = pLameStruct->bufferoffset - pLameStruct->mah.framebytes;
			memmove(pLameStruct->mp3buffer, &pLameStruct->mp3buffer[pLameStruct->mah.framebytes], bytesToMove);
			pLameStruct->bufferoffset -= pLameStruct->mah.framebytes;
			pLameStruct->hdr = 0;
			pLameStruct++;

			if (i == numencoderinstances - 1)
			{
				memcpy(pDst, granule2tempstorage, granule2bytes);
				pDst += granule2bytes;
				*bytesEncoded += granule2bytes;
			}
		}

		if ((granulesproduced + numGranules) == 1)
		{
			framesEncoded = 0;
		}
		else if ((granulesproduced + numGranules) == 2)
		{
			framesEncoded += (2 * EALAYER3_GRANULESAMPLES) - EALAYER3_LATENCY_FRAMES;
		}
		else
		{
			framesEncoded += numGranules * EALAYER3_GRANULESAMPLES;
		}

		granulesproduced += numGranules;

	} while (trueCondition);

	unsigned char *pTempEncodedData;

	if ((framesEncoded <= 0) && (*bytesEncoded > 0))
	{
		if (bufferedencodeddatabytes > 0)
		{

			pTempEncodedData = (unsigned char*)GetSystem()->Alloc((bufferedencodeddatabytes + *bytesEncoded), 0, 16);
			if (!pTempEncodedData)
				return -1;
			memcpy(pTempEncodedData, bufferedencodeddata, bufferedencodeddatabytes);
			GetSystem()->Free(bufferedencodeddata);
			bufferedencodeddata = pTempEncodedData;
			pTempEncodedData += bufferedencodeddatabytes;
		}
		else
		{
			pTempEncodedData = (unsigned char*)GetSystem()->Alloc(*bytesEncoded, 0, 16);
			if (!pTempEncodedData)
				return -1;
			bufferedencodeddata = pTempEncodedData;
		}

		memcpy(pTempEncodedData, pStartingDst, *bytesEncoded);
		bufferedencodeddatabytes += *bytesEncoded;
		*bytesEncoded = 0;
	}

	if ((framesEncoded > 0) || flush)
	{
		if (bufferedencodeddatabytes > 0)
		{
			memmove(pStartingDst + bufferedencodeddatabytes, pStartingDst, *bytesEncoded);
			memcpy(pStartingDst, bufferedencodeddata, bufferedencodeddatabytes);
			*bytesEncoded += bufferedencodeddatabytes;
			bufferedencodeddatabytes = 0;
			GetSystem()->Free(bufferedencodeddata);
		}
	}

	return framesEncoded;
}

int EaLayer3Enc::Encode(float *pSrc, unsigned char *pDst, int samples, int *bytesEncoded)
{
	*bytesEncoded = 0;
	if (samples <= 0)
		return 0;

	int framesEncoded = -1;
	if (PreEncodeSetup(pSrc, samples))
		framesEncoded = EncodeBlock(pDst, samples, bytesEncoded, 0);

	if (sourcedata)
	{
		for (int i = 0; i < GetChannels(); i++)
		{
			if (sourcedata[i])
				GetSystem()->Free(sourcedata[i]);
		}
		GetSystem()->Free(sourcedata);
		sourcedata = 0;
	}

	if (framesEncoded < 0)
	{
		ClearStream();
		*bytesEncoded = 0;
		return -1;
	}
	residualsamples += samples - framesEncoded;
	return framesEncoded;
}

int EaLayer3Enc::Flush(unsigned char *pDst, int *bytesEncoded)
{
	*bytesEncoded = 0;
	if (!isinitalized)
		return 0;

	int framesFlushed = residualsamples;
	if (EncodeBlock(pDst, 0, bytesEncoded, 1) < 0)
	{
		*bytesEncoded = 0;
		framesFlushed = -1;
	}
	ClearStream();
	return framesFlushed;
}

void EaLayer3Enc::ClearStream()
{
	for (int i = 0; i < numencoderinstances; i++)
	{
		GplLame::EALAYER3STRUCT *pLameStruct = &lamestructarray[i];
		if (pLameStruct->state)
			lame_close((lame_global_flags *)pLameStruct->state);
		if (pLameStruct->decoder)
			pLameStruct->decoder->Release();
		if (pLameStruct->mp3buffer)
			GetSystem()->Free(pLameStruct->mp3buffer);
		if (pLameStruct->rawintdata)
			GetSystem()->Free(pLameStruct->rawintdata);
		if (pLameStruct->tempgranule)
			GetSystem()->Free(pLameStruct->tempgranule);
		memset(pLameStruct, 0, sizeof(*pLameStruct));
	}

	if (bufferedencodeddatabytes)
		GetSystem()->Free(bufferedencodeddata);
	bufferedencodeddatabytes = 0;
	residualsamples = 0;
	granulesproduced = 0;
	isinitalized = 0;
}

void EaLayer3Enc::Release()
{
	ClearStream();
	GetSystem()->Free(sourcedatapadding);
	GetSystem()->Free(granule2tempstorage);
	GetSystem()->Free(lamestructarray);
	lamestructarray = 0;
	GetSystem()->Delete(this);
}

}
}
}
