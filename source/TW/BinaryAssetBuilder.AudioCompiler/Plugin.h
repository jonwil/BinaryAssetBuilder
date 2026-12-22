#pragma once

#include <float.h>
#include <rw/audio/core.h>
#include <eathread/eathread_mutex.h>
#include <simex.h>

using namespace System;
using namespace System::IO;
using namespace System::Runtime::InteropServices;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

namespace AudioPhysicalRendererInternal
{

class SNDAutoLock
{
public:
	SNDAutoLock( rw::audio::core::System *sndSystem ) : m_sndSystem( sndSystem )
	{
		m_controlWord = _controlfp( 0, 0 );
		_controlfp( _PC_53, _MCW_PC );
		if ( m_sndSystem )
		{
			m_sndSystem->Lock();
		}
	}

	~SNDAutoLock()
	{
		if ( m_sndSystem )
		{
			m_sndSystem->Unlock();
		}
		_controlfp( m_controlWord, _MCW_PC );
	}

private:
	rw::audio::core::System *m_sndSystem;
	unsigned int m_controlWord;
};

}

namespace BinaryAssetBuilder
{
namespace AudioCompiler
{

class CoreAllocatorWrapper : public EA::Allocator::ICoreAllocator
{
public:
	CoreAllocatorWrapper()
	{
		m_allocator.Init();
	}

	virtual void *Alloc( size_t size, const char *name, unsigned int flags )
	{
		return m_allocator.Malloc( size );
	}

	virtual void *Alloc( size_t size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset )
	{
		return m_allocator.MallocAligned( size, align, alignOffset );
	}

	virtual void Free( void *block, size_t size )
	{
		m_allocator.Free( block );
	}

private:
	EA::Allocator::GeneralAllocator m_allocator;
};

class AutoGSTREAMCloser
{
public:
	AutoGSTREAMCloser( GSTREAM *streamToClose ) : m_stream( streamToClose )
	{
	}

	~AutoGSTREAMCloser()
	{
		if ( m_stream )
		{
			gclose( m_stream );
			m_stream = NULL;
		}
	}

private:
	GSTREAM *m_stream;
};

class AutoSINSTANCECloser
{
public:
	AutoSINSTANCECloser( SINSTANCE *instanceToClose ) : m_instance( instanceToClose )
	{
	}

	~AutoSINSTANCECloser()
	{
		if ( m_instance )
		{
			SIMEX_close( m_instance );
			m_instance = NULL;
		}
	}

private:
	SINSTANCE *m_instance;
};

class AutoSINSTANCEWCloser
{
public:
	AutoSINSTANCEWCloser( SINSTANCE *instanceToClose ) : m_instance( instanceToClose )
	{
	}

	~AutoSINSTANCEWCloser()
	{
		if ( m_instance )
		{
			SIMEX_wclose( m_instance );
			m_instance = NULL;
		}
	}

private:
	SINSTANCE *m_instance;
};

class AutoSINFOFreer
{
public:
	AutoSINFOFreer( SINFO *infoToFree ) : m_info( infoToFree )
	{
	}

