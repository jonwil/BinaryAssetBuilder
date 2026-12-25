namespace Marshaler
{

void Marshal( INode *node, SageBinaryData::W3DMeshMarshalerHelper &object, Relo::Tracker &state )
{
}

namespace Utils
{

inline unsigned int Tokenize( std::auto_ptr<char> &buffer, const char *text )
{
	// SDK bug: the auto_ptr frees the array with delete, not delete[].
	buffer.reset( new char[strlen( text ) + 1] );
	char *dest = buffer.get();
	unsigned int count = 0;
	while ( *text )
	{
		while ( isspace( (unsigned char)*text ) && *text )
		{
			text++;
		}
		if ( !*text )
			break;
		while ( !isspace( (unsigned char)*text ) && *text )
		{
			*dest++ = *text++;
		}
		*dest++ = 0;
		count++;
	}
	return count;
}

inline char CharToLower( char src )
{
	return (char)tolower( src );
}

}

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
		object.m_size = tracker.ByteSwapped( size );
		tracker.Push( (char **)&object.m_data, size );
		fseek( file, 0, SEEK_SET );
		if ( fread( object.m_data, 1, size, file ) != size )
			object.m_size = 0;
		fclose( file );
		tracker.Pop();
	}
}

void Marshal( INode *node, SageBinaryData::BaseAssetType &object, Relo::Tracker &tracker )
{
	if ( !node )
		return;
	node->Release();
}

void Marshal( INode *node, SageBinaryData::BaseInheritableAsset &object, Relo::Tracker &tracker )
{
	if ( !node )
		return;
	Marshal( node, (SageBinaryData::BaseAssetType &)object, tracker );
}

const float PI = 3.14159265359f;
const float LOGICFRAMES_PER_SECOND = 5.0f;
const float MSEC_PER_SECOND = 1000.0f;
const float RADS_PER_DEGREE = PI / 180.0;
const float LOGICFRAMES_PER_MSEC_REAL = LOGICFRAMES_PER_SECOND / MSEC_PER_SECOND;
const float LOGICFRAMES_PER_SECONDS_REAL = LOGICFRAMES_PER_SECOND;
const float SECONDS_PER_LOGICFRAME_REAL = 1.0 / LOGICFRAMES_PER_SECONDS_REAL;

void Marshal( const char *text, unsigned short &object, Relo::Tracker &tracker )
{
	Marshal( text, object, NullState() );
	tracker.EndianCorrect( object );
}

void Marshal( const char *text, short &object, Relo::Tracker &tracker )
{
	Marshal( text, object, NullState() );
	tracker.EndianCorrect( (unsigned short &)object );
}

void Marshal( const char *text, int &object, Relo::Tracker &tracker )
{
	Marshal( text, object, NullState() );
	tracker.EndianCorrect( (unsigned int &)object );
}

void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker )
{
	Marshal( text, object, NullState() );
	tracker.EndianCorrect( object );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker )
{
	Marshal( text, object, NullState() );
	tracker.EndianCorrect( (unsigned int &)object );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const PercentageTag & )
{
	Marshal( text, object, NullState() );
	object *= 0.01f;
	tracker.EndianCorrect( (unsigned int &)object );
}

void Marshal( const char *text, float *&object, Relo::Tracker &tracker, const PercentageTag &dummy )
{
	if ( !text )
		return;
	tracker.Push( &object );
	Marshal( text, *object, tracker, dummy );
	tracker.Pop();
}

// SDK bug: a percentage given as an element is neither scaled to a fraction nor put in the target's byte order.
void Marshal( INode *node, float &object, Relo::Tracker &tracker, const PercentageTag & )
{
	if ( !node )
		return;
	Marshal( node->GetValue(), object, NullState() );
	node->Release();
}

// SDK bug: nothing is pushed for the value, so it is written through the pointer while that is still null.
void Marshal( INode *node, float *&object, Relo::Tracker &tracker, const PercentageTag &dummy )
{
	if ( !node )
		return;
	Marshal( node->GetValue(), *object, tracker, dummy );
	node->Release();
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const PositiveNonZeroRealTag & )
{
	Marshal( text, object, NullState() );
	if ( object < 0.0 )
		throw gcnew BinaryAssetBuilder::BinaryAssetBuilderException( BinaryAssetBuilder::ErrorCode::XmlFormattingError, "Value should be >= 0" );
	tracker.EndianCorrect( (unsigned int &)object );
}

// SDK bug: nothing is pushed for the value, so it is written through the pointer while that is still null.
void Marshal( const char *text, float *&object, Relo::Tracker &tracker, const PositiveNonZeroRealTag &dummy )
{
	Marshal( text, *object, tracker, dummy );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const AngleTag & )
{
	Marshal( text, object, NullState() );
	object *= RADS_PER_DEGREE;
	tracker.EndianCorrect( object );
}

