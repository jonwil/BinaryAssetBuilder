#include "Stdafx.h"
#include "Marshaler.h"
#include "SageBinaryData.cpp"
#include "SageBinaryDataEnums.cpp"
#include "Marshaler.cpp"
#include "SageBinaryDataMarshal.cpp"
#include "AnimationCompression.h"
#include "XmlNode.h"
#include "W3DMeshProcessor.h"
#include "Plugin.h"

using namespace System;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

namespace BinaryAssetBuilder
{
namespace W3XCompiler
{

void Plugin::Initialize( Object ^configSection, TargetPlatform platform )
{
	m_HashCode = HashProvider::GetTypeHash( GetType() );
	m_Platform = platform;
}

void Plugin::ReInitialize( Object ^configSection, TargetPlatform platform )
{
	Initialize( configSection, platform );
}

void Plugin::FinalizeTracker( Relo::Tracker &tracker, Endian::EndianHelper &helper, AssetBuffer ^buffer )
{
	Relo::Chunk chunk;
	tracker.MakeRelocatable( &chunk, helper, 0 );

	buffer->InstanceData = gcnew array<unsigned char>( chunk.InstanceDataSize );
	if ( chunk.InstanceDataSize > 0 )
	{
		pin_ptr<unsigned char> instanceData = &buffer->InstanceData[0];
		memcpy( instanceData, chunk.InstanceData, chunk.InstanceDataSize );
	}

	buffer->RelocationData = gcnew array<unsigned char>( chunk.RelocationDataSize );
	if ( chunk.RelocationDataSize > 0 )
	{
		pin_ptr<unsigned char> relocationData = &buffer->RelocationData[0];
		memcpy( relocationData, chunk.RelocationData, chunk.RelocationDataSize );
	}

	buffer->ImportsData = gcnew array<unsigned char>( chunk.ImportsDataSize );
	if ( chunk.ImportsDataSize > 0 )
	{
		pin_ptr<unsigned char> importsData = &buffer->ImportsData[0];
		memcpy( importsData, chunk.ImportsData, chunk.ImportsDataSize );
	}
}

static void CheckFrames( unsigned int first, unsigned int count, unsigned int numFrames )
{
	if ( first > numFrames || count > numFrames - first )
		throw gcnew BinaryAssetBuilderException( ErrorCode::XmlFormattingError, "An animation channel has frames {0} to {1}, but the animation only has {2} frames.", first, first + count - 1, numFrames );
}

AssetBuffer ^Plugin::HandleAnimation( InstanceDeclaration ^declaration )
{
	AssetBuffer ^buffer;
	SageBinaryData::W3DAnimation *animation;
	Relo::Tracker tracker( &animation );
	bool isBigEndian = m_Platform == TargetPlatform::Win32 ? false : true;
	SageBinaryData::W3DAnimationRuntime *runtime;
	Relo::Tracker runtimeTracker( &runtime );
	Endian::EndianHelper helper( isBigEndian );

	Marshaler::NodeHolder holder( new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager ) );
	Marshaler::Marshal( holder.GetNode(), *animation, tracker );

	SageBinaryData::W3DAnimation::CompressionSettings settings;
	if ( animation->m_CompressionSettings )
	{
		settings = *animation->m_CompressionSettings;
	}
	else
	{
		switch ( m_Platform )
		{
		case TargetPlatform::Win32:
			settings.m_MaxTranslationError = 0.002f;
			settings.m_MaxRotationError = 0.003f;
			settings.m_MaxVisibilityError = 0.01f;
			settings.m_MaxAdaptiveDeltaError = 0.001f;
			settings.m_ForceReductionRate = 1.0f;
			settings.m_AllowTimeCoded = true;
			settings.m_AllowAdaptiveDelta = true;
			break;
		case TargetPlatform::Xbox360:
			settings.m_MaxTranslationError = 0.002f;
			settings.m_MaxRotationError = 0.003f;
			settings.m_MaxVisibilityError = 0.01f;
			settings.m_MaxAdaptiveDeltaError = 0.001f;
			settings.m_ForceReductionRate = 1.0f;
			settings.m_AllowTimeCoded = true;
			settings.m_AllowAdaptiveDelta = true;
			break;
		case TargetPlatform::PlayStation3:
			settings.m_MaxTranslationError = 0.002f;
			settings.m_MaxRotationError = 0.003f;
			settings.m_MaxVisibilityError = 0.01f;
			settings.m_MaxAdaptiveDeltaError = 0.001f;
			settings.m_ForceReductionRate = 1.0f;
			settings.m_AllowTimeCoded = true;
			settings.m_AllowAdaptiveDelta = true;
			break;
		default:
			throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: unknown platform {0}", m_Platform );
		}
	}

