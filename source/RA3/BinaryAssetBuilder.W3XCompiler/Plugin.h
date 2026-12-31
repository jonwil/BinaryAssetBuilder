#pragma once

namespace BinaryAssetBuilder
{
namespace W3XCompiler
{

public ref class Plugin : public BinaryAssetBuilder::Core::IConcurrentAssetBuilderPlugin
{
private:
	unsigned int m_HashCode;
	BinaryAssetBuilder::Core::TargetPlatform m_Platform;
#ifdef GAME_TT
	static const unsigned int W3XPluginVersion_PC = 9;
#else
	static const unsigned int W3XPluginVersion_PC = 8;
#endif
	static const unsigned int W3XPluginVersion_Xenon = 9;
	static const unsigned int W3XPluginVersion_PS3 = 11;

	// An animation that has been read. Its channels are compressed later, in another thread.
	ref class AnimationCompletion : public BinaryAssetBuilder::Core::AssetCompletion
	{
	private:
		// Nine hours. The memory for many more would run out.
		literal unsigned int MaximumFrames = 1000000;

		Plugin ^m_Plugin;
		BinaryAssetBuilder::Core::InstanceDeclaration ^m_Declaration;
		BinaryAssetBuilder::Core::AssetBuffer ^m_Buffer;
		Relo::Tracker *m_Tracker;
		SageBinaryData::W3DAnimation *m_Animation;
		bool m_HasHierarchy;

	public:
		AnimationCompletion( Plugin ^plugin, BinaryAssetBuilder::Core::InstanceDeclaration ^declaration, BinaryAssetBuilder::Core::AssetBuffer ^buffer ) :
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
			m_Tracker = new Relo::Tracker( &animation );
			Marshaler::NodeHolder holder( new Node( m_Declaration->Node->CreateNavigator(), m_Declaration->Document->NamespaceManager ) );
			Marshaler::Marshal( holder.GetNode(), *animation, *m_Tracker );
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

	void CompressAnimation( SageBinaryData::W3DAnimation &animation, bool hasHierarchy, BinaryAssetBuilder::Core::InstanceDeclaration ^declaration, BinaryAssetBuilder::Core::AssetBuffer ^buffer );

public:
	Plugin() : m_HashCode( 0 ), m_Platform( BinaryAssetBuilder::Core::TargetPlatform::Win32 )
	{
	}

	~Plugin()
	{
	}

	!Plugin()
	{
	}

	virtual void Initialize( System::Object ^configSection, BinaryAssetBuilder::Core::TargetPlatform platform );
	void FinalizeTracker( Relo::Tracker &tracker, Endian::EndianHelper &helper, BinaryAssetBuilder::Core::AssetBuffer ^buffer );
	BinaryAssetBuilder::Core::AssetBuffer ^HandleAnimation( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	BinaryAssetBuilder::Core::AssetBuffer ^HandleMesh( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	virtual BinaryAssetBuilder::Core::AssetBuffer ^ProcessInstance( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	virtual unsigned int GetAllTypesHash();
	unsigned int GetVersionNumber();
	virtual BinaryAssetBuilder::Core::ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId );
};

}
}
