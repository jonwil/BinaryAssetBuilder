#pragma once

#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/voice.h"

namespace rw
{
namespace audio
{
namespace core
{

struct MixerExecuteParams
{
	double systemTime;
	VoiceListNode *pVoiceListNodes;
	float outputSampleRate;
	unsigned short numVoices;
	unsigned char numPlugInsRegistered;
	unsigned char verifyFloats;
};

class Mixer
{
public:
	Mixer();
	void SetSystem( System *pSystem );
	BufferStatus Execute( MixerExecuteParams *pMixerExecuteParams );

	SampleBuffer *GetSrcSampleBuffer()
	{
		return mpSampleBuffer[0];
	}

	SampleBuffer *GetDstSampleBuffer()
	{
		return mpSampleBuffer[1];
	}

	void SwapBuffers()
	{
		SampleBuffer *pSampleBuffer = mpSampleBuffer[0];
		mpSampleBuffer[0] = mpSampleBuffer[1];
		mpSampleBuffer[1] = pSampleBuffer;
	}

	void SetPitch( float pitch )
	{
		mTotalPitch = pitch;
	}

	void ScalePitch( float pitch )
	{
		mTotalPitch *= pitch;
	}

	float GetPitch()
	{
		return mTotalPitch;
	}

	int GetSrcNumSamples()
	{
		return mSrcNumSamples;
	}

	int GetSrcNumChannels()
	{
		return mSrcNumChannels;
	}

	float GetSrcSampleRate()
	{
		return mSrcSampleRate;
	}

	void SetSrcNumSamples( int numSamples )
	{
		mSrcNumSamples = numSamples;
	}

	void SetSrcNumChannels( int numChannels )
	{
		mSrcNumChannels = ( unsigned char )numChannels;
	}

	void SetSrcSampleRate( float sampleRate )
	{
		mSrcSampleRate = sampleRate;
	}

	double GetTime()
	{
		return mCurrentMixTime;
	}

	float GetOutputSampleRate()
	{
		return mpMixerExecuteParams->outputSampleRate;
	}

	unsigned int GetCpuCycles()
	{
		return mMixerCpuCycles;
	}

private:
	VoiceListNode *GetNextVoiceListNode( int voice );
	Voice *LoadVoice( VoiceListNode *pVoiceListNode );
	void SaveVoice( VoiceListNode *pVoiceListNode );
	BufferStatus HandleBufferStatusUnavailable( Voice *pVoice, PlugIn *pPlugIn, int plugIn );
	BufferStatus ProcessInputPlugIns( PlugInLocationDesc *pPlugInLocationDescs, VoiceListNode *pVoiceListNode, Voice *pVoice );

	static const int NUM_SAMPLE_BUFFERS = 3;
	static const int SAMPLE_BUFFER_SIZE = 16384;

	float mBuffer[NUM_SAMPLE_BUFFERS][SAMPLE_BUFFER_SIZE];
	double mCurrentMixTime;
	System *mpSystem;
	SampleBuffer *mpSampleBuffer[NUM_SAMPLE_BUFFERS];
	MixerExecuteParams *mpMixerExecuteParams;
	unsigned int mMixerCpuCycles;
	int mSrcNumSamples;
	float mSrcSampleRate;
	float mTotalPitch;
	unsigned char mSrcNumChannels;
};

}
}
}
