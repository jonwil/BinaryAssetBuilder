#pragma once

namespace BinaryAssetBuilder
{
namespace Tokenizer
{

public ref class Plugin : public BinaryAssetBuilder::Core::IAssetBuilderPlugin
{
private:
	static BinaryAssetBuilder::Core::Tracer ^_Tracer = BinaryAssetBuilder::Core::Tracer::GetTracer( "Tokenizer", "Tokenizes XML data into binary data structures." );
	static const int TokenizerVersion = 4100;
	static const int PlayStation3Version = 2;
	static const int Xbox360Version = 1;
	static const int Win32Version = 0;
	BinaryAssetBuilder::Core::TargetPlatform _Platform;

public:
	virtual void Initialize( System::Object ^configSection, BinaryAssetBuilder::Core::TargetPlatform platform );
	virtual void ReInitialize( System::Object ^configSection, BinaryAssetBuilder::Core::TargetPlatform platform );
	template< typename T > void HandleType( gcroot<BinaryAssetBuilder::Core::InstanceDeclaration ^> declaration, gcroot<BinaryAssetBuilder::Core::AssetBuffer ^> buffer );
	virtual BinaryAssetBuilder::Core::AssetBuffer ^ProcessInstance( BinaryAssetBuilder::Core::InstanceDeclaration ^declaration );
	virtual unsigned int GetAllTypesHash();
	virtual unsigned int GetVersionNumber();
	virtual BinaryAssetBuilder::Core::ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId );
};

}
}