	if ( !settings.m_AllowAdaptiveDelta && !settings.m_AllowTimeCoded )
	{
		settings.m_AllowTimeCoded = true;
		settings.m_MaxTranslationError = 0.0f;
		settings.m_MaxRotationError = 0.0f;
		settings.m_MaxVisibilityError = 0.0f;
		settings.m_ForceReductionRate = 1.0f;
	}

	// Without a hierarchy there is no reference to import.
	if ( declaration->ReferencedInstances->Count > 0 )
		CopyReference( runtime->m_Hierarchy, animation->m_Hierarchy, runtimeTracker );
	runtime->m_NumFrames = helper.EndianToPlatform( animation->m_NumFrames );
	runtime->m_FrameRate = helper.EndianToPlatform( animation->m_FrameRate );
	runtimeTracker.Push( &runtime->m_Channels.m_items, animation->m_Channels.m_count );
	runtime->m_Channels.m_count = helper.EndianToPlatform( animation->m_Channels.m_count );

	for ( unsigned int i = 0; i < animation->m_Channels.Count(); i++ )
	{
		SageBinaryData::AnimationChannelBase *channel = animation->m_Channels.m_items[i];
		eastl::vector<SrcFrame> frames;
		switch ( channel->m_typeId )
		{
		case SageBinaryData::AnimationChannelScalar::TypeId:
			{
				SageBinaryData::AnimationChannelScalar *scalar = (SageBinaryData::AnimationChannelScalar *)channel;
				SrcFrame frame;
				frame.m_Frame = 0;
				switch ( channel->m_Type )
				{
				case SageBinaryData::AnimationChannelType_Visibility:
					frame.m_Values.push_back( 1.0f );
					break;
				case SageBinaryData::AnimationChannelType_XTranslation:
				case SageBinaryData::AnimationChannelType_YTranslation:
				case SageBinaryData::AnimationChannelType_ZTranslation:
					frame.m_Values.push_back( 0.0f );
					break;
				default:
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: unknown animation channel usage {0}", (int)channel->m_Type );
				}
				frame.m_BinaryMove = false;
				frames.resize( animation->m_NumFrames, frame );
				for ( unsigned int f = 0; f < animation->m_NumFrames; f++ )
				{
					frames[f].m_Frame = f;
				}
				CheckFrames( channel->m_FirstFrame, scalar->m_Frame.Count(), animation->m_NumFrames );
				for ( unsigned int k = 0; k < scalar->m_Frame.Count(); k++ )
				{
					SageBinaryData::AnimationChannelScalar::Frame *src = &scalar->m_Frame.m_items[k];
					frames[k + channel->m_FirstFrame].m_Values[0] = src->m_value;
					frames[k + channel->m_FirstFrame].m_BinaryMove = src->m_BinaryMove;
				}
			}
			break;
		case SageBinaryData::AnimationChannelQuaternion::TypeId:
			{
				SageBinaryData::AnimationChannelQuaternion *quaternion = (SageBinaryData::AnimationChannelQuaternion *)channel;
				SrcFrame frame;
				frame.m_Frame = 0;
				frame.m_Values.push_back( 0.0f );
				frame.m_Values.push_back( 0.0f );
				frame.m_Values.push_back( 0.0f );
				frame.m_Values.push_back( 1.0f );
				frame.m_BinaryMove = false;
				frames.resize( animation->m_NumFrames, frame );
				for ( unsigned int f = 0; f < animation->m_NumFrames; f++ )
				{
					frames[f].m_Frame = f;
				}
				CheckFrames( channel->m_FirstFrame, quaternion->m_Frame.Count(), animation->m_NumFrames );
				for ( unsigned int k = 0; k < quaternion->m_Frame.Count(); k++ )
				{
					SageBinaryData::AnimationChannelQuaternion::Frame *src = &quaternion->m_Frame.m_items[k];
					frames[k + channel->m_FirstFrame].m_Values[0] = src->x;
					frames[k + channel->m_FirstFrame].m_Values[1] = src->y;
					frames[k + channel->m_FirstFrame].m_Values[2] = src->z;
					frames[k + channel->m_FirstFrame].m_Values[3] = src->w;
					frames[k + channel->m_FirstFrame].m_BinaryMove = src->m_BinaryMove;
				}
			}
			break;
		default:
			throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: unknown animation channel type {0}", channel->m_typeId );
		}

		CompressedTimecoded *timecoded = NULL;
		CompressedAdaptiveDelta *adaptiveDelta = NULL;
		if ( settings.m_AllowAdaptiveDelta )
			adaptiveDelta = CompressedAdaptiveDelta::Compress( *channel, frames, settings );
		if ( animation->m_NumFrames > 0x8000 )
		{
			// A time code has 15 bits for the frame.
			if ( !adaptiveDelta )
				throw gcnew BinaryAssetBuilderException( ErrorCode::XmlFormattingError, "Animation {0} has {1} frames. Above 32768 every channel needs adaptive delta compression, which cannot hold binary movements.", declaration, animation->m_NumFrames );
		}
		else if ( !adaptiveDelta || settings.m_AllowTimeCoded )
			timecoded = CompressedTimecoded::Compress( *channel, frames, settings );
		if ( adaptiveDelta && ( !timecoded || timecoded->EstimateSize() >= adaptiveDelta->EstimateSize() ) )
			adaptiveDelta->WriteOut( runtimeTracker, helper, (SageBinaryData::AnimationChannelDelta *&)runtime->m_Channels.m_items[i] );
		else
			timecoded->WriteOut( runtimeTracker, helper, (SageBinaryData::AnimationChannelTimecoded *&)runtime->m_Channels.m_items[i] );
		delete timecoded;
		delete adaptiveDelta;
	}
	runtimeTracker.Pop();

