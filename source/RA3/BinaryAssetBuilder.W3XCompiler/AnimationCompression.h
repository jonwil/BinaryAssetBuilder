#pragma once

#include "Tracker.h"
#include "AssetTypeW3D.h"

inline void CopyReference( Relo::AssetReference<SageBinaryData::W3DHierarchy, Sage::Render::W3DHierarchyWrapper> &target, const Relo::AssetReference<SageBinaryData::W3DHierarchy, Sage::Render::W3DHierarchyWrapper> &source, Relo::Tracker &tracker )
{
	tracker.AddReference( &target, source.m_import );
}

struct SrcFrame
{
	unsigned int m_Frame;
	eastl::vector<float> m_Values;
	bool m_BinaryMove;
};

class CompressedTimecoded
{
public:
	static CompressedTimecoded *Compress( const SageBinaryData::AnimationChannelBase &srcCh, const eastl::vector<SrcFrame> &src, const SageBinaryData::W3DAnimation::CompressionSettings &settings );

	unsigned int EstimateSize() const;
	void WriteOut( Relo::Tracker &tracker, Endian::EndianHelper &helper, SageBinaryData::AnimationChannelTimecoded *&dst ) const;

private:
	SageBinaryData::AnimationChannelType m_Type;
	unsigned short m_Pivot;
	eastl::vector<SrcFrame> m_Frames;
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
	eastl::vector<float> m_Init;
	int m_NumBits;
	eastl::vector<Frame> m_Frames;
	int m_VectorLen;

public:
	static CompressedAdaptiveDelta *Compress( const SageBinaryData::AnimationChannelBase &srcCh, const eastl::vector<SrcFrame> &src, const SageBinaryData::W3DAnimation::CompressionSettings &settings );

	unsigned int EstimateSize() const;
	void WriteOut( Relo::Tracker &tracker, Endian::EndianHelper &helper, SageBinaryData::AnimationChannelDelta *&dst ) const;
};
