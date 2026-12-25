#pragma once

class ENDIAN
{
public:
	template <typename T> static void FromBig( T &dst, unsigned char *src )
	{
		Reverse( dst, reinterpret_cast< T & >( *src ) );
	}

	template <typename T, typename U> static void FromBig( T &dst, U *src )
	{
		U &value = *src;
		Reverse( dst, value );
	}

	template <typename T, typename U> static void FromBig( T &dst, U src )
	{
		Reverse( dst, src );
	}

	template <typename T, typename U> static void FromLittle( T &dst, U src )
	{
		Copy( dst, src );
	}

	template <typename T, typename U> static void ToBig( T &dst, const U &src )
	{
		Reverse( dst, src );
	}

private:
	template <typename T, typename U> static void Copy( T &dst, U src )
	{
		if ( sizeof( T ) == 1 && sizeof( U ) == 1 )
		{
			*( char * )&dst = *( char * )&src;
		}
		else if ( sizeof( T ) == 2 && sizeof( U ) == 2 )
		{
			*( short * )&dst = *( short * )&src;
		}
		else if ( sizeof( T ) == 4 && sizeof( U ) == 2 )
		{
			*( unsigned int * )&dst = *( unsigned short * )&src;
		}
		else if ( sizeof( T ) == 4 && sizeof( U ) == 4 )
		{
			*( int * )&dst = *( int * )&src;
		}
		else if ( sizeof( T ) == 4 && sizeof( U ) == 8 )
		{
			*( int * )&dst = *( int * )&src;
		}
		else if ( sizeof( T ) == 2 && sizeof( U ) == 4 )
		{
			*( short * )&dst = *( short * )&src;
		}
	}

	template <typename T, typename U> static void Reverse( T &dst, U &src )
	{
		if ( sizeof( T ) == 1 && sizeof( U ) == 1 )
		{
			( ( char * )&dst )[0] = ( ( char * )&src )[0];
		}
		else if ( sizeof( T ) == 2 && sizeof( U ) == 2 )
		{
			( ( char * )&dst )[0] = ( ( char * )&src )[1];
			( ( char * )&dst )[1] = ( ( char * )&src )[0];
		}
		else if ( sizeof( T ) == 2 && sizeof( U ) == 4 )
		{
			( ( char * )&dst )[0] = ( ( char * )&src )[1];
			( ( char * )&dst )[1] = ( ( char * )&src )[0];
		}
		else if ( sizeof( T ) == 4 && sizeof( U ) == 4 )
		{
			( ( char * )&dst )[0] = ( ( char * )&src )[3];
			( ( char * )&dst )[1] = ( ( char * )&src )[2];
			( ( char * )&dst )[2] = ( ( char * )&src )[1];
			( ( char * )&dst )[3] = ( ( char * )&src )[0];
		}
		else if ( sizeof( T ) == 4 && sizeof( U ) == 8 )
		{
			( ( char * )&dst )[0] = ( ( char * )&src )[3];
			( ( char * )&dst )[1] = ( ( char * )&src )[2];
			( ( char * )&dst )[2] = ( ( char * )&src )[1];
			( ( char * )&dst )[3] = ( ( char * )&src )[0];
		}
		else if ( sizeof( T ) == 8 && sizeof( U ) == 8 )
		{
			Reverse8_8( dst, src );
		}
	}

	template <typename T, typename U> static void Reverse8_8( T &dst, U &src )
	{
		( ( char * )&dst )[0] = ( ( char * )&src )[7];
		( ( char * )&dst )[1] = ( ( char * )&src )[6];
		( ( char * )&dst )[2] = ( ( char * )&src )[5];
		( ( char * )&dst )[3] = ( ( char * )&src )[4];
		( ( char * )&dst )[4] = ( ( char * )&src )[3];
		( ( char * )&dst )[5] = ( ( char * )&src )[2];
		( ( char * )&dst )[6] = ( ( char * )&src )[1];
		( ( char * )&dst )[7] = ( ( char * )&src )[0];
	}
};
