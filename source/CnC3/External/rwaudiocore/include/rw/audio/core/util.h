#pragma once

#include "rw/audio/core/system.h"

namespace rw
{
namespace audio
{
namespace core
{

class Dac;

class Util
{
public:
	static float GainLinearToDb( float gain )
	{
		return gain > 0.0f ? 20.0f * log10f( gain ) : DECIBEL_MIN;
	}

	static float GainDbToLinear( float decibels )
	{
		return powf( 10.0f, decibels * 0.05f );
	}

	static float PitchLinearToCents( float pitch )
	{
		return pitch > 0.0f ? PITCHLINEARTOCENTSCONST * log10f( pitch ) : CENTS_MIN;
	}

	static float PitchCentsToLinear( float cents )
	{
		return powf( 2.0f, cents / 1200.0f );
	}

	static Dac *CreateBasicMasteringVoice();
};

}
}
}
