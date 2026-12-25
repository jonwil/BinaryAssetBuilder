#pragma once

#include "mpegl3base.h"

namespace SIMEX
{

class CEALayer3 : public CMpegLayer3Base
{
public:
	CEALayer3();
	virtual ~CEALayer3();
	virtual int ProcessHeader( unsigned int header );
	virtual int Open( void *pData, int size );
	virtual int Decode();

	float *mpDecodedFrame;

protected:
	int DecodeMono( float *pSamples );
	int DecodeStereo( float *pSamples );
	bool GetSideInfo( unsigned int gr );
	void GetScaleFactors( int ch, int gr );
	void GetLsfScaleData( int ch, int gr, unsigned char scaleData[] );
	void GetLsfScaleFactors( int ch, int gr );
	void DecodeHuffman( int ch, int gr, float xr[], int part2Start );
};

}