	~AutoSINFOFreer()
	{
		if ( m_info )
		{
			SIMEX_freesinfo( m_info );
			m_info = NULL;
		}
	}

private:
	SINFO *m_info;
};

ref class AutoCleanUpTempFiles
{
public:
	AutoCleanUpTempFiles( String ^baseTempFileName ) : m_baseTempFileName( baseTempFileName )
	{
	}

	~AutoCleanUpTempFiles()
	{
		Tracer ^tracer = Tracer::GetTracer( "AudioCompiler", "Provides Audio processing functionality" );
		String ^directory = Path::GetDirectoryName( m_baseTempFileName );
		String ^pattern = Path::GetFileName( m_baseTempFileName );
		pattern += "*";
		array<String ^> ^files = Directory::GetFiles( directory, pattern );
		for each ( String ^file in files )
		{
			tracer->TraceNote( "Cleaning up stale temporary file {0}", file );
			try
			{
				File::Delete( file );
			}
			catch ( SystemException ^e )
			{
				tracer->TraceWarning( "Could not delete stale temporary file {0}: {1}", file, e );
			}
		}
	}

private:
	String ^m_baseTempFileName;
};

public ref class Plugin : public IAssetBuilderPlugin
{
private:
	Tracer ^m_Tracer;
	unsigned int m_HashCode;
	TargetPlatform m_Platform;

public:
	Plugin() :
		m_Tracer( Tracer::GetTracer( "AudioCompiler", "Provides Audio processing functionality" ) ),
		m_HashCode( 0 ),
		m_Platform( TargetPlatform::Win32 )
	{
		m_sndSystem = NULL;
		m_allocator = NULL;
	}

	~Plugin()
	{
		this->!Plugin();
	}

	!Plugin()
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

	virtual void Initialize( Object ^configSection, TargetPlatform platform )
	{
		m_HashCode = HashProvider::GetTypeHash( GetType() );
		m_Platform = platform;
	}

	String ^GetLastSIMEXError()
	{
		return gcnew String( SIMEX_getlasterr() );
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

	AssetBuffer ^ProcessMP3PassthroughInstance( InstanceDeclaration ^declaration )
	{
		AssetBuffer ^buffer = gcnew AssetBuffer();
		bool isBigEndian = m_Platform == TargetPlatform::Xbox360;
		Marshaler::INode *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		SageBinaryData::AudioFileMP3Passthrough *passthrough;
		Relo::Tracker tracker( &passthrough, false );
		SageBinaryData::AudioFileMP3PassthroughRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime, isBigEndian );
		Marshaler::Marshal( node, *passthrough, tracker );
		runtime->m_IsStreamed = passthrough->m_IsStreamed;

		String ^file = declaration->XmlNode->Attributes["File"]->Value;
		memcpy( runtime, passthrough, sizeof( SageBinaryData::BaseAssetType ) );
		if ( passthrough->m_SubtitleStringName )
		{
			Marshaler::Marshal( passthrough->m_SubtitleStringName->m_text, runtime->m_SubtitleStringName, runtimeTracker );
		}
		else
		{
			String ^subtitle = String::Concat( "DIALOGEVENT:", Path::GetFileNameWithoutExtension( file ), "SubTitle" );
			IntPtr subtitlePointer = Marshal::StringToHGlobalAnsi( subtitle );
			const char *subtitleText = (const char *)subtitlePointer.ToPointer();
			Marshaler::Marshal( subtitleText, runtime->m_SubtitleStringName, runtimeTracker );
			Marshal::FreeHGlobal( subtitlePointer );
			subtitlePointer = IntPtr::Zero;
			subtitleText = NULL;
		}

		if ( File::Exists( declaration->CustomDataPath ) )
		{
			m_Tracer->TraceNote( "Deleting old output file {0}\n", declaration->CustomDataPath );
			File::Delete( declaration->CustomDataPath );
		}
		m_Tracer->TraceNote( "Copying {0} to {1}\n", file, declaration->CustomDataPath );
		File::Copy( file, declaration->CustomDataPath );

		FinalizeTracker( runtimeTracker, buffer );
		return buffer;
	}

	AssetBuffer ^ProcessAudioFileInstance( InstanceDeclaration ^declaration )
	{
		if ( !m_sndSystem )
		{
			m_allocator = new CoreAllocatorWrapper();
			m_sndSystem = rw::audio::core::System::CreateInstance( m_allocator, 131072 );
			AudioPhysicalRendererInternal::SNDAutoLock lock( m_sndSystem );
			rw::audio::core::EncoderRegistry *encoderRegistry = m_sndSystem->GetEncoderRegistry();
			encoderRegistry->RegisterAllEncoders();
			rw::audio::core::DecoderRegistry *decoderRegistry = m_sndSystem->GetDecoderRegistry();
			decoderRegistry->RegisterAllDecoders();
		}

		AssetBuffer ^buffer = gcnew AssetBuffer();
		bool isBigEndian = m_Platform == TargetPlatform::Xbox360;
		Marshaler::INode *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		SageBinaryData::AudioFile *audioFile;
		Relo::Tracker tracker( &audioFile, false );
		SageBinaryData::AudioFileRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime, isBigEndian );
		Marshaler::Marshal( node, *audioFile, tracker );

		String ^file = declaration->XmlNode->Attributes["File"]->Value;
		String ^directory = Path::GetDirectoryName( file )->ToLower();
		bool isInSounds = directory->EndsWith( "\\sounds" );

		bool *isStreamedSetting;
		int *sampleRateSetting;
		int quality;
		int compression;
		switch ( m_Platform )
		{
		case TargetPlatform::Xbox360:
			isStreamedSetting = audioFile->m_IsStreamedOnXenon;
			sampleRateSetting = audioFile->m_XenonSampleRate;
			quality = audioFile->m_XenonQuality;
			if ( !audioFile->m_XenonCompression )
			{
				compression = SIMEX_EAXMA;
			}
			else
			{
				switch ( *audioFile->m_XenonCompression )
				{
				case SageBinaryData::XenonAudioCompressionSetting_NONE:
					compression = SIMEX_S16B_INT;
					break;
				case SageBinaryData::XenonAudioCompressionSetting_XMA:
					compression = SIMEX_EAXMA;
					break;
				case SageBinaryData::XenonAudioCompressionSetting_EALAYER3:
					{
						static bool s_gaveMP3Warning;
						if ( !s_gaveMP3Warning )
						{
							Console::WriteLine( "WARNING: MP3-style compression unavailable due to legal restrictions. Files will not be compressed" );
							s_gaveMP3Warning = true;
						}
					}
					compression = SIMEX_S16B_INT;
					break;
				default:
					// SDK bug: the setting's address is reported, not the setting.
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: xml compiler returned bad 360 audio compression type of {0}", (int)audioFile->m_XenonCompression );
				}
			}
			break;
		case TargetPlatform::Win32:
			isStreamedSetting = audioFile->m_IsStreamedOnPC;
			sampleRateSetting = audioFile->m_PCSampleRate;
			quality = audioFile->m_PCQuality;
			if ( !audioFile->m_PCCompression )
			{
				if ( isInSounds )
				{
					compression = SIMEX_XAS_INT;
				}
				else
				{
					compression = SIMEX_S16B_INT;
				}
			}
			else
			{
				switch ( *audioFile->m_PCCompression )
				{
				case SageBinaryData::PCAudioCompressionSetting_NONE:
					compression = SIMEX_S16B_INT;
					break;
				case SageBinaryData::PCAudioCompressionSetting_XAS:
					compression = SIMEX_XAS_INT;
					break;
				case SageBinaryData::PCAudioCompressionSetting_EALAYER3:
					{
						static bool s_gaveMP3Warning;
						if ( !s_gaveMP3Warning )
						{
							Console::WriteLine( "WARNING: MP3-style compression temporarily unavailable due to legal restrictions. Files will not be compressed" );
							s_gaveMP3Warning = true;
						}
					}
					compression = SIMEX_S16B_INT;
					break;
				default:
					// SDK bug: the setting's address is reported, not the setting.
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: xml compiler returned bad PC audio compression type of {0}", (int)audioFile->m_PCCompression );
				}
			}
			break;
		default:
			throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: unknown platform {0}", m_Platform );
		}

		if ( compression == SIMEX_EAXMA )
		{
			if ( isInSounds )
			{
				compression = SIMEX_XAS_INT;
			}
			else
			{
				compression = SIMEX_S16B_INT;
			}
		}
		bool isStreamed;
		if ( isStreamedSetting )
		{
			isStreamed = *isStreamedSetting;
		}
		else
		{
			isStreamed = !isInSounds;
		}

		memcpy( runtime, audioFile, sizeof( SageBinaryData::BaseAssetType ) );
		if ( audioFile->m_SubtitleStringName )
		{
			Marshaler::Marshal( audioFile->m_SubtitleStringName->m_text, runtime->m_SubtitleStringName, runtimeTracker );
		}
		else
		{
			String ^subtitle = String::Concat( "DIALOGEVENT:", Path::GetFileNameWithoutExtension( file ), "SubTitle" );
			IntPtr subtitlePointer = Marshal::StringToHGlobalAnsi( subtitle );
			const char *subtitleText = (const char *)subtitlePointer.ToPointer();
			Marshaler::Marshal( subtitleText, runtime->m_SubtitleStringName, runtimeTracker );
			Marshal::FreeHGlobal( subtitlePointer );
			subtitlePointer = IntPtr::Zero;
			subtitleText = NULL;
		}
		runtime->m_NumberOfChannels = 0;
		runtime->m_NumberOfSamples = 0;
		runtime->m_SampleRate = 0;
		runtime->m_HeaderData = NULL;
		runtime->m_HeaderDataSize = 0;

		IntPtr filePointer = Marshal::StringToHGlobalAnsi( file );
		const char *fileName = (const char *)filePointer.ToPointer();
		GSTREAM *stream = gopen( fileName );
		Marshal::FreeHGlobal( filePointer );
		filePointer = IntPtr::Zero;
		fileName = NULL;
		if ( !stream )
		{
			Console::WriteLine( "Warning: Couldn't open audio file \"{0}\".", file );
			return nullptr;
		}
		AutoGSTREAMCloser streamCloser( stream );

		int format = SIMEX_id( stream );
		if ( format < 0 )
		{
			Console::WriteLine( "Warning: Unable to identify format of \"{0}\"; cannot process. (Error: {1})", file, GetLastSIMEXError() );
			return nullptr;
		}
		if ( format != 1 && format != 0 )
		{
			Console::WriteLine( "Warning: Input files must be WAVE or AIFF format. Cannot process \"{0}\"", file );
			return nullptr;
		}

		SINSTANCE *instance = NULL;
		int count = SIMEX_open( stream, &instance, format );
		AutoSINSTANCECloser instanceCloser( instance );
		if ( count <= 0 || !instance )
		{
			Console::WriteLine( "Warning: Could not begin audio processing of \"{0}\": {1}.", file, GetLastSIMEXError() );
			return nullptr;
		}

		String ^tempFile = declaration->CustomDataPath + TempFilenameSuffix;
		AutoCleanUpTempFiles cleanUp( tempFile );
		IntPtr tempFilePointer = Marshal::StringToHGlobalAnsi( tempFile );
		const char *tempFileName = (const char *)tempFilePointer.ToPointer();
		SIMEX_setfilename( tempFileName );
		Marshal::FreeHGlobal( tempFilePointer );
		tempFilePointer = IntPtr::Zero;
		tempFileName = NULL;

		SINSTANCE *output = NULL;
		if ( !SIMEX_create( NULL, &output, SIMEX_SNDPLAYER ) )
		{
			// SDK bug: the freed pointer to the file name is reported, not the name.
			throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error preparing audio output file \"{0}\" (SIMEX_create(): {1}).", tempFilePointer, GetLastSIMEXError() );
		}
		AutoSINSTANCEWCloser outputCloser( output );

