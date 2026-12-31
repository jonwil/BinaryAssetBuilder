#include "Stdafx.h"
#include "AnimationCompression.h"
#include <math.h>
#include "WWQuat.h"

#define WWMATH_EPSILON 0.0001f
#define WWMATH_PI 3.141592654f
#define DEG_TO_RAD( x ) ( ( x ) * WWMATH_PI / 180.0 )

#define FILTER_TABLE_SIZE ( 256 )
#define FILTER_TABLE_GEN_START ( 16 )
#define FILTER_TABLE_GEN_SIZE ( FILTER_TABLE_SIZE - FILTER_TABLE_GEN_START )

WWQuat Inverse( const WWQuat &a )
{
	return WWQuat( -a[0], -a[1], -a[2], a[3] );
}

WWQuat Conjugate( const WWQuat &a )
{
	return WWQuat( -a[0], -a[1], -a[2], a[3] );
}

WWQuat operator+( const WWQuat &a, const WWQuat &b )
{
	return WWQuat( a[0] + b[0], a[1] + b[1], a[2] + b[2], a[3] + b[3] );
}

WWQuat operator-( const WWQuat &a, const WWQuat &b )
{
	return WWQuat( a[0] - b[0], a[1] - b[1], a[2] - b[2], a[3] - b[3] );
}

WWQuat operator*( float scl, const WWQuat &a )
{
	return WWQuat( scl * a[0], scl * a[1], scl * a[2], scl * a[3] );
}

WWQuat operator*( const WWQuat &a, float scl )
{
	return scl * a;
}

WWQuat operator*( const WWQuat &a, const WWQuat &b )
{
	return WWQuat
	(
		a.W * b.X + b.W * a.X + ( a.Y * b.Z - b.Y * a.Z ),
		a.W * b.Y + b.W * a.Y - ( a.X * b.Z - b.X * a.Z ),
		a.W * b.Z + b.W * a.Z + ( a.X * b.Y - b.X * a.Y ),
		a.W * b.W - ( a.X * b.X + a.Y * b.Y + a.Z * b.Z )
	);
}

WWQuat operator/( const WWQuat &a, const WWQuat &b )
{
	return a * Inverse( b );
}

void Slerp( WWQuat &res, const WWQuat &p, const WWQuat &q, float alpha )
{
	float beta;
	float theta;
	float cos_t;
	float oo_sin_t;
	int qflip;

	cos_t = p.X * q.X + p.Y * q.Y + p.Z * q.Z + p.W * q.W;

	if ( cos_t < 0.0f )
	{
		cos_t = -cos_t;
		qflip = true;
	}
	else
	{
		qflip = false;
	}

	if ( 1.0 - cos_t < WWMATH_EPSILON * WWMATH_EPSILON )
	{
		beta = 1.0 - alpha;
	}
	else
	{
		theta = acos( cos_t );
		float sin_t = sin( theta );
		oo_sin_t = 1.0 / sin_t;
		beta = sin( theta - alpha * theta ) * oo_sin_t;
		alpha = sin( alpha * theta ) * oo_sin_t;
	}

	if ( qflip )
		alpha = -alpha;

	res.X = beta * p.X + alpha * q.X;
	res.Y = beta * p.Y + alpha * q.Y;
	res.Z = beta * p.Z + alpha * q.Z;
	res.W = beta * p.W + alpha * q.W;
}

void WWQuat::PostMultiply( const WWQuat &q )
{
	WWQuat a( *this );
	X = a.W * q.X + q.W * a.X + ( a.Y * q.Z - q.Y * a.Z );
	Y = a.W * q.Y + q.W * a.Y - ( a.X * q.Z - q.X * a.Z );
	Z = a.W * q.Z + q.W * a.Z + ( a.X * q.Y - q.X * a.Y );
	W = a.W * q.W - ( a.X * q.X + a.Y * q.Y + a.Z * q.Z );
}

WWQuat &WWQuat::operator=( const WWQuat &source )
{
	X = source[0];
	Y = source[1];
	Z = source[2];
	W = source[3];

	return *this;
}