void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker, const DurationTag & )
{
	Marshal( text, object, NullState() );
	object = (unsigned int)ceilf( (float)object * LOGICFRAMES_PER_MSEC_REAL );
	tracker.EndianCorrect( object );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const VelocityTag & )
{
	Marshal( text, object, NullState() );
	object *= SECONDS_PER_LOGICFRAME_REAL;
	tracker.EndianCorrect( object );
}

void Marshal( const char *text, TextureFileData &texture, Relo::Tracker &tracker )
{
}

void Marshal( const char *text, SageBinaryData::AudioFileRuntime &runtimeData, Relo::Tracker &tracker )
{
}

void Marshal( INode *node, Color &object, Relo::Tracker &tracker )
{
	if ( !node )
		return;
	Marshal( node->GetAttributeValue( "R", "0" ), object.components.r, tracker );
	Marshal( node->GetAttributeValue( "G", "0" ), object.components.g, tracker );
	Marshal( node->GetAttributeValue( "B", "0" ), object.components.b, tracker );
	Marshal( node->GetAttributeValue( "A", "255" ), object.components.a, tracker );
	node->Release();
	tracker.EndianCorrect( object.intColor );
}

void Marshal( const char *text, StringHash &object, Relo::Tracker &tracker )
{
	object.m_Value = tracker.ByteSwapped( FastHash( text, strlen( text ) ) );
}

void Marshal( const char *text, SageAngle &object, Relo::Tracker &tracker )
{
	const int count = 2;
	const char *suffixes[count] = { "r", "d" };
	const float scales[count] = { 1.0f, PI / 180.0 };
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
	// SDK bug: the auto_ptr frees the array with delete, not delete[].
	std::auto_ptr<char> buffer( new char[strlen( text ) + 1] );
	char *number = buffer.get();
	strcpy( number, text );
	if ( suffix )
		number[suffix - text] = 0;
	float value = (float)atof( number );
	value *= scale;
	object.Value = tracker.ByteSwapped( value );
}

void Marshal( const char *text, SageTime &object, Relo::Tracker &tracker )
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
	// SDK bug: the auto_ptr frees the array with delete, not delete[].
	std::auto_ptr<char> buffer( new char[strlen( text ) + 1] );
	char *number = buffer.get();
	strcpy( number, text );
	if ( suffix )
		number[suffix - text] = 0;
	float value = (float)atof( number );
	value *= scale;
	object.Value = tracker.ByteSwapped( value );
}

void Initialize( Coord3D &object, Relo::Tracker &tracker, float x, float y, float z )
{
	object.x = tracker.ByteSwapped( x );
	object.y = tracker.ByteSwapped( y );
	object.z = tracker.ByteSwapped( z );
}

void Initialize( Coord2D &object, Relo::Tracker &tracker, float x, float y )
{
	object.x = tracker.ByteSwapped( x );
	object.y = tracker.ByteSwapped( y );
}

void Initialize( Vector4 &object, Relo::Tracker &tracker, float x, float y, float z, float w )
{
	object.X = tracker.ByteSwapped( x );
	object.Y = tracker.ByteSwapped( y );
	object.Z = tracker.ByteSwapped( z );
	object.W = tracker.ByteSwapped( w );
}

void Initialize( Vector3 &object, Relo::Tracker &tracker, float x, float y, float z )
{
	object.X = tracker.ByteSwapped( x );
	object.Y = tracker.ByteSwapped( y );
	object.Z = tracker.ByteSwapped( z );
}

void Initialize( Vector2 &object, Relo::Tracker &tracker, float x, float y )
{
	object.X = tracker.ByteSwapped( x );
	object.Y = tracker.ByteSwapped( y );
}

void Initialize( Quaternion &object, Relo::Tracker &tracker, float x, float y, float z, float w )
{
	object.X = tracker.ByteSwapped( x );
	object.Y = tracker.ByteSwapped( y );
	object.Z = tracker.ByteSwapped( z );
	object.W = tracker.ByteSwapped( w );
}

void Initialize( Color &object, Relo::Tracker &tracker, unsigned char r, unsigned char g, unsigned char b, unsigned char a )
{
	object.components.r = r;
	object.components.g = g;
	object.components.b = b;
	object.components.a = a;
	tracker.EndianCorrect( object.intColor );
}

void Initialize( RGBColor &object, Relo::Tracker &tracker, float r, float g, float b )
{
	object.R = tracker.ByteSwapped( r );
	object.G = tracker.ByteSwapped( g );
	object.B = tracker.ByteSwapped( b );
}

void Initialize( SageBinaryData::RandomVariable &object, Relo::Tracker &tracker, float low, float high, DistributionType type )
{
	object.m_Type = (DistributionType)tracker.ByteSwapped( type );
	object.m_Low = tracker.ByteSwapped( low );
	object.m_High = tracker.ByteSwapped( high );
}

}
