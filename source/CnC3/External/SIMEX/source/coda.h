#pragma once

#include <endian.h>

#include "lbmpeg_ealayer3.h"

namespace SIMEX
{

namespace Coda
{
extern void *( *gpMemCpy )( void *, const void *, unsigned int );
}

extern void *( *CODANew )( unsigned int );
extern void ( *CODADelete )( void * );
extern int CODAcpuid;

void CODASetNew( void *( *allocate )( unsigned int ) );
void CODASetDelete( void ( *release )( void * ) );

inline void ReadSample( short &sample, short data, int bigendian )
{
	if ( bigendian == 1 )
		ENDIAN::FromBig( sample, data );
	else
		ENDIAN::FromLittle( sample, data );
}

class CShortDestDecoder
{
public:
	virtual int Feed( void *data, int size, int samples ) = 0;
	virtual int Decode( short *dest[], int samples ) = 0;
	virtual void SetState( short *state ) = 0;
};

class CSign24IntDecS16 : public CShortDestDecoder
{
public:
	void *operator new( unsigned int size );
	void operator delete( void *p );

	CSign24IntDecS16();
	virtual int Feed( void *data, int size, int samples );
	virtual int Decode( short *dest[], int samples );
	int GetState();
	virtual void SetState( short *state );
	virtual ~CSign24IntDecS16() {}

private:
	unsigned char *mpSrc;
	short *mpDst;
	int mRemainingSamples;
	int mSampleDataSize;
	short mChannels;
};

class CSign24bIntDecS16 : public CShortDestDecoder
{
public:
	void *operator new( unsigned int size );
	void operator delete( void *p );

	CSign24bIntDecS16();
	virtual int Feed( void *data, int size, int samples );
	virtual int Decode( short *dest[], int samples );
	int GetState();
	virtual void SetState( short *state );
	virtual ~CSign24bIntDecS16() {}

private:
	unsigned char *mpSrc;
	short *mpDst;
	int mRemainingSamples;
	int mSampleDataSize;
	short mChannels;
};

struct XA16STATE
{
	short sample1;
	short sample2;
};

struct MXAPACKET16
{
	int numframes;
	short sample1;
	short sample2;
	unsigned char *psrc;
	short *pdst;
};

struct EAXAVARS16
{
	int residual;
	int numsamples;
	int sampledatasize;
	short *presidue;
	short xablock[30];
};

class CEAXABLKDec
{
public:
	void *operator new( unsigned int size );
	void operator delete( void *p );

	CEAXABLKDec();
	~CEAXABLKDec() {}
	int Feed( void *data, int size, int samples );
	int Decode( short *dest[], int samples );
	XA16STATE GetState();
	void SetState( XA16STATE *state );

private:
	EAXAVARS16 xav;
	MXAPACKET16 xap;
};

class CGCADPCMDec
{
public:
	void *operator new( unsigned int size );
	void operator delete( void *p );

	CGCADPCMDec();
	~CGCADPCMDec() {}
	int Feed( void *data, int size, int samples );
	int Decode( short *dest[], int samples );
	void SetState( unsigned char *state, int skip );
	void SetTable( short *table );

private:
	void decodega( int samples );

	unsigned char *mpSrc;
	short *mpDst;
	int mRemainingSamples;
	int mSampleDataSize;
	int mSamplesDecoded;
	int mMustSetState;
	short mCoeftable[16];
	short mSample0;
	short mSample1;
	int mResidual;
	short *mpResidue;
	short mGaBlock[16];
	int mIgnoreSamples;
	short mLoopSample0;
	short mLoopSample1;
	unsigned char mLoopAdpcm;
};

class CXboxADPCMDecS16
{
public:
	void *operator new( unsigned int size );
	void operator delete( void *p );

	CXboxADPCMDecS16();
	~CXboxADPCMDecS16() {}
	int Decode( short *dest[], int samples );
	int Feed( void *data, int size );

private:
	unsigned char *GetEncodedBlock();
	void DecodeBlock( unsigned char *data, short *dest );
	int DecodeSample( int code );
	int DecodeDelta( int code );

	unsigned char *mpEncodedSamples;
	int mEncodedBytes;
	unsigned char mEncodedBlock[36];
	unsigned char mEncodedBlockBytes;
	unsigned char mBlockSamples;
	char pad[2];
	int mPredSample;
	int mStepIndex;
	short mDecodedBlock[64];
};

struct UTALKSTATE_CODA
{
	unsigned char *dataptr;
	unsigned int shiftreg;
	int bitcount;
	int mode;
	int voicing_threshold;
	float stepval[64];
	float coeff[12];
	float output[12];
	float history[324];
	float data[432];
};

struct MTFSTATE
{
	unsigned int shiftreg;
	unsigned int bufframes;
	int doWholeInit;
};

class CMTBLKDec
{
public:
	void *operator new( unsigned int size );
	void operator delete( void *p );

	CMTBLKDec();
	~CMTBLKDec() {}
	int Feed( void *data, int size, int samples );
	int Decode( short *dest[], int samples );
	MTFSTATE GetState();
	void SetState( MTFSTATE *state, int skip );
	void SetCodecVersion( int version );

private:
	void initmut( unsigned char *data, UTALKSTATE_CODA *state, int init );

	UTALKSTATE_CODA mutstate;
	unsigned int mbufframes;
	unsigned char *mpSrc;
	short *mpDst;
	short mRawframes;
	short mOffset;
	int mRemainingSamples;
	int mSampleDataSize;
	int mdoWholeInit;
	int mHasPCMData;
	int mCodecVersion;
};

class CEALayer3DecF
{
public:
	void *operator new( unsigned int size );
	void operator delete( void *p );
	CEALayer3DecF() { Reset(); }
	int Feed( void *data, int size, int samples );
	int Decode( float *dest[], int samples );
	void Reset();
	int GetNumChannels();

private:
	CEALayer3 mDecoder;
	unsigned char *mInputData;
	int mInputSize;
	int mMaxSamples;
	int mDecodedCount;
	int mDecodedStart;
	int mLatency;
	bool mReset;
};

class CEALayer3DecS16
{
public:
	void *operator new( unsigned int size );
	void operator delete( void *p );
	CEALayer3DecS16() { Reset(); }
	int Feed( void *data, int size, int samples );
	int Decode( short *dest[], int samples );
	void Reset();

private:
	CEALayer3DecF mDecF;
};

}