static float filtertable[FILTER_TABLE_SIZE] =
{
	0.00000001f,
	0.0000001f,
	0.000001f,
	0.00001f,
	0.0001f,
	0.001f,
	0.01f,
	0.1f,
	1.0f,
	10.0f,
	100.0f,
	1000.0f,
	10000.0f,
	100000.0f,
	1000000.0f,
	10000000.0f,
};

static bool _initTable()
{
	for ( int i = 0; i < FILTER_TABLE_GEN_SIZE; i++ )
	{
		float ratio = i;
		ratio /= ( (float)FILTER_TABLE_GEN_SIZE );
		filtertable[i + FILTER_TABLE_GEN_START] = 1.0 - (float)sin( DEG_TO_RAD( 90.0 * ratio ) );
	}
	return true;
}

static bool initTable = _initTable();

static int FindUselessPacket( const eastl::vector<SrcFrame> &anim, float delta, unsigned int start )
{
	if ( anim.size() < 2 )
		return -1;

	if ( anim.size() == 2 )
	{
		if ( anim[1].m_BinaryMove )
			return -1;

		if ( delta >= 0.0f )
		{
			for ( unsigned int i = 0; i < anim[0].m_Values.size(); i++ )
			{
				float diff = anim[1].m_Values[i] - anim[0].m_Values[i];
				if ( fabs( diff ) > delta )
					return -1;
			}
		}
		return 1;
	}

	unsigned int bestPacket = 0;
	float bestError = FLT_MAX;
	for ( unsigned int i = start; i < anim.size() - 2; i++ )
	{
		if ( anim[i].m_BinaryMove )
			continue;

		// Without this packet the jump to it would become a movement.
		if ( anim[i + 1].m_BinaryMove )
			continue;

		if ( anim[i + 2].m_BinaryMove )
			continue;

		const SrcFrame &prev = anim[i];
		const SrcFrame &cur = anim[i + 1];
		const SrcFrame &next = anim[i + 2];
		float alpha = (float)( cur.m_Frame - prev.m_Frame ) / (float)( next.m_Frame - prev.m_Frame );
		float maxError = 0.0f;
		for ( unsigned int j = 0; j < prev.m_Values.size(); j++ )
		{
			float error = prev.m_Values[j] + alpha * ( next.m_Values[j] - prev.m_Values[j] ) - cur.m_Values[j];
			float absError = fabs( error );
			if ( absError > maxError )
				maxError = absError;
		}

		if ( maxError < delta )
			return i + 1;

		if ( maxError < bestError )
		{
			bestPacket = i + 1;
			bestError = maxError;
		}
	}

	if ( delta < 0.0f && bestPacket != 0 )
		return bestPacket;
	return -1;
}

static WWQuat GetQ( const eastl::vector<float> &src )
{
	return WWQuat( src[0], src[1], src[2], src[3] );
}

static int FindUselessPacketQ( const eastl::vector<SrcFrame> &anim, float delta, unsigned int start )
{
	if ( anim.size() < 2 )
		return -1;

	if ( anim.size() == 2 )
	{
		if ( anim[1].m_BinaryMove )
			return -1;

		if ( delta >= 0.0f )
		{
			WWQuat q0 = GetQ( anim[0].m_Values );
			WWQuat q1 = GetQ( anim[1].m_Values );
			WWQuat diff( true );
			diff = Inverse( q0 ) * q1;
			if ( fabs( diff.W ) < 1.0 )
			{
				if ( acos( fabs( diff.W ) ) * 2.0 > delta )
					return -1;
			}
		}
		return 1;
	}

	unsigned int bestPacket = 0;
	float bestError = FLT_MAX;
	for ( unsigned int i = start; i < anim.size() - 2; i++ )
	{
		if ( anim[i].m_BinaryMove )
			continue;

		// Without this packet the jump to it would become a movement.
		if ( anim[i + 1].m_BinaryMove )
			continue;

		if ( anim[i + 2].m_BinaryMove )
			continue;

		const SrcFrame &prev = anim[i];
		const SrcFrame &cur = anim[i + 1];
		const SrcFrame &next = anim[i + 2];
		float alpha = (float)( cur.m_Frame - prev.m_Frame ) / (float)( next.m_Frame - prev.m_Frame );
		WWQuat q0 = GetQ( anim[i].m_Values );
		WWQuat q1 = GetQ( anim[i + 1].m_Values );
		WWQuat q2 = GetQ( anim[i + 2].m_Values );
		WWQuat interpolated;
		Slerp( interpolated, q0, q2, alpha );
		WWQuat diff( true );
		diff = Inverse( q1 ) * interpolated;
		if ( fabs( diff.W ) >= 1.0 )
			return i + 1;

		float error = acos( fabs( diff.W ) ) * 2.0;
		if ( error <= delta )
			return i + 1;

		if ( error < bestError )
		{
			bestPacket = i + 1;
			bestError = error;
		}
	}

	if ( delta < 0.0f && bestPacket != 0 )
		return bestPacket;
	return -1;
}