		bool processed = false;
		for ( int i = 0; i < count; i++ )
		{
			SINFO *info = NULL;
			if ( !SIMEX_info( instance, &info, i ) )
			{
				throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error reading element {0} of \"{1}\" (SIMEX_info(): {2}).", i, file, GetLastSIMEXError() );
			}
			AutoSINFOFreer infoFreer( info );
			if ( info )
			{
				processed = true;

				if ( !SIMEX_read( instance, info, i ) )
				{
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error reading element {0} of \"{1}\" (SIMEX_read(): {2}).", i, file, GetLastSIMEXError() );
				}

				if ( isStreamed )
				{
					info->sound[0]->playloc = SIMEX_PLAYLOC_STREAM;
					m_Tracer->TraceNote( "Setting play location to streamed" );
				}
				else
				{
					info->sound[0]->playloc = SIMEX_PLAYLOC_RAM;
					m_Tracer->TraceNote( "Setting play location to RAM" );
				}

				info->sound[0]->samplerep = compression;
				m_Tracer->TraceNote( "Setting compression type to {0}. ", gcnew String( SIMEX_getsamplerepname( compression ) ) );

				if ( compression == SIMEX_EALAYER3_INT || compression == SIMEX_EAXMA )
				{
					if ( quality < 0 || quality > 100 )
					{
						throw gcnew BinaryAssetBuilderException( ErrorCode::InvalidArgument, "Audio file {0}: Quality parameter must be between 0 and 100", declaration );
					}
					info->sound[0]->quality = quality;
					m_Tracer->TraceNote( "Setting compression quality to {0}. ", quality );
				}

