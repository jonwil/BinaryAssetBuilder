namespace Marshaler
{

void Marshal( const char *text, Relo::AssetId &string, Relo::Tracker &tracker )
{
	Marshal( text, (Relo::String<char> &)string, tracker );
}

void Marshal( const char *text, Relo::DataBlob &object, Relo::Tracker &tracker )
{
	object.m_data = NULL;
	object.m_size = 0;
	FILE *file = fopen( text, "rb" );
	if ( file )
	{
		fseek( file, 0, SEEK_END );
		unsigned int size = ftell( file );
		object.m_size = size;
		tracker.Push( (char **)&object.m_data, size );
		fseek( file, 0, SEEK_SET );
		if ( fread( object.m_data, 1, size, file ) != size )
			object.m_size = 0;
		fclose( file );
		tracker.Pop();
	}
}

}

namespace DataInitializers
{

const float PI = 3.14159265359f;
const float LOGICFRAMES_PER_SECOND = 5.0f;
const float MSEC_PER_SECOND = 1000.0f;
const float RADS_PER_DEGREE = PI / 180.0;
const float LOGICFRAMES_PER_MSEC_REAL = LOGICFRAMES_PER_SECOND / MSEC_PER_SECOND;
const float LOGICFRAMES_PER_SECONDS_REAL = LOGICFRAMES_PER_SECOND;
const float SECONDS_PER_LOGICFRAME_REAL = 1.0 / LOGICFRAMES_PER_SECONDS_REAL;

}

namespace Marshaler
{

void Marshal( const char *text, unsigned short &object, Relo::Tracker &tracker )
{
	object = (unsigned short)strtoul( text, NULL, IsHexadecimal( text ) ? 16 : 10 );
}

void Marshal( const char *text, int &object, Relo::Tracker &tracker )
{
	object = IsHexadecimal( text ) ? (int)strtoul( text, NULL, 16 ) : strtol( text, NULL, 10 );
}

void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker )
{
	object = strtoul( text, NULL, IsHexadecimal( text ) ? 16 : 10 );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker )
{
	object = (float)atof( text );
}

void Marshal( const char *text, unsigned char &object, Relo::Tracker &tracker )
{
	object = (unsigned char)strtoul( text, NULL, IsHexadecimal( text ) ? 16 : 10 );
}

void Marshal( const char *text, SageTime &object, Relo::Tracker &tracker, const TimeTag & )
{
	const int count = 2;
	const char *suffixes[count] = { "ms", "s" };
	const float scales[count] = { 0.001f, 1.0f };
	float scale = 1.0f;
	const char *suffix = NULL;
	for ( int i = 0; i < count; i++ )
	{
		suffix = strstr( text, suffixes[i] );
		if ( suffix )
		{
			scale = scales[i];
			break;
		}
	}
	std::vector<char> buffer( strlen( text ) + 1 );
	char *number = &buffer[0];
	strcpy( number, text );
	if ( suffix )
		number[suffix - text] = 0;
	float value = (float)atof( number );
	value *= scale;
	object.Value = value;
}

}