CompressedTimecoded *CompressedTimecoded::Compress( const SageBinaryData::AnimationChannelBase &srcCh, const eastl::vector<SrcFrame> &src, const SageBinaryData::W3DAnimation::CompressionSettings &settings )
{
	CompressedTimecoded *channel = new CompressedTimecoded;
	channel->m_Type = srcCh.m_Type;
	channel->m_Pivot = srcCh.m_Pivot;
	channel->m_Frames = src;

	unsigned int minFrames = (unsigned int)( (float)src.size() * settings.m_ForceReductionRate );
	if ( minFrames < 1 )
		minFrames = 1;
	unsigned int start = 0;

	if ( channel->m_Type == SageBinaryData::AnimationChannelType_Orientation )
	{
		float tolerance = settings.m_MaxRotationError;
		while ( channel->m_Frames.size() > minFrames || tolerance >= 0.0f )
		{
			int packet = FindUselessPacketQ( channel->m_Frames, tolerance, start );
			if ( packet < 0 )
			{
				if ( tolerance < 0.0f )
					break;
				tolerance = -1.0f;
				start = 0;
			}
			else
			{
				channel->m_Frames.erase( channel->m_Frames.begin() + packet );
				// Up to here every packet was needed, and still is.
				start = tolerance >= 0.0f && packet > 2 ? packet - 2 : 0;
			}
		}
	}
	else
	{
		float tolerance = channel->m_Type == SageBinaryData::AnimationChannelType_Visibility ? settings.m_MaxVisibilityError : settings.m_MaxTranslationError;
		while ( channel->m_Frames.size() > minFrames || tolerance >= 0.0f )
		{
			int packet = FindUselessPacket( channel->m_Frames, tolerance, start );
			if ( packet < 0 )
			{
				if ( tolerance < 0.0f )
					break;
				tolerance = -1.0f;
				start = 0;
			}
			else
			{
				channel->m_Frames.erase( channel->m_Frames.begin() + packet );
				// Up to here every packet was needed, and still is.
				start = tolerance >= 0.0f && packet > 2 ? packet - 2 : 0;
			}
		}
	}

	return channel;
}

unsigned int CompressedTimecoded::EstimateSize() const
{
	if ( m_Frames.empty() )
		return 0;
	return m_Frames.size() * ( m_Frames[0].m_Values.size() * sizeof( float ) + sizeof( unsigned short ) );
}

