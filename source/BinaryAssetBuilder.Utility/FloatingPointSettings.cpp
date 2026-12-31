#include "Stdafx.h"
#include <float.h>

#pragma managed( push, off )
#pragma warning( push )
#pragma warning( disable : 4996 ) // __control87_2 is only a problem in managed code

static void GetControlWords( unsigned int &x87, unsigned int &sse )
{
	__control87_2( 0, 0, &x87, &sse );
}

static void SetControlWords( unsigned int x87, unsigned int sse )
{
	__control87_2( x87, _MCW_EM | _MCW_IC | _MCW_RC | _MCW_PC, &x87, NULL );
	__control87_2( sse, _MCW_EM | _MCW_RC | _MCW_DN, NULL, &sse );
}

#pragma warning( pop )
#pragma managed( pop )

namespace BinaryAssetBuilder
{
namespace Utility
{

FloatingPointSettings::FloatingPointSettings()
{
	unsigned int x87;
	unsigned int sse;
	GetControlWords( x87, sse );
	m_X87 = x87;
	m_Sse = sse;
}

void FloatingPointSettings::Apply()
{
	SetControlWords( m_X87, m_Sse );
}

}
}
