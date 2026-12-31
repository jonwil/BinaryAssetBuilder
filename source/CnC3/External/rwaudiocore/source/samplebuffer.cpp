#include "rw/audio/core/samplebuffer.h"

namespace rw
{
namespace audio
{
namespace core
{

unsigned int SampleBuffer::GetSize( unsigned int numChannels, unsigned int maxLocks, unsigned int maxSamples, unsigned int *pAlignment, System *pSystem )
{
	*pAlignment = 16;
	unsigned int size = sizeof( SampleBuffer );
	return size;
}

SampleBuffer *SampleBuffer::CreateInstance( unsigned int numChannels, unsigned int maxLocks, unsigned int maxSamples, void *pMemory, void *pStorage, System *pSystem )
{
	SampleBuffer *pSampleBuffer = ( SampleBuffer * )pMemory;
	pSampleBuffer->mpSystem = pSystem;
	pSampleBuffer->mNumSamples = 0;
	pSampleBuffer->mMaxSamples = ( unsigned short )maxSamples;
	pSampleBuffer->mNumChannels = ( unsigned char )numChannels;
	pSampleBuffer->mpStorage = ( float * )pStorage;
	return pSampleBuffer;
}

}
}
}
