#pragma once

using namespace System;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

namespace BinaryAssetBuilder
{
namespace W3XCompiler
{

public ref class Plugin : public BinaryAssetBuilder::Core::IConcurrentAssetBuilderPlugin
{
public:
	Plugin() : m_HashCode( 0 ), m_Platform( BinaryAssetBuilder::Core::TargetPlatform::Win32 )
	{
	}

	~Plugin()
	{
		this->!Plugin();
	}

	!Plugin()
	{
	}

	virtual void Initialize( Object ^configSection, TargetPlatform platform )
	{
		m_HashCode = HashProvider::GetTypeHash( GetType() );
		m_Platform = platform;
	}

	void FinalizeTracker( Relo::Tracker &tracker, AssetBuffer ^buffer )
	{
		Relo::Chunk chunk;
		tracker.MakeRelocatable( &chunk );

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

private:
	// An animation that has been read. Its channels are compressed later, in another thread.
	ref class AnimationCompletion : public AssetCompletion
	{
	private:
		// Nine hours. The memory for many more would run out.
		literal unsigned int MaximumFrames = 1000000;

		Plugin ^m_Plugin;
		InstanceDeclaration ^m_Declaration;
		AssetBuffer ^m_Buffer;
		Relo::Tracker *m_Tracker;
		SageBinaryData::W3DAnimation *m_Animation;
		bool m_HasHierarchy;

	public:
		AnimationCompletion( Plugin ^plugin, InstanceDeclaration ^declaration, AssetBuffer ^buffer ) :
			m_Plugin( plugin ),
			m_Declaration( declaration ),
			m_Buffer( buffer )
		{
		}

		~AnimationCompletion()
		{
			this->!AnimationCompletion();
		}

		!AnimationCompletion()
		{
			delete m_Tracker;
			m_Tracker = NULL;
		}

		void Read()
		{
			SageBinaryData::W3DAnimation *animation;
			m_Tracker = new Relo::Tracker( &animation, false );
			Marshaler::INode *node = new Node( m_Declaration->Node->CreateNavigator(), m_Declaration->Document->NamespaceManager );
			Marshaler::Marshal( node, *animation, *m_Tracker );
			m_Animation = animation;
			// Without a hierarchy there is no reference to import.
			m_HasHierarchy = m_Declaration->ReferencedInstances->Count > 0;
			if ( animation->m_NumFrames > MaximumFrames )
				throw gcnew BinaryAssetBuilderException( ErrorCode::XmlFormattingError, "Animation {0} has {1} frames. There can be {2} at most.", m_Declaration, animation->m_NumFrames, MaximumFrames );
			// The channels as they were read, and the frames of one with their lists of values.
			MemorySize = animation->m_NumFrames * 20ll * animation->m_Channels.Count();
			WorkingMemorySize = animation->m_NumFrames * 256ll;
		}

		virtual void Run() override
		{
			m_Plugin->CompressAnimation( *m_Animation, m_HasHierarchy, m_Declaration, m_Buffer );
		}
	};

	static void CheckFrames( unsigned int first, unsigned int count, unsigned int numFrames )
	{
		if ( first > numFrames || count > numFrames - first )
			throw gcnew BinaryAssetBuilderException( ErrorCode::XmlFormattingError, "An animation channel has frames {0} to {1}, but the animation only has {2} frames.", first, first + count - 1, numFrames );
	}

	void CompressAnimation( SageBinaryData::W3DAnimation &animation, bool hasHierarchy, InstanceDeclaration ^declaration, AssetBuffer ^buffer )
	{
		bool isBigEndian = m_Platform == TargetPlatform::Xbox360;
		SageBinaryData::W3DAnimationRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime, isBigEndian );

		SageBinaryData::W3DAnimation::CompressionSettings settings;
		if ( animation.m_CompressionSettings )
		{
			settings = *animation.m_CompressionSettings;
		}
		else
		{
			switch ( m_Platform )
			{
			case TargetPlatform::Xbox360:
				settings.m_MaxTranslationError = 0.002f;
				settings.m_MaxRotationError = 0.003f;
				settings.m_MaxVisibilityError = 0.01f;
				settings.m_MaxAdaptiveDeltaError = 0.001f;
				settings.m_ForceReductionRate = 1.0f;
				settings.m_AllowTimeCoded = true;
				settings.m_AllowAdaptiveDelta = true;
				break;
			case TargetPlatform::Win32:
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

		if ( hasHierarchy )
			runtimeTracker.CopyReference( runtime->m_Hierarchy, animation.m_Hierarchy );
		runtime->m_NumFrames = runtimeTracker.ByteSwapped( animation.m_NumFrames );
		runtime->m_FrameRate = runtimeTracker.ByteSwapped( animation.m_FrameRate );
		runtimeTracker.Push( &runtime->m_Channels.m_items, animation.m_Channels.m_count );
		runtime->m_Channels.m_count = runtimeTracker.ByteSwapped( animation.m_Channels.m_count );

		for ( unsigned int i = 0; i < animation.m_Channels.Count(); i++ )
		{
			SageBinaryData::AnimationChannelBase *channel = animation.m_Channels.m_items[i];
			std::vector<SrcFrame> frames;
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
					frames.resize( animation.m_NumFrames, frame );
					for ( unsigned int f = 0; f < animation.m_NumFrames; f++ )
					{
						frames[f].m_Frame = f;
					}
					CheckFrames( channel->m_FirstFrame, scalar->m_Frame.Count(), animation.m_NumFrames );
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
					frames.resize( animation.m_NumFrames, frame );
					for ( unsigned int f = 0; f < animation.m_NumFrames; f++ )
					{
						frames[f].m_Frame = f;
					}
					CheckFrames( channel->m_FirstFrame, quaternion->m_Frame.Count(), animation.m_NumFrames );
					for ( unsigned int k = 0; k < quaternion->m_Frame.Count(); k++ )
					{
						SageBinaryData::AnimationChannelQuaternion::Frame *src = &quaternion->m_Frame.m_items[k];
						frames[k + channel->m_FirstFrame].m_Values[0] = src->X;
						frames[k + channel->m_FirstFrame].m_Values[1] = src->Y;
						frames[k + channel->m_FirstFrame].m_Values[2] = src->Z;
						frames[k + channel->m_FirstFrame].m_Values[3] = src->W;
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
			if ( animation.m_NumFrames > 0x8000 )
			{
				// A time code has 15 bits for the frame.
				if ( !adaptiveDelta )
					throw gcnew BinaryAssetBuilderException( ErrorCode::XmlFormattingError, "Animation {0} has {1} frames. Above 32768 every channel needs adaptive delta compression, which cannot hold binary movements.", declaration, animation.m_NumFrames );
			}
			else if ( !adaptiveDelta || settings.m_AllowTimeCoded )
				timecoded = CompressedTimecoded::Compress( *channel, frames, settings );
			if ( !adaptiveDelta || timecoded && timecoded->EstimateSize() < adaptiveDelta->EstimateSize() )
				timecoded->WriteOut( runtimeTracker, (SageBinaryData::AnimationChannelTimecoded *&)runtime->m_Channels.m_items[i] );
			else
				adaptiveDelta->WriteOut( runtimeTracker, (SageBinaryData::AnimationChannelDelta *&)runtime->m_Channels.m_items[i] );
			delete timecoded;
			delete adaptiveDelta;
		}
		runtimeTracker.Pop();

		FinalizeTracker( runtimeTracker, buffer );
	}

public:
	virtual AssetBuffer ^ProcessInstance( InstanceDeclaration ^declaration )
	{
		if ( declaration->Handle->TypeId != SageBinaryData::W3DAnimation::TypeId )
		{
			Tracer::WriteLine( "Warning: Couldn't process {0}. No matching handler found.", declaration );
			return nullptr;
		}

		AssetBuffer ^buffer = gcnew AssetBuffer();
		AnimationCompletion ^completion = gcnew AnimationCompletion( this, declaration, buffer );
		completion->Read();
		buffer->Completion = completion;
		return buffer;
	}

	virtual unsigned int GetAllTypesHash()
	{
		return SageBinaryData::AllTypesHash;
	}

	virtual ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId )
	{
		ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
		information->HasCustomData = false;
		information->TypeId = typeId;
		switch ( typeId )
		{
		case SageBinaryData::W3DAnimation::TypeId:
			information->ProcessingHash = W3XPluginVersion ^ SageBinaryData::W3DAnimationRuntime::TypeHash;
			information->TypeHash = SageBinaryData::W3DAnimation::TypeHash;
			information->TypeName = gcnew String( SageBinaryData::W3DAnimation::TypeName );
			break;
		}
		return information;
	}

private:
	unsigned int m_HashCode;
	BinaryAssetBuilder::Core::TargetPlatform m_Platform;
	static const unsigned int W3XPluginVersion = 8;
};

}
}
