#include "Stdafx.h"
#include "RNA.h"

struct ElementInfoT
{
	const char *pName;
	int Unknown04;
	short Unknown08;
	short Unknown0A;
};

static const ElementInfoT s_ElementInfo[] =
{
	{ "void", 0, 0, 0 },
	{ "1f32", 1, 4, 4 },
	{ "1s32", 1, 4, 4 },
	{ "1s16", 1, 2, 2 },
	{ "1s8", 1, 1, 1 },
	{ "2f32", 2, 8, 4 },
	{ "2s32", 2, 8, 4 },
	{ "2s16", 2, 4, 2 },
	{ "2s8", 2, 2, 1 },
	{ "3f32", 3, 12, 4 },
	{ "3s32", 3, 12, 4 },
	{ "3s16", 3, 6, 2 },
	{ "3s8", 3, 3, 1 },
	{ "4f32", 4, 16, 4 },
	{ "4s32", 4, 16, 4 },
	{ "4s16", 4, 8, 2 },
	{ "4s8", 4, 4, 1 },
	{ "4u8", 4, 4, 1 },
	{ "4u8n", 4, 4, 1 },
	{ "4u8n", 4, 4, 1 },
	{ "4u8EndianSwapped", 4, 4, 1 },
	{ "4u8nEndianSwapped", 4, 4, 1 },
	{ "2s16n", 2, 4, 2 },
	{ "4s16n", 4, 8, 2 },
	{ "3u10", 3, 4, 4 },
	{ "3s10n", 3, 4, 4 },
	{ "3s11n", 3, 4, 4 },
	{ "2f16", 2, 4, 2 },
	{ "4f16", 4, 8, 2 },
	{ "custom", 4, 0, 0 }
};

namespace RNA
{

const char *ElementFormatGetName( ElementFormatE eFormat )
{
	return s_ElementInfo[eFormat].pName;
}

bool ElementNameToCharCode( ElementNameE eElementName, char &cName )
{
	switch ( eElementName )
	{
	case ELEMENTNAME_POSITION:
		cName = 'p';
		break;
	case ELEMENTNAME_NORMAL:
		cName = 'n';
		break;
	case ELEMENTNAME_COLOR:
		cName = 'c';
		break;
	case ELEMENTNAME_TEXCOORD:
		cName = 't';
		break;
	case ELEMENTNAME_BINORMAL:
		cName = 'b';
		break;
	case ELEMENTNAME_TANGENT:
		cName = 'g';
		break;
	case ELEMENTNAME_BLENDWEIGHT:
		cName = 'w';
		break;
	case ELEMENTNAME_BLENDINDICES:
		cName = 'i';
		break;
	default:
		cName = 0;
		return false;
	}
	return true;
}

}