void CompressedTimecoded::WriteOut( Relo::Tracker &tracker, Endian::EndianHelper &helper, SageBinaryData::AnimationChannelTimecoded *&dst ) const
{
	tracker.Push( &dst );
	dst->m_typeId = helper.EndianToPlatform( SageBinaryData::AnimationChannelTimecoded::TypeId );
	dst->m_Type = (SageBinaryData::AnimationChannelType)helper.EndianToPlatform( (int)m_Type );
	dst->m_NumFrames = helper.EndianToPlatform( m_Frames.size() );
	unsigned int vectorLen = m_Frames.empty() ? 1 : m_Frames[0].m_Values.size();
	dst->m_VectorLen = helper.EndianToPlatform( vectorLen );
	dst->m_Pivot = helper.EndianToPlatform( m_Pivot );
	dst->m_Values.m_count = helper.EndianToPlatform( m_Frames.size() * vectorLen );
	dst->m_FrameAndBinaryFlag.m_count = helper.EndianToPlatform( m_Frames.size() );

	if ( !m_Frames.empty() )
	{
		tracker.Push( &dst->m_Values.m_items, m_Frames.size() * vectorLen );
		tracker.Pop();
		float *values = dst->m_Values.m_items;

		tracker.Push( &dst->m_FrameAndBinaryFlag.m_items, m_Frames.size() );
		tracker.Pop();
		unsigned short *frames = dst->m_FrameAndBinaryFlag.m_items;

		for ( unsigned int i = 0; i < m_Frames.size(); i++ )
		{
			const SrcFrame &frame = m_Frames[i];
			unsigned short frameAndFlag = (unsigned short)frame.m_Frame;
			if ( frame.m_BinaryMove )
				frameAndFlag |= 0x8000;
			*frames++ = helper.EndianToPlatform( frameAndFlag );

			for ( unsigned int j = 0; j < frame.m_Values.size(); j++ )
			{
				*values++ = helper.EndianToPlatform( frame.m_Values[j] );
			}
		}
	}

	tracker.Pop();
}

float CompressedAdaptiveDelta::CompressFrame( Frame &dst, int filter, float *val, float scale, float *curPrevVal, bool *excessError, float maxError, float limit )
{
	dst.m_Filter = filter;
	int maxDelta = m_NumBits == 4 ? 8 : 128;
	float prevVal = val[0];
	float totalError = 0.0f;
	float filterScale = filtertable[filter] * scale;
	if ( maxDelta == 128 )
		filterScale /= 16.0f;

	float invFilterScale = 1.0 / filterScale;
	for ( int i = 1; i <= 16; i++ )
	{
		float diff = val[i] - prevVal;
		float absDiff = fabs( diff );
		int delta = (int)floor( absDiff * invFilterScale + 0.5f );
		if ( val[i] < prevVal )
		{
			delta = -delta;
			if ( delta < -maxDelta )
				delta = -maxDelta;
		}
		else if ( delta >= maxDelta )
		{
			delta = maxDelta - 1;
		}

		float error = prevVal + delta * filterScale - val[i];
		float absError = fabs( error );
		dst.m_Values[i - 1] = delta;
		prevVal += delta * filterScale;
		totalError += absError;
		if ( excessError && absError > maxError )
			*excessError = true;
		if ( !curPrevVal && totalError >= limit )
			break;
	}

	if ( curPrevVal )
		*curPrevVal = prevVal;
	return totalError;
}

CompressedAdaptiveDelta *CompressedAdaptiveDelta::Compress( const SageBinaryData::AnimationChannelBase &srcCh, const eastl::vector<SrcFrame> &src, const SageBinaryData::W3DAnimation::CompressionSettings &settings )
{
	if ( src.size() < 2 )
		return NULL;

	// This format cannot hold binary movements.
	for ( eastl::vector<SrcFrame>::const_iterator it = src.begin(); it != src.end(); ++it )
	{
		if ( it->m_BinaryMove )
			return NULL;
	}

	CompressedAdaptiveDelta *channel = new CompressedAdaptiveDelta;
	channel->m_Type = srcCh.m_Type;
	channel->m_Pivot = srcCh.m_Pivot;

	float maxDelta = 0.0f;
	for ( eastl::vector<SrcFrame>::const_iterator it = src.begin() + 1; it != src.end(); ++it )
	{
		for ( unsigned int i = 0; i < it->m_Values.size(); i++ )
		{
			float delta = fabs( it->m_Values[i] - it[-1].m_Values[i] );
			if ( delta > maxDelta )
				maxDelta = delta;
		}
	}
	channel->m_Scale = maxDelta / 7.0;

	unsigned int vectorLen = src[0].m_Values.size();
	channel->m_VectorLen = vectorLen;
	for ( unsigned int i = 0; i < vectorLen; i++ )
	{
		channel->m_Init.push_back( src[0].m_Values[i] );
	}

	float prevVal[4];
	bool excessError;
	float val[17];
	Frame frame;
	Frame bestFrame;
	for ( int pass = 0; pass < 2; pass++ )
	{
		channel->m_NumBits = pass * 4 + 4;
		channel->m_Frames.clear();
		for ( unsigned int i = 0; i < vectorLen; i++ )
		{
			prevVal[i] = channel->m_Init[i];
		}

		excessError = false;
		unsigned int frameIndex = 1;
		unsigned int packets = ( src.size() + 15 ) / 16;
		while ( packets-- )
		{
			for ( unsigned int i = 0; i < vectorLen; i++ )
			{
				val[0] = prevVal[i];
				for ( unsigned int j = 0; j < 16; j++ )
				{
					if ( frameIndex + j < src.size() )
						val[j + 1] = src[frameIndex + j].m_Values[i];
					else
						val[j + 1] = val[j];
				}

				int bestFilter = -1;
				float bestError = FLT_MAX;
				for ( int filter = 0; filter < FILTER_TABLE_SIZE; filter++ )
				{
					float error = channel->CompressFrame( frame, filter, val, channel->m_Scale, NULL, NULL, 0.0f, bestError );
					if ( error < bestError )
					{
						bestFilter = filter;
						bestError = error;
					}
				}

				if ( bestFilter < 0 )
				{
					// The values are not numbers, or too large. The channel is kept in another format.
					bestFilter = 0;
					excessError = true;
				}
				channel->CompressFrame( bestFrame, bestFilter, val, channel->m_Scale, &prevVal[i], &excessError, settings.m_MaxAdaptiveDeltaError, FLT_MAX );
				channel->m_Frames.push_back( bestFrame );
			}
			frameIndex += 16;
		}

		if ( !excessError )
			break;
	}

	if ( excessError )
	{
		delete channel;
		return NULL;
	}
	return channel;
}

