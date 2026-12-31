#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class SampleBuffer;
class EaLayer3DecoderInstance;

class HELPER_CEALayer3DecF
{
public:
	HELPER_CEALayer3DecF();
	~HELPER_CEALayer3DecF();
	int Feed( void *pData, int maxSamples, int numChannels );
	int Decode( SampleBuffer *pSampleBuffer, int *pNumSamples );
	void Reset();
	int GetNumChannels();

private:
	static const int EALAYER3_BLOCKSAMPLES = 576;
	int DecodeGranules( float *pLeft, float *pRight, int instance, int granules, int *pNumSamples );

	unsigned char *mInputData;
	int mMaxSamples;
	int mNumChannels;
	float **mppResidueArrays;
	int mResidueArrayInstances;
	EaLayer3DecoderInstance *pDecoderInstanceArray;
	int decoderInstanceCount;
};

}
}
}
