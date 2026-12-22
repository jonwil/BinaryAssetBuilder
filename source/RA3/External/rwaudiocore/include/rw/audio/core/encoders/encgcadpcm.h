#pragma once

#include "rw/audio/core/encoder.h"
#include "rw/audio/core/encoders/gcadpcmfileformat.h"

namespace rw
{
namespace audio
{
namespace core
{

class GcadpcmEnc : public Encoder
{
public:
	static const unsigned int GUID = 'Gca0';
	static EncoderDesc *GetEncoderDesc();
	virtual int Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes );
	virtual int Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes );
	virtual int GetDataRateOverhead();
	virtual void Release();

private:
	static const unsigned char GCADPCM_BYTESPERBLOCK = 8;
	static const unsigned char GCADPCM_NIBBLESPERFRAME = 16;
	static const unsigned char GCADPCM_MAXSCALE = 12;
	static const unsigned char GCADPCM_MAXCLIP = 1;
	static const unsigned char GCADPCM_COEFORDER = 2;
	static const unsigned char GCADPCM_NUMCOEF = 8;
	static const unsigned char GCADPCM_COEFSCALINGBIT = 11;
	static const unsigned char GCADPCM_MAXLEVEL = 3;
	static const unsigned char GCADPCM_ALIGN = 8;
	static const int GCADPCM_COEFSCALING = 1 << GCADPCM_COEFSCALINGBIT;
	static const int GCADPCM_INBUFFERSIZE = 1024 * ( GCADPCM_NIBBLESPERFRAME - 2 );
	static double GCADPCM_TINY;
	static EncoderDesc sEncoderDesc;

	static Encoder *CreateInstance( int numChannels, int sampleRate, System *pSystem );
	bool EnsureSpace( int numSamples );
	void DeInterleaveToShort( float *pSrc, int numSamples );
	void CodeBookGen( short *pSrc, int numSamples, short *pCodeBook );
	int EncodeBlock( short *pSrc, unsigned char *pDst, short *pCodeBook );
	void LoopStateGen( unsigned char *pSrc, short *pCodeBook, int numSamples, int loopStart, GcadpcmChanInfo *pInfo );
	void Decode( unsigned char *pSrc, short *pDst, short *pCodeBook, int loopStart, GcadpcmChanInfo *pInfo );
	int Durbin( double *r, int order, double *k, double *a, double *pError );
	void Afromk( double *k, double *a, int order );
	int Kfroma( double *a, double *k, int order );
	void Rfroma( double *a, int order, double *r );
	double ModelDist( double *a, double *b, int order );
	void Acmat( short *pSrc, int order, int length, double **matrix );
	void Acvect( short *pSrc, int order, int length, double *vector );
	int Lud( double **matrix, int order, int *index, int *pSign );
	void Lubksb( double **matrix, int order, int *index, double *b );
	void Split( double **table, double *delta, int order, int count, double scale );
	void Refine( double **table, int order, int count, double **data, int samples, int iterations, double threshold );

	unsigned int NibbleGetAddress( unsigned int sample )
	{
		const unsigned int samplesPerFrame = GCADPCM_NIBBLESPERFRAME - 2;
		return sample / samplesPerFrame * GCADPCM_NIBBLESPERFRAME + sample % samplesPerFrame + 2;
	}

	unsigned int RoundUp( unsigned int value, unsigned int multiple )
	{
		return ( value + multiple - 1 ) / multiple * multiple;
	}

	short **mpStoredSrcArray;
	int mStoredCapacity;
	int mStoredSamples;
	double *mpKfromaArray;
	double *mpModelDistr;
	double *mpModelDistra;
	double *mpLudvv;
	double **mpRfromaaa;
};

}
}
}