				if ( sampleRateSetting && info->sound[0]->samplerate != *sampleRateSetting )
				{
					int sampleRate = *sampleRateSetting;
					if ( sampleRate < 400 || sampleRate > 96000 )
					{
						throw gcnew BinaryAssetBuilderException( ErrorCode::InvalidArgument, "Audio file {0}: Sample rate must be between 400 and 96000", declaration );
					}
					m_Tracer->TraceNote( "Resampling from {0} to {1} ", info->sound[0]->samplerate, *sampleRateSetting );

					SIMEXFILTERABOUT *about = SIMEX_filterabout( SIMEX_FILTER_RESAMPLE );
					SIMEXFILTERPARAM *params = new SIMEXFILTERPARAM[about->paramcount];
					for ( int j = 0; j < about->paramcount; j++ )
					{
						params[j].value = sampleRate;
						if ( about->params->stringlist )
						{
							strcpy( params[j].string, *about->params->stringlist );
						}
						else
						{
							params[j].string[0] = 0;
						}
						params[j].data = NULL;
					}
					if ( SIMEX_filterssound( info->sound[0], SIMEX_FILTER_RESAMPLE, params ) <= 0 )
					{
						throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error resampling sound {0} to {1} Hz. (SIMEX_filterssound(): {2}).", declaration, sampleRate, GetLastSIMEXError() );
					}
					// SDK bug: the array is freed with delete, not delete[].
					delete params;

					if ( sampleRate != info->sound[0]->samplerate )
					{
						Console::WriteLine( "Warning: Downsampling of audio file {0} not completely sucessful. Wanted final sample of {1}Hz but got {2}Hz", declaration, sampleRate, info->sound[0]->samplerate );
					}
				}

