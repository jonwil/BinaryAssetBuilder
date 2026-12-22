#pragma once

namespace Endian
{

class EndianHelper
{
public:
	bool IsBigEndian() const
	{
		return m_IsBigEndian;
	}

	void ByteSwap16( unsigned short &value )
	{
		unsigned char *src = (unsigned char *)&value;
		unsigned short swapped;
		unsigned char *dst = (unsigned char *)&swapped;
		dst[0] = src[1];
		dst[1] = src[0];
		value = swapped;
	}

	void ByteSwap32( unsigned int &value )
	{
		unsigned char *src = (unsigned char *)&value;
		unsigned int swapped;
		unsigned char *dst = (unsigned char *)&swapped;
		dst[0] = src[3];
		dst[1] = src[2];
		dst[2] = src[1];
		dst[3] = src[0];
		value = swapped;
	}

	EndianHelper( bool isBigEndian ) :
		m_IsBigEndian( isBigEndian )
	{
	}

	int EndianToPlatform( int value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( (unsigned int &)value );
		return value;
	}

	unsigned int EndianToPlatform( unsigned int value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( value );
		return value;
	}

	unsigned short EndianToPlatform( unsigned short value )
	{
		if ( m_IsBigEndian )
			ByteSwap16( value );
		return value;
	}

	float EndianToPlatform( float value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( (unsigned int &)value );
		return value;
	}

	void EndianCorrect( unsigned short &value )
	{
		if ( m_IsBigEndian )
			ByteSwap16( value );
	}

	void EndianCorrect( int &value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( (unsigned int &)value );
	}

	void EndianCorrect( unsigned char &value )
	{
	}

	void EndianCorrect( float &value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( (unsigned int &)value );
	}

	void EndianCorrect( unsigned int &value )
	{
		if ( m_IsBigEndian )
			ByteSwap32( value );
	}

private:
	bool m_IsBigEndian;
};

}
