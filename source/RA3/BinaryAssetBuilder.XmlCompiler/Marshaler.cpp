#include <math.h>

namespace Marshaler
{

void Marshal( const char *text, Relo::AssetId &string, Relo::Tracker &tracker )
{
	Marshal( text, (Relo::String<char> &)string, tracker );
}

void Marshal( IValue *value, Relo::DataBlob &object, Relo::Tracker &tracker )
{
	object.m_data = NULL;
	object.m_size = 0;
	if ( !value )
		return;
	FILE *file = _wfopen( static_cast<Value *>( value )->GetFileName(), L"rb" );
	value->Release();
	if ( file )
	{
		fseek( file, 0, SEEK_END );
		unsigned int size = ftell( file );
		object.m_size = size;
		tracker.Push( &object.m_data, 1, size );
		fseek( file, 0, SEEK_SET );
		if ( fread( object.m_data, 1, size, file ) != size )
			object.m_size = 0;
		fclose( file );
		tracker.Pop();
	}
}

void Initialize( SageBinaryData::RandomVariable &object, Relo::Tracker &tracker, float low, float high, DistributionType type )
{
	object.m_Type = type;
	object.m_Low = low;
	object.m_High = high;
}

}

#include "DataInitializers.h"

namespace DataInitializers
{

void Initialize( float &object, const char *text, const TimeTag & )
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
	object = value * scale;
}

void Initialize( float &object, const char *text, const AngleTag & )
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
	std::vector<char> buffer( strlen( text ) + 1 );
	char *number = &buffer[0];
	strcpy( number, text );
	if ( suffix )
		number[suffix - text] = 0;
	float value = (float)atof( number );
	object = value * scale;
}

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

void Marshal( const char *text, char &object, Relo::Tracker &tracker )
{
	object = (char)strtol( text, NULL, IsHexadecimal( text ) ? 16 : 10 );
}

void Marshal( const char *text, signed char &object, Relo::Tracker &tracker )
{
	object = (signed char)strtol( text, NULL, IsHexadecimal( text ) ? 16 : 10 );
}

void Marshal( const char *text, short &object, Relo::Tracker &tracker )
{
	object = (short)strtol( text, NULL, IsHexadecimal( text ) ? 16 : 10 );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const TimeTag &tag )
{
	DataInitializers::Initialize( object, text, tag );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const AngleTag &tag )
{
	DataInitializers::Initialize( object, text, tag );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const PercentageTag & )
{
	float value = (float)atof( text );
	object = value * 0.01f;
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const VelocityTag & )
{
	float value = (float)atof( text );
	object = DataInitializers::SECONDS_PER_LOGICFRAME_REAL * value;
}

void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker, const DurationTag & )
{
	float value = (float)atof( text );
	object = (unsigned int)ceilf( DataInitializers::LOGICFRAMES_PER_MSEC_REAL * value );
}

void Marshal( const char *text, float &object, Relo::Tracker &tracker, const PositiveNonZeroRealTag & )
{
	Marshal( text, object, tracker );
	if ( object < 0.0f )
		throw gcnew BinaryAssetBuilder::BinaryAssetBuilderException( BinaryAssetBuilder::ErrorCode::XmlFormattingError, "Value should be >= 0" );
}

void Marshal( INode *node, unsigned int &object, Relo::Tracker &tracker, const ColorTag & )
{
	if ( node )
	{
		unsigned char red = 0;
		unsigned char green = 0;
		unsigned char blue = 0;
		unsigned char alpha = 0;
		Marshal( node->GetAttributeValue( "R", "0" ), red, tracker );
		Marshal( node->GetAttributeValue( "G", "0" ), green, tracker );
		Marshal( node->GetAttributeValue( "B", "0" ), blue, tracker );
		Marshal( node->GetAttributeValue( "A", "255" ), alpha, tracker );
		object = ( ( ( ( alpha << 8 ) | red ) << 8 ) | green ) << 8 | blue;
	}
}

void Marshal( const char *text, unsigned int &object, Relo::Tracker &tracker, const StringHashTag & )
{
	object = FastHash( text, strlen( text ) );
}

void EndianCorrect( void *&pointer, Endian::EndianHelper &endian )
{
}

void Marshal( INode *node, SageMathOnly::Math::Vector2 &object, Relo::Tracker &state, const VectorHack &tag )
{
	if ( node )
	{
		Marshal( node->GetAttributeValue( "x", "0.0" ), object[0], state );
		Marshal( node->GetAttributeValue( "y", "0.0" ), object[1], state );
	}
}

void Marshal( INode *node, SageMathOnly::Math::Vector3 &object, Relo::Tracker &state, const VectorHack &tag )
{
	if ( node )
	{
		Marshal( node->GetAttributeValue( "x", "0.0" ), object[0], state );
		Marshal( node->GetAttributeValue( "y", "0.0" ), object[1], state );
		Marshal( node->GetAttributeValue( "z", "0.0" ), object[2], state );
	}
}

void Marshal( INode *node, SageMathOnly::Math::Vector4 &object, Relo::Tracker &state, const VectorHack &tag )
{
	if ( node )
	{
		Marshal( node->GetAttributeValue( "x", "0.0" ), object[0], state );
		Marshal( node->GetAttributeValue( "y", "0.0" ), object[1], state );
		Marshal( node->GetAttributeValue( "z", "0.0" ), object[2], state );
		Marshal( node->GetAttributeValue( "w", "0.0" ), object[3], state );
	}
}

void Marshal( INode *node, SageMathOnly::Math::Quaternion &object, Relo::Tracker &state, const VectorHack &tag )
{
	if ( node )
	{
		Marshal( node->GetAttributeValue( "x", "0.0" ), object[0], state );
		Marshal( node->GetAttributeValue( "y", "0.0" ), object[1], state );
		Marshal( node->GetAttributeValue( "z", "0.0" ), object[2], state );
		Marshal( node->GetAttributeValue( "w", "0.0" ), object[3], state );
	}
}

}
