#include "W3DMeshProcessor.h"
#include "AssetTypeW3DMarshal.cpp"

namespace Marshaler
{

void Marshal( INode *node, SageBinaryData::W3DMeshMarshalerHelper &object, Relo::Tracker &tracker )
{
	if ( !node )
		return;
	SageBinaryData::W3DMeshPipelineVertexData *pipelineData = NULL;
	Relo::Tracker pipelineTracker( &pipelineData, false );
	SageBinaryData::W3DMeshPipelineVertexData &vertexData = *pipelineData;
	Relo::Tracker &vertexTracker = pipelineTracker;
	Marshal( node->GetChildNodes( "Vertices" ), vertexData.m_Vertices, vertexTracker );
	Marshal( node->GetChildNodes( "Normals" ), vertexData.m_Normals, vertexTracker );
	Marshal( node->GetChildNode( "Tangents", NULL ), vertexData.m_Tangents, vertexTracker );
	Marshal( node->GetChildNode( "Binormals", NULL ), vertexData.m_Binormals, vertexTracker );
	Marshal( node->GetChildNode( "VertexColors", NULL ), vertexData.m_VertexColors, vertexTracker );
	Marshal( node->GetChildNodes( "TexCoords" ), vertexData.m_TexCoords, vertexTracker );
	Marshal( node->GetChildNodes( "BoneInfluences" ), vertexData.m_BoneInfluences, vertexTracker );
	Marshal( node->GetChildNode( "ShadeIndices", NULL ), vertexData.m_ShadeIndices, vertexTracker );
	tracker.Push( &object.m_VertexData );
	W3DMeshProcessor::BuildVertexData( *pipelineData, *object.m_VertexData, tracker );
	tracker.Pop();
	Marshal( node, (SageBinaryData::BaseRenderAssetType &)object, tracker );
}

}