				if ( info->sound[0] )
				{
					runtime->m_NumberOfChannels = info->sound[0]->channels;
					runtime->m_NumberOfSamples = info->sound[0]->numsamples;
					runtime->m_SampleRate = info->sound[0]->samplerate;
					if ( runtime->m_NumberOfChannels != 1 && runtime->m_NumberOfChannels != 2 && runtime->m_NumberOfChannels != 4 && runtime->m_NumberOfChannels != 6 )
					{
						Console::WriteLine( "Warning: Audio file {0} has {1} channels. The only supported channel counts are 1, 2, 4, and 6; sample will probably use only the first channel in the engine", declaration, runtime->m_NumberOfChannels );
					}
				}

				if ( !SIMEX_write( output, info, i ) )
				{
					// SDK bug: the freed pointer to the file name is reported, not the name.
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error writing element {0} of \"{1}\" (SIMEX_write(): {2}).", i, tempFilePointer, GetLastSIMEXError() );
				}
			}
		}

		String ^headerFile = tempFile + ".snr";
		if ( isStreamed )
		{
			String ^dataFile = tempFile + ".sns";
			if ( File::Exists( declaration->CustomDataPath ) )
			{
				File::Delete( declaration->CustomDataPath );
			}
			m_Tracer->TraceNote( "Creating output file {0}\n", declaration->CustomDataPath );
			File::Move( dataFile, declaration->CustomDataPath );

			IntPtr headerFilePointer = Marshal::StringToHGlobalAnsi( headerFile );
			const char *headerFileName = (const char *)headerFilePointer.ToPointer();
			GSTREAM *headerStream = gopen( headerFileName );
			Marshal::FreeHGlobal( headerFilePointer );
			headerFilePointer = IntPtr::Zero;
			headerFileName = NULL;
			AutoGSTREAMCloser headerStreamCloser( headerStream );

			unsigned int headerSize = (int)glen( headerStream );
			runtimeTracker.Push( (char **)&runtime->m_HeaderData, headerSize );
			gread( headerStream, runtime->m_HeaderData, headerSize );
			runtime->m_HeaderDataSize = headerSize;
			runtimeTracker.Pop();
		}
		else
		{
			if ( File::Exists( declaration->CustomDataPath ) )
			{
				File::Delete( declaration->CustomDataPath );
			}
			m_Tracer->TraceNote( "Creating output file {0}\n", declaration->CustomDataPath );
			File::Move( headerFile, declaration->CustomDataPath );
		}

		runtimeTracker.EndianCorrect( runtime->m_NumberOfChannels );
		runtimeTracker.EndianCorrect( runtime->m_NumberOfSamples );
		runtimeTracker.EndianCorrect( runtime->m_SampleRate );
		runtimeTracker.EndianCorrect( runtime->m_HeaderDataSize );
		FinalizeTracker( runtimeTracker, buffer );
		return buffer;
	}

	virtual AssetBuffer ^ProcessInstance( InstanceDeclaration ^declaration )
	{
		if ( declaration->Handle->TypeId == SageBinaryData::AudioFile::TypeId )
		{
			return ProcessAudioFileInstance( declaration );
		}
		else if ( declaration->Handle->TypeId == SageBinaryData::AudioFileMP3Passthrough::TypeId )
		{
			return ProcessMP3PassthroughInstance( declaration );
		}
		Console::WriteLine( "Warning: Couldn't process {0}. No matching handler found.", declaration );
		return nullptr;
	}

	virtual unsigned int GetAllTypesHash()
	{
		return SageBinaryData::AllTypesHash;
	}

	virtual ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId )
	{
		ExtendedTypeInformation ^information = gcnew ExtendedTypeInformation();
		information->HasCustomData = true;
		information->TypeId = typeId;
		switch ( typeId )
		{
		case SageBinaryData::AudioFile::TypeId:
			if ( m_Platform == TargetPlatform::Xbox360 )
			{
				information->ProcessingHash = EffectiveAudioPluginVersion360 ^ SageBinaryData::AudioFileRuntime::TypeHash;
			}
			else
			{
				information->ProcessingHash = EffectiveAudioPluginVersion ^ SageBinaryData::AudioFileRuntime::TypeHash;
			}
			information->TypeHash = SageBinaryData::AudioFile::TypeHash;
			information->TypeName = gcnew String( SageBinaryData::AudioFile::TypeName );
			break;
		case SageBinaryData::AudioFileMP3Passthrough::TypeId:
			if ( m_Platform == TargetPlatform::Xbox360 )
			{
				information->ProcessingHash = EffectiveAudioPluginVersion360 ^ SageBinaryData::AudioFileMP3PassthroughRuntime::TypeHash;
			}
			else
			{
				information->ProcessingHash = EffectiveAudioPluginVersion ^ SageBinaryData::AudioFileMP3PassthroughRuntime::TypeHash;
			}
			information->TypeHash = SageBinaryData::AudioFileMP3Passthrough::TypeHash;
			information->TypeName = gcnew String( SageBinaryData::AudioFileMP3Passthrough::TypeName );
			break;
		}
		return information;
	}

private:
	rw::audio::core::System *m_sndSystem;
	CoreAllocatorWrapper *m_allocator;
	static String ^TempFilenameSuffix = "BinaryAssetBuilder.AudioCompiler.tempfile";
	static const unsigned int RealAudioPluginVersion = 1010;
	static const unsigned int EffectiveAudioPluginVersion = RealAudioPluginVersion + 1000000;
	static const unsigned int EffectiveAudioPluginVersion360 = EffectiveAudioPluginVersion + 2000000;
};

}
}
