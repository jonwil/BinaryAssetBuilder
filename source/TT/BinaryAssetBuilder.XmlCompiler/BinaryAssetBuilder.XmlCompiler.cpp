#include "Stdafx.h"
#include "Marshaler.h"
#include "SageBinaryData.cpp"
#include "SageBinaryDataEnums.cpp"
#include "Marshaler.cpp"
#include "SageBinaryDataMarshal.cpp"

namespace Marshaler
{

void Marshal( const char *text, SageBinaryData::AudioFileRuntime &runtimeData, Relo::Tracker &tracker )
{
}

void Marshal( const char *text, SageBinaryData::PathMusicMapRuntime &runtimeData, Relo::Tracker &tracker )
{
}

void Marshal( const char *text, SageBinaryData::AudioMixerRuntime &runtimeData, Relo::Tracker &tracker )
{
}

}

#include "XmlNode.h"
#include "Plugin.h"

using namespace System;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

namespace BinaryAssetBuilder
{
namespace XmlCompiler
{

void Plugin::Initialize( Object ^configSection, TargetPlatform platform )
{
	_Platform = platform;
}

void Plugin::ReInitialize( Object ^configSection, TargetPlatform platform )
{
	Initialize( configSection, platform );
}

void Plugin::FinalizeTracker( Relo::Tracker &tracker, Endian::EndianHelper &endian, AssetBuffer ^buffer )
{
	Relo::Chunk chunk;
	tracker.MakeRelocatable( &chunk, endian, 0 );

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

template< typename T >
void Plugin::HandleType( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
{
	bool isBigEndian = _Platform == TargetPlatform::Win32 ? false : true;
	Marshaler::NodeHolder holder( new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager ) );
	T *object;
	Relo::Tracker tracker( &object );
	Marshaler::Marshal( holder.GetNode(), *object, tracker );
	Endian::EndianHelper endian( isBigEndian );
	Marshaler::EndianCorrect( *object, endian );
	FinalizeTracker( tracker, endian, buffer );
}

AssetBuffer ^Plugin::ProcessInstance( InstanceDeclaration ^declaration )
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

unsigned int Plugin::GetAllTypesHash()
{
	return SageBinaryData::AllTypesHash;
}

unsigned int Plugin::GetVersionNumber()
{
	unsigned int version = XmlCompilerVersion;
	if ( _Platform == TargetPlatform::PlayStation3 )
		version += PlayStation3Version;
	else if ( _Platform == TargetPlatform::Xbox360 )
		version += Xbox360Version;
	else if ( _Platform == TargetPlatform::Win32 )
		version += Win32Version;
	return version;
}

ExtendedTypeInformation ^Plugin::GetExtendedTypeInformation( unsigned int typeId )
{
	ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
	information->HasCustomData = false;
	information->TypeId = typeId;
	unsigned int version = GetVersionNumber();
	switch ( typeId )
	{
#include "SageBinaryDataTypeInformation.inl"
	}
	return information;
}

}
}
