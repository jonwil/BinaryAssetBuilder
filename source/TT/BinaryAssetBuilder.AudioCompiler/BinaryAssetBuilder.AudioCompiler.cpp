#include "Stdafx.h"

#include <coreallocator/icoreallocator_interface.h>
#include <PPMalloc/EAGeneralAllocator.h>
#include <fstream>
#include <string>
#include "XmlNode.h"
#include <rw/audio/core/system.h>
#include <rw/audio/core/decoderregistry.h>
#include <rw/audio/core/encoderregistry.h>
#include <rw/audio/core/encealayer32.h>
#include <gstream.h>
#include <simex.h>
#include "Marshaler.h"
#include "SageBinaryData.cpp"
#include "SageBinaryDataEnums.cpp"
#include "Marshaler.cpp"
#include "SageBinaryDataMarshal.cpp"
#include "Plugin.h"

namespace BinaryAssetBuilder
{
namespace AudioCompiler
{

Plugin::Plugin() :
	m_Tracer( Tracer::GetTracer( "AudioCompiler", "Provides Audio processing functionality" ) ),
	m_HashCode( 0 ),
	m_Platform( TargetPlatform::Win32 )
{
	m_sndSystem = NULL;
	m_allocator = NULL;
}

Plugin::!Plugin()
{
	if ( m_sndSystem )
	{
		m_sndSystem->Release();
		m_sndSystem = NULL;
	}
	if ( m_allocator )
	{
		delete m_allocator;
	}
}

void Plugin::Initialize( Object ^configSection, TargetPlatform platform )
{
	m_HashCode = HashProvider::GetTypeHash( GetType() );
	m_Platform = platform;

	if ( !m_sndSystem )
	{
		m_allocator = new CoreAllocatorWrapper();
		m_sndSystem = rw::audio::core::System::CreateInstance( m_allocator, 131072 );
		if ( !m_sndSystem )
		{
			delete m_allocator;
			m_allocator = NULL;
			throw gcnew System::OutOfMemoryException();
		}
		AudioPhysicalRendererInternal::SNDAutoLock lock( m_sndSystem );
		rw::audio::core::EncoderRegistry *encoderRegistry = m_sndSystem->GetEncoderRegistry();
		encoderRegistry->RegisterAllEncoders();
		rw::audio::core::DecoderRegistry *decoderRegistry = m_sndSystem->GetDecoderRegistry();
		decoderRegistry->RegisterAllDecoders();
		encoderRegistry->RegisterEncoder( rw::audio::core::EaLayer32PcmEnc::GetEncoderDesc() );
		encoderRegistry->RegisterEncoder( rw::audio::core::EaLayer32SpikeEnc::GetEncoderDesc() );
	}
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

AssetBuffer ^Plugin::ProcessInstance( InstanceDeclaration ^declaration )
{
	switch ( declaration->Handle->TypeId )
	{
	case SageBinaryData::AudioFile::TypeId:
		return ProcessAudioFileInstance( declaration );
	case SageBinaryData::AudioFileMP3Passthrough::TypeId:
		return ProcessAudioFileMP3PassthroughInstance( declaration );
	case SageBinaryData::PathMusicMap::TypeId:
		return ProcessPathMusicMapInstance( declaration );
	case SageBinaryData::PathMusicTrack::TypeId:
		return ProcessPathMusicTrackInstance( declaration );
	case SageBinaryData::PathMusicEvent::TypeId:
		return ProcessPathMusicEventInstance( declaration );
	case SageBinaryData::AudioMixer::TypeId:
		return ProcessAudioMixerInstance( declaration );
	}
	m_Tracer->TraceWarning( "Couldn't process {0}. No matching handler found.", declaration );
	return nullptr;
}

unsigned int Plugin::GetAllTypesHash()
{
	return SageBinaryData::AllTypesHash;
}

unsigned int Plugin::GetVersionNumber()
{
	if ( m_Platform == TargetPlatform::Xbox360 )
	{
		return 0x20B01904;
	}
	else if ( m_Platform == TargetPlatform::Win32 )
	{
		return 0x42C10007;
	}
	else if ( m_Platform == TargetPlatform::PlayStation3 )
	{
		return 0x20B00004;
	}
	throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Unknown platform {0}", m_Platform );
}

ExtendedTypeInformation ^Plugin::GetPathMusicExtendedTypeInformation( unsigned int typeId )
{
	ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
	information->TypeId = typeId;
	if ( m_Platform != TargetPlatform::Xbox360 && m_Platform != TargetPlatform::Win32 && m_Platform != TargetPlatform::PlayStation3 )
	{
		throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Unknown platform {0}", m_Platform );
	}
	unsigned int version = 10;
	switch ( typeId )
	{
	case SageBinaryData::PathMusicTrack::TypeId:
		information->ProcessingHash = version ^ SageBinaryData::PathMusicTrack::TypeHash;
		information->HasCustomData = true;
		information->TypeHash = SageBinaryData::PathMusicTrack::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::PathMusicTrack::TypeName );
		break;
	case SageBinaryData::PathMusicEvent::TypeId:
		information->ProcessingHash = version ^ SageBinaryData::PathMusicEvent::TypeHash;
		information->HasCustomData = false;
		information->TypeHash = SageBinaryData::PathMusicEvent::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::PathMusicEvent::TypeName );
		break;
	case SageBinaryData::PathMusicMap::TypeId:
		information->ProcessingHash = version ^ SageBinaryData::PathMusicMapRuntime::TypeHash;
		information->HasCustomData = false;
		information->TypeHash = SageBinaryData::PathMusicMap::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::PathMusicMap::TypeName );
		break;
	}
	return information;
}

