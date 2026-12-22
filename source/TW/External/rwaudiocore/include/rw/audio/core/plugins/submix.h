#pragma once

#include "rw/audio/core/plugin.h"

namespace rw
{
namespace audio
{
namespace core
{

class SubMix;

class SubMixConnector
{
public:
	SubMixConnector() : mpSubMix( 0 )
	{
	}

	static SubMixConnector *GetConnectorFromNode( ListDNode *pNode )
	{
		return RWAC_LISTNODE_OBJECT( pNode, SubMixConnector, mNode );
	}

	ListDNode *GetNode()
	{
		return &mNode;
	}

	float *GetSubMixBuffer()
	{
		return mpSubMixBuffer;
	}

	int GetNumSubMixChannels()
	{
		return mNumSubMixChannels;
	}

private:
	friend class SubMix;

	ListDNode mNode;
	SubMix *mpSubMix;
	float *mpSubMixBuffer;
	unsigned char mNumSubMixChannels;
};

class SubMix : public PlugIn
{
public:
	static const unsigned int GUID;

	static PlugInDescRunTime *GetPlugInDescRunTime();
	static PlugInDescToolSide *GetPlugInDescToolSide();

	struct ConstructorParams
	{
		const char *pName;
	};

	float *GetBuffer()
	{
		return mpSubMixBuffer;
	}

	static void EnumerateSubMixReset();
	static SubMix *EnumerateSubMix();

	const char *GetName()
	{
		return mName;
	}

private:
	static PlugInDescRunTime sPlugInDescRunTime;
	static ChannelMapPair sChannelMaps[];
	static PlugInDescToolSide sPlugInDescToolSide;
	static ParameterDescRunTime sParameterDescRunTime[];
	static ParameterDescToolSide sParameterDescToolSide[];

	static unsigned int GetSize( PlugInConfig *pPlugInConfig );
	static bool CreateInstance( PlugIn *pPlugIn, void *pParameters );
	static int CreateInstanceHandler( Command *pCommand );
	static BufferStatus Process( PlugIn *pPlugIn, Mixer *pMixer, bool isPreProcess );
	virtual void ReleaseEvent();

	static ListDStack sSubMixList;
	static ListDNode *spSubMixNextNode;

	static const int MAX_CHANNELS = 6;
	static const int MAX_NAME_LENGTH = 64;

	float *mpSubMixBuffer;
	ListDStack mSendList;
	ListDNode mSubMixListNode;
	float mDeClickValueTotal[MAX_CHANNELS];
	char mName[MAX_NAME_LENGTH];
	unsigned char mSubMixAdded;
	unsigned char mDeClickRequired;
};

}
}
}
