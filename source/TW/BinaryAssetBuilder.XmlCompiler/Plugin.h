#pragma once

using namespace System;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

namespace BinaryAssetBuilder
{
namespace XmlCompiler
{

public ref class Plugin : public BinaryAssetBuilder::Core::IAssetBuilderPlugin
{
private:
	static BinaryAssetBuilder::Core::Tracer ^_Tracer = BinaryAssetBuilder::Core::Tracer::GetTracer( "XmlCompiler", "Marshals XML data into binary data structures." );
	static const int XmlCompilerVersion = 1;
	static const int Xbox360Version = 2;
	static const int Win32Version = 0;
	BinaryAssetBuilder::Core::TargetPlatform _Platform;

public:
	virtual void Initialize( Object ^configSection, TargetPlatform platform )
	{
		_Platform = platform;
	}

	template< typename T >
	void HandleType( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
	{
		bool isBigEndian = _Platform == TargetPlatform::Xbox360;
		Marshaler::INode *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		T *object;
		Relo::Tracker tracker( &object, isBigEndian );
		Marshaler::Marshal( node, *object, tracker );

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

	virtual AssetBuffer ^ProcessInstance( InstanceDeclaration ^declaration )
	{
		AssetBuffer ^buffer = gcnew AssetBuffer();
		ClearSets();
		switch ( declaration->Handle->TypeId )
		{
#include "SageBinaryDataProcessInstance.inl"
		default:
			return nullptr;
		}
		if ( !AllSetsEmpty() )
			_Tracer->TraceError( "XmlCompiler appears to leak memory.\n  Document: {0}\n  Instance: {1}\n", declaration->Document->SourcePath, declaration->Handle );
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
		unsigned int version = XmlCompilerVersion;
		if ( _Platform == TargetPlatform::Xbox360 )
			version += Xbox360Version;
		else if ( _Platform == TargetPlatform::Win32 )
			version += Win32Version;
		switch ( typeId )
		{
#include "SageBinaryDataTypeInformation.inl"
		}
		return information;
	}
};

}
}
