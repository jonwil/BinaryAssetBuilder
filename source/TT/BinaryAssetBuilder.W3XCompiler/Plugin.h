#pragma once

namespace BinaryAssetBuilder
{
namespace W3XCompiler
{

public ref class Plugin : public BinaryAssetBuilder::Core::IAssetBuilderPlugin
{
private:
	unsigned int m_HashCode;
	BinaryAssetBuilder::Core::TargetPlatform m_Platform;
	static const unsigned int W3XPluginVersion_PC = 9;
	static const unsigned int W3XPluginVersion_Xenon = 9;
	static const unsigned int W3XPluginVersion_PS3 = 11;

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
	virtual void ReInitialize( System::Object ^configSection, BinaryAssetBuilder::Core::TargetPlatform platform );
	void FinalizeTracker( Relo::Tracker &tracker, Endian::EndianHelper &helper, BinaryAssetBuilder::Core::AssetBuffer ^buffer );
	BinaryAssetBuilder::Core::AssetBuffer ^HandleAnimation( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	BinaryAssetBuilder::Core::AssetBuffer ^HandleMesh( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	virtual BinaryAssetBuilder::Core::AssetBuffer ^ProcessInstance( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	virtual unsigned int GetAllTypesHash();
	virtual unsigned int GetVersionNumber();
	virtual BinaryAssetBuilder::Core::ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId );
};

}
}
