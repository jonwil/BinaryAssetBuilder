#pragma once

#include "rw/audio/core/list.h"
#include "rw/audio/core/cpucycleaverager.h"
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

enum ExpelReason
{
	EXPELREASON_NOTEXPELLED,
	EXPELREASON_ERROR,
	EXPELREASON_CPULIMIT,
	EXPELREASON_PLAYBACKOVER,
	EXPELREASON_HWVOICEDROPPED
};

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
	float GetLatency();
	float GetDecayTime();

	void ReleaseImmediate( bool isCreating );

	enum State
	{
		STATE_ACTIVE,
		STATE_EXPELLING,
		STATE_EXPELLED
	};

private:
	friend class System;

	void ExpelImmediate( ExpelReason reason );
	void ExpelAfterDecay();
	void ExpelHandler();

	struct SetPriorityCommand : public Command
	{
		float priority;
	};

	float GetLatencyInSamples();
	static int CreateInstanceHandler( Command *pCommand );
	static int ReleaseHandler( Command *pCommand );
	static int SetPriorityHandler( Command *pCommand );
	bool RemoveActiveVoice();

	CpuCycleAverager mCpuCycleAverager;
	System *mpSystem;
	const char *mpName;
	PlugInLocationDesc *mpPlugInLocationDescs;
	ListDNode mExpelNode;
	float mPitch;
	float mDecaySamples;
	float mDecayEatenSamples;
	float mExpelAfterDecaySamples;
	unsigned int mCreationTimeStamp;
	float mPriority;
	unsigned int mCpuTicks;
	unsigned int mSize;
	unsigned char mNumPlugIns;
	unsigned char mDiscontinuityPlugIn;
	unsigned char mInputPlugInStartPoint;
	unsigned char mState;
	unsigned char mProcessingStage;
	ExpelReason mExpelReason;
	PlugIn *mpPlugIns[1];
};

}
}
}
