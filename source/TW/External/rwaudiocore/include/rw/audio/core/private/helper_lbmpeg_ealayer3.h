#pragma once

#include "rw/audio/core/private/helper_mpegl3base.h"

namespace rw
{
namespace audio
{
namespace core
{

class HELPER_CEALayer3 : public HELPER_CMpegLayer3Base
{
public:
	HELPER_CEALayer3();
	virtual ~HELPER_CEALayer3();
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
}
}
