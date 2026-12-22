#pragma once

class WWQuat
{
public:
	float X;
	float Y;
	float Z;
	float W;

	WWQuat()
	{
	}

	explicit WWQuat( bool init )
	{
		if ( init )
		{
			X = 0.0f;
			Y = 0.0f;
			Z = 0.0f;
			W = 1.0f;
		}
	}

	explicit WWQuat( float a, float b, float c, float d )
	{
		X = a;
		Y = b;
		Z = c;
		W = d;
	}

	WWQuat &operator=( const WWQuat &source );

	float &operator[]( int i )
	{
		return ( &X )[i];
	}

	const float &operator[]( int i ) const
	{
		return ( &X )[i];
	}

	void PostMultiply( const WWQuat &q );
};

WWQuat Inverse( const WWQuat &a );
WWQuat Conjugate( const WWQuat &a );
WWQuat operator+( const WWQuat &a, const WWQuat &b );
WWQuat operator-( const WWQuat &a, const WWQuat &b );
WWQuat operator*( float scl, const WWQuat &a );
WWQuat operator*( const WWQuat &a, float scl );
WWQuat operator*( const WWQuat &a, const WWQuat &b );
WWQuat operator/( const WWQuat &a, const WWQuat &b );
void Slerp( WWQuat &res, const WWQuat &p, const WWQuat &q, float alpha );