	buffer = gcnew AssetBuffer();
	FinalizeTracker( runtimeTracker, helper, buffer );
	return buffer;
}

AssetBuffer ^Plugin::HandleMesh( InstanceDeclaration ^declaration )
{
	AssetBuffer ^buffer;
	bool isBigEndian = m_Platform == TargetPlatform::Win32 ? false : true;
	Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
	Marshaler::NodeHolder holder( node );
	SageBinaryData::W3DMesh *mesh;
	Relo::Tracker tracker( &mesh );
	Endian::EndianHelper helper( isBigEndian );
	if ( node )
	{
		SageBinaryData::W3DMeshPipelineVertexData *pipelineData = NULL;
		Relo::Tracker pipelineTracker( &pipelineData );
		Marshaler::Marshal( node, *pipelineData, pipelineTracker );
		Marshaler::Marshal( node, *mesh, tracker );
		Marshaler::EndianCorrect( *mesh, helper );
		tracker.Push( &mesh->m_VertexData );
		W3DMeshProcessor::BuildVertexData( *pipelineData, *mesh->m_VertexData, tracker, helper, m_Platform );
		tracker.Pop();
	}
	buffer = gcnew AssetBuffer();
	FinalizeTracker( tracker, helper, buffer );
	return buffer;
}

AssetBuffer ^Plugin::ProcessInstance( InstanceDeclaration ^declaration )
{
	switch ( declaration->Handle->TypeId )
	{
	case SageBinaryData::W3DMesh::TypeId:
		return HandleMesh( declaration );
	case SageBinaryData::W3DAnimation::TypeId:
		return HandleAnimation( declaration );
	}
	Console::WriteLine( "Warning: Couldn't process {0}. No matching handler found.", declaration );
	return nullptr;
}

unsigned int Plugin::GetAllTypesHash()
{
	return SageBinaryData::AllTypesHash;
}

unsigned int Plugin::GetVersionNumber()
{
	unsigned int version = 0;
	if ( m_Platform == TargetPlatform::Xbox360 )
		version = W3XPluginVersion_Xenon;
	else if ( m_Platform == TargetPlatform::Win32 )
		version = W3XPluginVersion_PC;
	else if ( m_Platform == TargetPlatform::PlayStation3 )
		version = W3XPluginVersion_PS3;
	return version;
}

ExtendedTypeInformation ^Plugin::GetExtendedTypeInformation( unsigned int typeId )
{
	ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
	information->HasCustomData = false;
	information->TypeId = typeId;
	switch ( typeId )
	{
	case SageBinaryData::W3DMesh::TypeId:
		information->ProcessingHash = GetVersionNumber() ^ SageBinaryData::W3DMesh::TypeHash;
		information->TypeHash = SageBinaryData::W3DMesh::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::W3DMesh::TypeName );
		break;
	case SageBinaryData::W3DAnimation::TypeId:
		information->ProcessingHash = GetVersionNumber() ^ SageBinaryData::W3DAnimationRuntime::TypeHash;
		information->TypeHash = SageBinaryData::W3DAnimation::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::W3DAnimation::TypeName );
		break;
	}
	return information;
}

}
}