unsigned int CompressedAdaptiveDelta::EstimateSize() const
{
	unsigned int frameSize = ( m_Init.size() * m_NumBits + 7 ) / 8;
	return m_Init.size() * sizeof( float ) + frameSize * m_Frames.size();
}

void CompressedAdaptiveDelta::WriteOut( Relo::Tracker &tracker, Endian::EndianHelper &helper, SageBinaryData::AnimationChannelDelta *&dst ) const
{
	tracker.Push( &dst );
	dst->m_typeId = helper.EndianToPlatform( SageBinaryData::AnimationChannelDelta::TypeId );
	dst->m_Type = (SageBinaryData::AnimationChannelType)helper.EndianToPlatform( (int)m_Type );
	dst->m_NumFrames = helper.EndianToPlatform( m_Frames.size() / m_VectorLen * 16 );
	dst->m_VectorLen = helper.EndianToPlatform( m_VectorLen );
	dst->m_Pivot = helper.EndianToPlatform( m_Pivot );
	dst->m_Scale = helper.EndianToPlatform( m_Scale );
	dst->m_NumBits = helper.EndianToPlatform( m_NumBits );
	dst->m_Init.m_count = helper.EndianToPlatform( m_Init.size() );

	tracker.Push( &dst->m_Init.m_items, m_Init.size() );
	tracker.Pop();
	for ( unsigned int i = 0; i < m_Init.size(); i++ )
	{
		dst->m_Init.m_items[i] = helper.EndianToPlatform( m_Init[i] );
	}

	int frameSize;
	if ( m_NumBits == 4 )
		frameSize = 9;
	else
		frameSize = 17;
	unsigned int dataSize = m_Frames.size() * frameSize;
	dst->m_CompressedValues.m_count = helper.EndianToPlatform( dataSize );
	tracker.Push( &dst->m_CompressedValues.m_items, dataSize );
	tracker.Pop();
	unsigned char *data = dst->m_CompressedValues.m_items;
	for ( unsigned int i = 0; i < m_Frames.size(); i++ )
	{
		const Frame &frame = m_Frames[i];
		*data++ = frame.m_Filter;
		if ( m_NumBits == 4 )
		{
			for ( unsigned int j = 0; j < 16; j += 2 )
			{
				*data++ = ( frame.m_Values[j] & 0xF ) | ( frame.m_Values[j + 1] << 4 );
			}
		}
		else
		{
			memcpy( data, frame.m_Values, 16 );
			data += 16;
		}
	}

	tracker.Pop();
}
