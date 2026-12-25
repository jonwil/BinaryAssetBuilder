#pragma once

#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

class PlugIn;
struct PlugInConfig;
struct PlugInLocationDesc;

const float PRIORITY_PERMANENT = 100.0f;

class Voice
{
public:
	enum ExpelType
	{
		EXPELTYPE_IMMEDIATE = 0,
		EXPELTYPE_AFTERDECAY = 255
	};

	static Voice *CreateInstance( int processingStage, int numPlugIns, PlugInConfig *pPlugInConfigs, PlugIn ***pppPlugIns, System *pSystem );
	void Release();
	void SetPriority( float priority );

	float GetPriority()
	{
		return mPriority;
	}

	bool IsExpelled()
	{
		return mState == STATE_EXPELLED;
	}

	float GetLatency();
	float GetDecayTime();
	float GetCpu();

	System *GetSystem()
	{
		return mpSystem;
	}

	int GetProcessingStage()
	{
		return mProcessingStage;
	}

	void ProvideCpuEstimate( float cpuEstimate );

	void ReleaseImmediate( bool isCreating );

	enum State
	{
		STATE_ACTIVE,
		STATE_EXPELLING,
		STATE_EXPELLED
	};

private:
	friend class System;

	void ExpelImmediate();
	void ExpelAfterDecay();
	void ExpelHandler();

	struct SetPriorityCommand : public Command
	{
		float priority;
	};

	float GetLatencyInSamples();
	float GetDecayInSamples();
	void AdjustDecaySamples( float samples );
	static int CreateInstanceHandler( Command *pCommand );
	static int ReleaseHandler( Command *pCommand );
	static int SetPriorityHandler( Command *pCommand );
	bool RemoveActiveVoice();

	CpuCycleAverager mCpuCycleAverager;
	System *mpSystem;
	PlugInLocationDesc *mpPlugInLocationDescs;
	ListDNode mExpelNode;
	float mPitch;
	volatile float mDecaySamples;
	float mDecayEatenSamples;
	float mExpelAfterDecaySamples;
	unsigned int mCreationTimeStamp;
	float mPriority;
	unsigned int mCpuCycles;
	unsigned int mSize;
	unsigned char mNumPlugIns;
	unsigned char mDiscontinuityPlugIn;
	unsigned char mInputPlugInStartPoint;
	unsigned char mState;
	unsigned char mProcessingStage;
	PlugIn *mpPlugIns[1];
};

}
}
}