ExtendedTypeInformation ^Plugin::GetAudioFileExtendedTypeInformation( unsigned int typeId )
{
	ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
	information->TypeId = typeId;
	switch ( typeId )
	{
	case SageBinaryData::AudioFile::TypeId:
		if ( m_Platform == TargetPlatform::Xbox360 )
		{
			information->ProcessingHash = 0x20B01904 ^ SageBinaryData::AudioFileRuntime::TypeHash;
		}
		else if ( m_Platform == TargetPlatform::Win32 )
		{
			information->ProcessingHash = 0x42C10007 ^ SageBinaryData::AudioFileRuntime::TypeHash;
		}
		else if ( m_Platform == TargetPlatform::PlayStation3 )
		{
			information->ProcessingHash = 0x20B00004 ^ SageBinaryData::AudioFileRuntime::TypeHash;
		}
		information->HasCustomData = true;
		information->TypeHash = SageBinaryData::AudioFile::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::AudioFile::TypeName );
		break;
	case SageBinaryData::AudioFileMP3Passthrough::TypeId:
		if ( m_Platform == TargetPlatform::Xbox360 )
		{
			information->ProcessingHash = 0x20B01904 ^ SageBinaryData::AudioFileMP3PassthroughRuntime::TypeHash;
		}
		else if ( m_Platform == TargetPlatform::Win32 )
		{
			information->ProcessingHash = 0x42C10007 ^ SageBinaryData::AudioFileMP3PassthroughRuntime::TypeHash;
		}
		else if ( m_Platform == TargetPlatform::PlayStation3 )
		{
			information->ProcessingHash = 0x20B00004 ^ SageBinaryData::AudioFileMP3PassthroughRuntime::TypeHash;
		}
		information->HasCustomData = true;
		information->TypeHash = SageBinaryData::AudioFileMP3Passthrough::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::AudioFileMP3Passthrough::TypeName );
		break;
	}
	return information;
}

ExtendedTypeInformation ^Plugin::GetAudioMixerExtendedTypeInformation( unsigned int typeId )
{
	ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
	information->TypeId = typeId;
	switch ( typeId )
	{
	case SageBinaryData::AudioMixer::TypeId:
		information->ProcessingHash = SageBinaryData::AudioMixerRuntime::TypeHash ^ 1;
		information->HasCustomData = false;
		information->TypeHash = SageBinaryData::AudioMixer::TypeHash;
		information->TypeName = gcnew String( SageBinaryData::AudioMixer::TypeName );
		break;
	}
	return information;
}

ExtendedTypeInformation ^Plugin::GetExtendedTypeInformation( unsigned int typeId )
{
	if ( typeId == SageBinaryData::PathMusicTrack::TypeId || typeId == SageBinaryData::PathMusicMap::TypeId || typeId == SageBinaryData::PathMusicEvent::TypeId )
	{
		return GetPathMusicExtendedTypeInformation( typeId );
	}
	if ( typeId == SageBinaryData::AudioFile::TypeId || typeId == SageBinaryData::AudioFileMP3Passthrough::TypeId )
	{
		return GetAudioFileExtendedTypeInformation( typeId );
	}
	else if ( typeId == SageBinaryData::AudioMixer::TypeId )
	{
		return GetAudioMixerExtendedTypeInformation( typeId );
	}
	return gcnew ExtendedTypeInformation();
}

}
}
