#pragma once
#include "../../AnsiString.h"

#include <float.h>

using namespace System;
using namespace System::IO;
using namespace System::Runtime::InteropServices;
using namespace BinaryAssetBuilder;
using namespace BinaryAssetBuilder::Core;

#pragma unmanaged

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

#pragma managed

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
	Plugin();

	~Plugin()
	{
		this->!Plugin();
	}

	!Plugin();

	virtual void Initialize( Object ^configSection, TargetPlatform platform );
	virtual void ReInitialize( Object ^configSection, TargetPlatform platform );

	String ^GetLastSIMEXError()
	{
		return gcnew String( SIMEX_getlasterr() );
	}

	void FinalizeTracker( Relo::Tracker &tracker, Endian::EndianHelper &endian, AssetBuffer ^buffer );

	AssetBuffer^ ProcessAudioMixerInstance( InstanceDeclaration^ declaration )
	{
		AssetBuffer ^ buffer = gcnew AssetBuffer();
		bool isBigEndian = m_Platform == TargetPlatform::Win32 ? false : true;
		Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		Marshaler::NodeHolder holder( node );
		SageBinaryData::AudioMixer *mixer;
		Relo::Tracker tracker(&mixer);
		SageBinaryData::AudioMixerRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime );
		Endian::EndianHelper endian( isBigEndian );
		memcpy( runtime, mixer, sizeof( SageBinaryData::BaseAssetType ) );
		Marshaler::Marshal( node, *mixer, tracker );

		String ^file = declaration->XmlNode->Attributes["File"]->Value;
		IntPtr filePointer = Marshal::StringToHGlobalAnsi( file );
		FILE *mixerFile = fopen( (const char *)filePointer.ToPointer(), "rb" );
		if ( mixerFile )
		{
			fseek( mixerFile, 0, SEEK_END );
			runtime->m_MixerDataSize = ftell( mixerFile );
			rewind( mixerFile );
			runtimeTracker.Push( (char **)&runtime->m_MixerData, runtime->m_MixerDataSize );
			if ( fread( runtime->m_MixerData, 1, runtime->m_MixerDataSize, mixerFile ) != runtime->m_MixerDataSize )
			{
				m_Tracer->TraceWarning( "ProcessAudioMixerInstance encountered a problem while reading Mixer data file: {0}", file );
			}
			fclose( mixerFile );
		}
		else
		{
			m_Tracer->TraceWarning( "ProcessAudioMixerInstance could not find the Mixer Data file: {0}", file );
		}
		Marshal::FreeHGlobal( filePointer );

		Marshaler::EndianCorrect( *runtime, endian );
		FinalizeTracker( runtimeTracker, endian, buffer );
		return buffer;
	}

	AssetBuffer ^ProcessPathMusicMapInstance( InstanceDeclaration ^declaration )
	{
		AssetBuffer ^buffer = gcnew AssetBuffer();
		bool isBigEndian = m_Platform == TargetPlatform::Win32 ? false : true;
		Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		Marshaler::NodeHolder holder( node );
		SageBinaryData::PathMusicMap *map;
		Relo::Tracker tracker( &map );
		SageBinaryData::PathMusicMapRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime );
		Endian::EndianHelper endian( isBigEndian );
		memcpy( runtime, map, sizeof( SageBinaryData::BaseAssetType ) );
		Marshaler::Marshal( node, *map, tracker );

		String ^file = declaration->XmlNode->Attributes["File"]->Value;
		IntPtr filePointer = Marshal::StringToHGlobalAnsi( file );
		FILE *mapFile = fopen( (const char *)filePointer.ToPointer(), "rb" );
		if ( mapFile )
		{
			fseek( mapFile, 0, SEEK_END );
			runtime->m_MapDataSize = ftell( mapFile );
			rewind( mapFile );
			runtimeTracker.Push( (char **)&runtime->m_MapData, runtime->m_MapDataSize );
			if ( fread( runtime->m_MapData, 1, runtime->m_MapDataSize, mapFile ) != runtime->m_MapDataSize )
			{
				m_Tracer->TraceWarning( "ProcessPathMusicMapInstance encountered a problem while reading Map data file: {0}", file );
			}
			fclose( mapFile );
		}
		else
		{
			m_Tracer->TraceWarning( "ProcessPathMusicMapInstance could not find the Map Data file: {0}", file );
		}
		Marshal::FreeHGlobal( filePointer );

		Marshaler::EndianCorrect( *runtime, endian );
		FinalizeTracker( runtimeTracker, endian, buffer );
		return buffer;
	}


	bool ParsePathMusicHeaderLine( const char *defineType, const char *line, const char *name, int *foundID )
	{
		char foundName[512];
		int length = 0;
		if ( sscanf( line, " #define %511s%n", foundName, &length ) != 1 )
		{
			return false;
		}
		size_t typeLength = strlen( defineType );
		if ( strncmp( foundName, defineType, typeLength ) != 0 || strcmp( foundName + typeLength, name ) != 0 )
		{
			return false;
		}
		// The value comes before any comment, which can hold numbers of its own.
		const char *value = strpbrk( line + length, "0123456789/" );
		if ( !value || *value == '/' )
		{
			return false;
		}
		// Not strtol, which turns every number from 0x80000000 on into 0x7fffffff.
		*foundID = (int)strtoul( value, NULL, 0 );
		return true;
	}


	AssetBuffer ^ProcessPathMusicTrackInstance( InstanceDeclaration ^declaration )
	{
		AssetBuffer ^buffer = gcnew AssetBuffer();
		bool isBigEndian = m_Platform == TargetPlatform::Win32 ? false : true;
		Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		Marshaler::NodeHolder holder( node );
		SageBinaryData::PathMusicTrack *track;
		Relo::Tracker tracker( &track );
		Endian::EndianHelper endian( isBigEndian );
		Marshaler::Marshal( node, *track, tracker );

		String ^file = declaration->XmlNode->Attributes["File"]->Value;
		if ( File::Exists( declaration->CustomDataPath ) )
		{
			File::Delete( declaration->CustomDataPath );
		}
		if ( !File::Exists( file ) )
		{
			m_Tracer->TraceWarning( "ProcessPathMusicTrackInstance could not find the Track Data file: {0}.  Creating an empty dummy file for CDATA.", file );
			File::Create( declaration->CustomDataPath )->Close();
		}
		else
		{
			m_Tracer->TraceNote( "Creating output file {0}\n", declaration->CustomDataPath );
			File::Copy( file, declaration->CustomDataPath );
			FileAttributes attributes = File::GetAttributes( declaration->CustomDataPath ) & ~FileAttributes::ReadOnly;
			File::SetAttributes( declaration->CustomDataPath, attributes );
		}

		int handle = 0;
		String ^headerFile = declaration->XmlNode->Attributes["PathfinderTrackHeader"]->Value;
		AnsiString headerFileNameText( headerFile );
		const char *headerFileName = headerFileNameText.Get();
		String ^id = declaration->XmlNode->Attributes["id"]->Value;
		AnsiString nameText( id );
		const char *name = nameText.Get();
		std::fstream headerStream( headerFileName, std::ios_base::in );
		if ( !headerStream.good() )
		{
			m_Tracer->TraceWarning( "Warning: ProcessPathMusicTrackInstance could not open Event Header file for verfication: {0}", headerFile );
		}
		else
		{
			std::string line;
			while ( std::getline( headerStream, line ) )
			{
				if ( ParsePathMusicHeaderLine( "PATH_TRACK_", line.c_str(), name, &handle ) )
				{
					break;
				}
			}
			headerStream.close();
		}
		if ( !handle )
		{
			m_Tracer->TraceWarning( "ProcessPathMusicTrackInstance could not find a handle for track: {0} in the header file: {1}", id, headerFile );
		}

		track->m_Handle = handle;
		Marshaler::EndianCorrect( *track, endian );
		FinalizeTracker( tracker, endian, buffer );
		return buffer;
	}


	AssetBuffer ^ProcessPathMusicEventInstance( InstanceDeclaration ^declaration )
	{
		AssetBuffer ^buffer = gcnew AssetBuffer();
		bool isBigEndian = m_Platform == TargetPlatform::Win32 ? false : true;
		Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		Marshaler::NodeHolder holder( node );
		SageBinaryData::PathMusicEvent *musicEvent;
		Relo::Tracker tracker( &musicEvent );
		Marshaler::Marshal( node, *musicEvent, tracker );

		int eventID = 0;
		String ^headerFile = declaration->XmlNode->Attributes["PathfinderEventHeader"]->Value;
		IntPtr headerFilePointer = Marshal::StringToHGlobalAnsi( headerFile );
		const char *headerFileName = (const char *)headerFilePointer.ToPointer();
		String ^id = declaration->XmlNode->Attributes["id"]->Value;
		IntPtr namePointer = Marshal::StringToHGlobalAnsi( id );
		const char *name = (const char *)namePointer.ToPointer();
		std::fstream headerStream( headerFileName, std::ios_base::in );
		if ( !headerStream.good() )
		{
			m_Tracer->TraceWarning( "Warning: ProcessPathMusicEventInstance could not open Event Header file for verfication: {0}", headerFile );
		}
		else
		{
			std::string line;
			while ( std::getline( headerStream, line ) )
			{
				if ( ParsePathMusicHeaderLine( "PATH_EVENT_", line.c_str(), name, &eventID ) )
				{
					break;
				}
			}
			headerStream.close();
		}
		if ( !eventID )
		{
			m_Tracer->TraceWarning( "ProcessPathMusicEventInstance could not find an ID for event: {0} in the header file: {1}", id, headerFile );
		}

		SageBinaryData::PathMusicEventRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime );
		Endian::EndianHelper endian( isBigEndian );
		memcpy( runtime, musicEvent, sizeof( SageBinaryData::BaseAssetType ) );
		if ( musicEvent->m_RestartAlternateEvent )
		{
			runtimeTracker.Push( (char **)&runtime->m_RestartAlternateEvent, sizeof( TypedAssetId<SageBinaryData::PathMusicEvent> ) );
			memcpy( runtime->m_RestartAlternateEvent, musicEvent->m_RestartAlternateEvent, sizeof( TypedAssetId<SageBinaryData::PathMusicEvent> ) );
		}
		runtime->m_IsCacheable = musicEvent->m_IsCacheable;
		runtime->m_DuplicateHandling = musicEvent->m_DuplicateHandling;
		runtime->m_EventNameHash = eventID;
		Marshal::FreeHGlobal( headerFilePointer );
		Marshal::FreeHGlobal( namePointer );

		Marshaler::EndianCorrect( *runtime, endian );
		FinalizeTracker( runtimeTracker, endian, buffer );
		return buffer;
	}


	AssetBuffer ^ProcessAudioFileMP3PassthroughInstance( InstanceDeclaration ^declaration )
	{
		AssetBuffer ^buffer = gcnew AssetBuffer();
		bool isBigEndian = m_Platform != TargetPlatform::Win32;
		Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		Marshaler::NodeHolder holder( node );
		SageBinaryData::AudioFileMP3Passthrough *passthrough;
		Relo::Tracker tracker( &passthrough );
		SageBinaryData::AudioFileMP3PassthroughRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime );
		Endian::EndianHelper endian( isBigEndian );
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
		}

		IntPtr filePointer = Marshal::StringToHGlobalAnsi( file );
		const char *fileName = (const char *)filePointer.ToPointer();
		if ( SIMEX_id( fileName, 0 ) != 34 )
		{
			Marshal::FreeHGlobal( filePointer );
			Console::WriteLine( "Warning: Passthrough is for MP3 format only.  Cannot process \"{0}\"", file );
			return nullptr;
		}

		SINSTANCE *instance = NULL;
		int count = SIMEX_open( fileName, 0, 34, &instance );
		Marshal::FreeHGlobal( filePointer );
		filePointer = IntPtr::Zero;
		AutoSINSTANCECloser instanceCloser( instance );
		if ( count <= 0 || !instance )
		{
			Console::WriteLine( "Warning: Could not begin audio processing of \"{0}\": {1}.", file, GetLastSIMEXError() );
			return nullptr;
		}

		for ( int i = 0; i < count; i++ )
		{
			SINFO *info = NULL;
			if ( !SIMEX_info( instance, &info, i ) )
			{
				throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error reading element {0} of \"{1}\" (SIMEX_info(): {2}).", i, file, GetLastSIMEXError() );
			}
			AutoSINFOFreer infoFreer( info );
			if ( info->sound[0] )
			{
				runtime->m_NumberOfChannels = info->sound[0]->channels;
				if ( runtime->m_NumberOfChannels != 1 && runtime->m_NumberOfChannels != 2 )
				{
					Console::WriteLine( "Warning: MP3 Audio file {0} has {1} channels. The only supported channel counts are 1, 2", declaration, runtime->m_NumberOfChannels );
				}
			}
		}

		if ( File::Exists( declaration->CustomDataPath ) )
		{
			File::Delete( declaration->CustomDataPath );
		}
		File::Copy( file, declaration->CustomDataPath );
		File::SetAttributes( declaration->CustomDataPath, File::GetAttributes( declaration->CustomDataPath ) & ~FileAttributes::ReadOnly );

		Marshaler::EndianCorrect( *runtime, endian );
		FinalizeTracker( runtimeTracker, endian, buffer );
		return buffer;
	}


	// The rate the codec can hold. SIMEX_write would resample to it as well, but only after the runtime data was filled in.
	static int GetSupportedSampleRate( int compression, int sampleRate )
	{
		if ( compression == 28 )
		{
			return sampleRate > 48000 ? 48000 : sampleRate;
		}
		if ( compression != 31 )
		{
			return sampleRate;
		}
		return sampleRate <= 16000 ? 16000 : sampleRate <= 22050 ? 22050 : sampleRate <= 24000 ? 24000 : sampleRate <= 32000 ? 32000 : sampleRate <= 44100 ? 44100 : 48000;
	}

	AssetBuffer ^ProcessAudioFileInstance( InstanceDeclaration ^declaration )
	{
		AssetBuffer ^buffer = gcnew AssetBuffer();
		bool isBigEndian = m_Platform == TargetPlatform::Win32 ? false : true;
		Node *node = new Node( declaration->Node->CreateNavigator(), declaration->Document->NamespaceManager );
		Marshaler::NodeHolder holder( node );
		SageBinaryData::AudioFile *audioFile;
		Relo::Tracker tracker( &audioFile );
		SageBinaryData::AudioFileRuntime *runtime;
		Relo::Tracker runtimeTracker( &runtime );
		Endian::EndianHelper endian( isBigEndian );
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
				compression = 28;
			}
			else
			{
				switch ( *audioFile->m_XenonCompression )
				{
				case SageBinaryData::XenonAudioCompressionSetting_NONE:
					compression = 1;
					break;
				case SageBinaryData::XenonAudioCompressionSetting_XMA:
					compression = 28;
					break;
				case SageBinaryData::XenonAudioCompressionSetting_EALAYER3:
					compression = 31;
					break;
				default:
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: xml compiler returned bad 360 audio compression type of {0}", (int)*audioFile->m_XenonCompression );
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
					compression = 29;
				}
				else
				{
					compression = 31;
				}
			}
			else
			{
				switch ( *audioFile->m_PCCompression )
				{
				case SageBinaryData::PCAudioCompressionSetting_NONE:
					compression = 1;
					break;
				case SageBinaryData::PCAudioCompressionSetting_XAS:
					compression = 29;
					break;
				case SageBinaryData::PCAudioCompressionSetting_EALAYER3:
					compression = 31;
					break;
				default:
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: xml compiler returned bad PC audio compression type of {0}", (int)*audioFile->m_PCCompression );
				}
			}
			break;
		case TargetPlatform::PlayStation3:
			isStreamedSetting = audioFile->m_IsStreamedOnPS3;
			sampleRateSetting = audioFile->m_PS3SampleRate;
			quality = audioFile->m_PS3Quality;
			if ( !audioFile->m_PS3Compression )
			{
				compression = 31;
			}
			else
			{
				switch ( *audioFile->m_PS3Compression )
				{
				case SageBinaryData::PS3AudioCompressionSetting_XAS:
					compression = 29;
					break;
				case SageBinaryData::PS3AudioCompressionSetting_EALAYER3:
					compression = 31;
					break;
				default:
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: xml compiler returned bad PS3 audio compression type of {0}", (int)*audioFile->m_PS3Compression );
				}
			}
			break;
		default:
			throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error: unknown platform {0}", m_Platform );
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
		runtime->m_SeekData = NULL;
		runtime->m_SeekDataSize = 0;

		if ( !File::Exists( file ) )
		{
			Console::WriteLine( "Warning: Couldn't open audio file \"{0}\".", file );
			return nullptr;
		}
		IntPtr filePointer = Marshal::StringToHGlobalAnsi( file );
		const char *fileName = (const char *)filePointer.ToPointer();

		int format = SIMEX_id( fileName, 0 );
		if ( format != 1 && format != 0 )
			Marshal::FreeHGlobal( filePointer );
		if ( format < 0 )
		{
			Console::WriteLine( "Warning: Unable to identify format of \"{0}\"; cannot process. It is damaged or not a WAVE or AIFF file.", file );
			return nullptr;
		}
		if ( format != 1 && format != 0 )
		{
			Console::WriteLine( "Warning: Input files must be WAVE or AIFF format. Cannot process \"{0}\"", file );
			return nullptr;
		}

		SINSTANCE *instance = NULL;
		int count = SIMEX_open( fileName, 0, format, &instance );
		Marshal::FreeHGlobal( filePointer );
		filePointer = IntPtr::Zero;
		fileName = NULL;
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
		SINSTANCE *output = NULL;
		if ( !SIMEX_create( tempFileName, 39, &output ) )
		{
			Marshal::FreeHGlobal( tempFilePointer );
			tempFilePointer = IntPtr::Zero;
			throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error preparing audio output file \"{0}\" (SIMEX_create(): {1}).", tempFile, GetLastSIMEXError() );
		}
		Marshal::FreeHGlobal( tempFilePointer );
		tempFilePointer = IntPtr::Zero;
		tempFileName = NULL;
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
					info->sound[0]->playloc = 4096;
					m_Tracer->TraceNote( "Setting play location to streamed" );
				}
				else
				{
					info->sound[0]->playloc = 2048;
					m_Tracer->TraceNote( "Setting play location to RAM" );
				}

				info->sound[0]->samplerep = compression;
				m_Tracer->TraceNote( "Setting compression type to {0}. ", gcnew String( SIMEX_getsamplerepname( compression ) ) );

				if ( compression == 31 || compression == 28 )
				{
					if ( quality < 0 || quality > 100 )
					{
						throw gcnew BinaryAssetBuilderException( ErrorCode::InvalidArgument, "Audio file {0}: Quality parameter must be between 0 and 100", declaration );
					}
					info->sound[0]->quality = quality;
					m_Tracer->TraceNote( "Setting compression quality to {0}. ", quality );
				}

				if ( sampleRateSetting && ( *sampleRateSetting < 400 || *sampleRateSetting > 96000 ) )
				{
					throw gcnew BinaryAssetBuilderException( ErrorCode::InvalidArgument, "Audio file {0}: Sample rate must be between 400 and 96000", declaration );
				}
				int sampleRate = GetSupportedSampleRate( compression, sampleRateSetting ? *sampleRateSetting : info->sound[0]->samplerate );
				if ( info->sound[0]->samplerate != sampleRate )
				{
					m_Tracer->TraceNote( "Resampling from {0} to {1} ", info->sound[0]->samplerate, sampleRate );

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
					int result = SIMEX_filterssound( info->sound[0], SIMEX_FILTER_RESAMPLE, params );
					delete[] params;
					if ( result <= 0 )
					{
						throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error resampling sound {0} to {1} Hz. (SIMEX_filterssound(): {2}).", declaration, sampleRate, GetLastSIMEXError() );
					}

					if ( sampleRate != info->sound[0]->samplerate )
					{
						Console::WriteLine( "Warning: Downsampling of audio file {0} not completely sucessful. Wanted final sample of {1}Hz but got {2}Hz", declaration, sampleRate, info->sound[0]->samplerate );
					}
				}

				if ( info->sound[0] )
				{
					runtime->m_NumberOfChannels = info->sound[0]->channels;
					// A looped sound is written up to the end of its loop.
					runtime->m_NumberOfSamples = info->sound[0]->loopstart >= 0 ? info->sound[0]->loopend + 1 : info->sound[0]->numsamples;
					runtime->m_SampleRate = info->sound[0]->samplerate;
					if ( runtime->m_NumberOfChannels != 1 && runtime->m_NumberOfChannels != 2 && runtime->m_NumberOfChannels != 4 && runtime->m_NumberOfChannels != 6 )
					{
						Console::WriteLine( "Warning: Audio file {0} has {1} channels. The only supported channel counts are 1, 2, 4, and 6; sample will probably use only the first channel in the engine", declaration, runtime->m_NumberOfChannels );
					}
				}

				if (audioFile->m_Seekable)
				{
					if ( SIMEX_filterssound(info->sound[0], SIMEX_FILTER_SEEKABLE, NULL) < 0 )
					{
						throw gcnew BinaryAssetBuilderException(ErrorCode::InternalError, "Internal error creating seektable (SIMEX_filterssound(): {0}).", GetLastSIMEXError() );
					}
				}

				if ( !SIMEX_write( output, info, i ) )
				{
					throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error writing element {0} of \"{1}\" (SIMEX_write(): {2}).", i, tempFile, GetLastSIMEXError() );
				}
			}
		}

		String ^headerFile = tempFile + ".snr";
		if ( audioFile->m_Seekable )
		{
			String ^seekFile = tempFile + ".sek";
			IntPtr seekFilePointer = Marshal::StringToHGlobalAnsi( seekFile );
			GSTREAM *seekStream = gopen( (const char *)seekFilePointer.ToPointer() );
			Marshal::FreeHGlobal( seekFilePointer );
			// SIMEX omits the seek table for looped sounds and codecs without seeking.
			if ( seekStream )
			{
				AutoGSTREAMCloser seekStreamCloser( seekStream );
				unsigned int seekSize = (int)glen( seekStream );
				runtimeTracker.Push( (char **)&runtime->m_SeekData, seekSize );
				gread( seekStream, runtime->m_SeekData, seekSize );
				runtime->m_SeekDataSize = seekSize;
				runtimeTracker.Pop();
			}
		}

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
			if ( !headerStream )
			{
				throw gcnew BinaryAssetBuilderException( ErrorCode::InternalError, "Internal error reading \"{0}\".", headerFile );
			}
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

		Marshaler::EndianCorrect( *runtime, endian );
		FinalizeTracker( runtimeTracker, endian, buffer );
		return buffer;
	}

	virtual AssetBuffer ^ProcessInstance( InstanceDeclaration ^declaration );
	virtual unsigned int GetAllTypesHash();
	virtual unsigned int GetVersionNumber();
	ExtendedTypeInformation ^GetPathMusicExtendedTypeInformation( unsigned int typeId );
	ExtendedTypeInformation ^GetAudioFileExtendedTypeInformation( unsigned int typeId );
	ExtendedTypeInformation ^GetAudioMixerExtendedTypeInformation( unsigned int typeId );
	virtual ExtendedTypeInformation ^GetExtendedTypeInformation( unsigned int typeId );

private:
	rw::audio::core::System *m_sndSystem;
	CoreAllocatorWrapper *m_allocator;
	static String ^TempFilenameSuffix = "BinaryAssetBuilder.AudioCompiler.tempfile";
};

}
}
