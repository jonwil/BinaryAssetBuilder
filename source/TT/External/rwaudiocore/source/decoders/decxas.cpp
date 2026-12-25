#include "rw/audio/core/decoders/decxas.h"

namespace rw
{
namespace audio
{
namespace core
{

DecoderDesc XasDec::sDecoderDesc = { GetSize, CreateInstanceEvent, 0, DecodeEvent, 0, 'Xas0', 32 };

const float XasDec::sFilterPairs[][2] =
{
	{ 0.0f, 0.0f },
	{ 0.9375f, 0.0f },
	{ 1.796875f, -0.8125f },
	{ 1.53125f, -0.859375f }
};

const float XasDec::sShiftMulLut[] =
{
	4.6566128730773926e-010f,
	2.3283064365386963e-010f,
	1.1641532182693481e-010f,
	5.8207660913467407e-011f,
	2.9103830456733704e-011f,
	1.4551915228366852e-011f,
	7.2759576141834259e-012f,
	3.637978807091713e-012f,
	1.8189894035458565e-012f,
	9.0949470177292824e-013f,
	4.5474735088646412e-013f,
	2.2737367544323206e-013f,
	1.1368683772161603e-013f
};

DecoderDesc *XasDec::GetDecoderDesc()
{
	return &sDecoderDesc;
}

bool XasDec::CreateInstanceEvent( Decoder *pDecoder )
{
	XasDec *pThis = ( XasDec * )pDecoder;
	pThis->Reset();
	return true;
}

void XasDec::Reset()
{
	mSamplesRemaining = 0;
	mpSrc = 0;
}

int XasDec::DecodeEvent( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples )
{
	XasDec *pThis = ( XasDec * )pDecoder;
	if ( pThis->mSamplesRemaining <= 0 )
	{
		RequestDesc *pRequestDesc = pThis->GetCurrentRequestDesc();
		if ( pRequestDesc->feedType == FEEDTYPE_NEW )
		{
			pThis->Reset();
		}
		pThis->mpSrc = ( unsigned char * )pRequestDesc->pSrc;
		pThis->mSamplesRemaining = pRequestDesc->numSamples;
	}
	unsigned int numChannels = pThis->GetChannels();
	for ( unsigned int channel = 0; channel < numChannels; channel++ )
	{
		float *pDst = pSampleBuffer->LockChannel( channel );
		unsigned char *pSrc = pThis->mpSrc;

		int filterIndex = pSrc[channel * 2] & 0x0f;
		float k0 = sFilterPairs[filterIndex][0];
		float k1 = sFilterPairs[filterIndex][1];
		*pDst = ( float )( ( pSrc[channel * 2] & 0xf0 ) + ( ( signed char )pSrc[channel * 2 + 1] << 8 ) );
		*pDst *= 1.0f / 32768.0f;
		pDst++;
		pSrc += numChannels * 2;

		int shift = pSrc[channel * 2] & 0x0f;
		float shiftMul = sShiftMulLut[shift];
		*pDst = ( float )( ( pSrc[channel * 2] & 0xf0 ) + ( ( signed char )pSrc[channel * 2 + 1] << 8 ) );
		*pDst *= 1.0f / 32768.0f;
		pDst++;
		pSrc += numChannels * 2 + channel;

		for ( int i = 0; i < 15; i++ )
		{
			int hiNibble = *pSrc >> 4;
			int loNibble = *pSrc << 28;
			hiNibble <<= 28;
			float sample0 = hiNibble * shiftMul;
			float sample1 = loNibble * shiftMul;
			*pDst = k0 * pDst[-1] + sample0 + k1 * pDst[-2];
			pDst++;
			*pDst = k0 * pDst[-1] + sample1 + k1 * pDst[-2];
			pDst++;
			pSrc += numChannels;
		}
	}
	pThis->mpSrc += numChannels * 19;
	pThis->mSamplesRemaining -= 32;
	return 32;
}

}
}
}
