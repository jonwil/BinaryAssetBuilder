#include "Stdafx.h"
#include "Marshaler.h"
#include "SageBinaryData.cpp"
#include "SageBinaryDataEnums.cpp"
#include "Marshaler.cpp"
#include "SageBinaryDataMarshal.cpp"
#include "Tokenizer.h"
#include "XmlNode.h"
#include "Plugin.h"

using namespace System;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

namespace BinaryAssetBuilder
{
namespace Tokenizer
{

void Plugin::Initialize( Object ^configSection, TargetPlatform platform )
{
	_Platform = platform;
}

void Plugin::ReInitialize( Object ^configSection, TargetPlatform platform )
{
	Initialize( configSection, platform );
}

template< typename T >
void Plugin::HandleType( gcroot<InstanceDeclaration ^> declaration, gcroot<AssetBuffer ^> buffer )
{
	bool isBigEndian = _Platform == TargetPlatform::Win32 ? false : true;
	Marshaler::NodeHolder holder( new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager ) );
	T *object;
	Relo::Tracker tracker( &object );
	Relo::Tracker tokenTracker;
	Marshaler::Marshal( holder.GetNode(), *object, tracker );
	void *table;
	::Tokenizer::Tokenize( table, *object, tokenTracker );
	Endian::EndianHelper endian( isBigEndian );
	Marshaler::EndianCorrect( *object, endian );

	Relo::Chunk tokenChunk;
	tokenTracker.MakeRelocatable( &tokenChunk, endian, 0 );
	tokenTracker.FixupMemberOffsets( tracker, tokenChunk, endian );
	Relo::Chunk chunk;
	tracker.MakeRelocatable( &chunk, endian, tokenChunk.InstanceDataSize );

	buffer->InstanceData = gcnew array<unsigned char>( chunk.InstanceDataSize + tokenChunk.InstanceDataSize );
	if ( tokenChunk.InstanceDataSize > 0 )
	{
		Tokenized::ProcTableElement *end = (Tokenized::ProcTableElement *)tokenChunk.InstanceData + tokenChunk.InstanceDataSize / sizeof( Tokenized::ProcTableElement );
		for ( Tokenized::ProcTableElement *element = (Tokenized::ProcTableElement *)tokenChunk.InstanceData; element != end; ++element )
		{
			if ( isBigEndian )
			{
				endian.ByteSwap32( element->m_Type );
				endian.ByteSwap32( element->m_Name );
			}
		}
		pin_ptr<unsigned char> tokenData = &buffer->InstanceData[0];
		memcpy( tokenData, tokenChunk.InstanceData, tokenChunk.InstanceDataSize );
	}
	if ( chunk.InstanceDataSize > 0 )
	{
		pin_ptr<unsigned char> instanceData = &buffer->InstanceData[tokenChunk.InstanceDataSize];
		memcpy( instanceData, chunk.InstanceData, chunk.InstanceDataSize );
	}

	buffer->RelocationData = gcnew array<unsigned char>( chunk.RelocationDataSize );
	if ( chunk.RelocationDataSize > 0 )
	{
		pin_ptr<unsigned char> relocationData = &buffer->RelocationData[0];
		memcpy( relocationData, chunk.RelocationData, chunk.RelocationDataSize );
	}

	buffer->ImportsData = gcnew array<unsigned char>( 0 );
}

AssetBuffer ^Plugin::ProcessInstance( InstanceDeclaration ^declaration )
{
	AssetBuffer ^buffer = gcnew AssetBuffer();
	switch ( declaration->Handle->TypeId )
	{
#include "SageBinaryDataProcessInstance.inl"
	default:
		return nullptr;
	}
	return buffer;
}

unsigned int Plugin::GetAllTypesHash()
{
	return SageBinaryData::AllTypesHash;
}

unsigned int Plugin::GetVersionNumber()
{
	unsigned int version = TokenizerVersion;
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
	information->Tokenized = true;
	unsigned int version = GetVersionNumber();
	switch ( typeId )
	{
#include "SageBinaryDataTypeInformation.inl"
	}
	return information;
}

}
}
