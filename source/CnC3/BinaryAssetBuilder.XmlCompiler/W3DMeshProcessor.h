#pragma once

#include "Tracker.h"
#include "AssetTypeW3D.h"

#define ASSERT_THROW( condition ) if ( !( condition ) ) throw gcnew BinaryAssetBuilder::BinaryAssetBuilderException( BinaryAssetBuilder::ErrorCode::InternalError, "Assert failed: " #condition )

namespace W3DMeshProcessor
{

enum UsageType
{
	UsageType_Position,
	UsageType_Normal,
	UsageType_Tangent,
	UsageType_Binormal,
	UsageType_TexCoord,
	UsageType_Color,
	UsageType_BlendWeight,
	UsageType_BlendIndices
};

struct DataMapping
{
	DataMapping( UsageType usageType, int usageIndex, void *srcData, int srcDeltaToNextElement ) :
		m_UsageType( usageType ),
		m_UsageIndex( usageIndex ),
		m_SrcData( srcData ),
		m_SrcDeltaToNextElement( srcDeltaToNextElement ),
		m_Offset( 0 )
	{
	}

	UsageType m_UsageType;
	int m_UsageIndex;
	void *m_SrcData;
	int m_SrcDeltaToNextElement;
	int m_Offset;
};

void BuildVertexData( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData, W3DMeshVertexData &outputData, Relo::Tracker &tracker );
void BuildVertexDeclaration_Xenon( const std::vector<DataMapping> &mappings, Relo::List<unsigned char> &declaration, Relo::Tracker &tracker );

}
