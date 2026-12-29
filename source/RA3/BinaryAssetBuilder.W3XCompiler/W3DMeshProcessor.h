#pragma once

#include "AssetTypeW3D.h"

#define ASSERT_THROW( condition ) if ( !( condition ) ) throw gcnew BinaryAssetBuilder::BinaryAssetBuilderException( BinaryAssetBuilder::ErrorCode::InternalError, "Assert failed: " #condition )

namespace W3DMeshProcessor
{

void BuildVertexData( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData, W3DMeshVertexData &outputData, Relo::Tracker &tracker, Endian::EndianHelper &endian, BinaryAssetBuilder::Core::TargetPlatform platform );

}
