#pragma once

#include "Tracker.h"
#include "AssetTypeW3D.h"

struct SrcFrame
{
	unsigned int m_Frame;
	std::vector<float> m_Values;
	bool m_BinaryMove;
};

class CompressedTimecoded
{
public:
	static CompressedTimecoded *Compress( const SageBinaryData::AnimationChannelBase &srcCh, const std::vector<SrcFrame> &src, const SageBinaryData::W3DAnimation::CompressionSettings &settings );

	unsigned int EstimateSize() const;
	void WriteOut( Relo::Tracker &tracker, SageBinaryData::AnimationChannelTimecoded *&dst ) const;

private:
	SageBinaryData::AnimationChannelType m_Type;
	unsigned short m_Pivot;
	std::vector<SrcFrame> m_Frames;
};

class CompressedAdaptiveDelta
{
private:
	struct Frame
	{
		unsigned char m_Filter;
		char m_Values[16];
	};

	float CompressFrame( Frame &dst, int filter, float *val, float scale, float *curPrevVal, bool *excessError, float maxError, float limit );

	SageBinaryData::AnimationChannelType m_Type;
	unsigned short m_Pivot;
	float m_Scale;
	std::vector<float> m_Init;
	int m_NumBits;
	std::vector<Frame> m_Frames;
	int m_VectorLen;

public:
	static CompressedAdaptiveDelta *Compress( const SageBinaryData::AnimationChannelBase &srcCh, const std::vector<SrcFrame> &src, const SageBinaryData::W3DAnimation::CompressionSettings &settings );

	unsigned int EstimateSize() const;
	void WriteOut( Relo::Tracker &tracker, SageBinaryData::AnimationChannelDelta *&dst ) const;
};
