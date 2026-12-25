#pragma once

namespace rw
{
namespace audio
{
namespace core
{

struct GcadpcmHeader
{
	unsigned int headerSize;
	unsigned int loopStartOffset;
	unsigned int endOffset;
	unsigned int adpcmSize;
};

struct GcadpcmChanInfo
{
	unsigned short codeBook[16];
	unsigned short predScale;
	unsigned short loopPredScale;
	unsigned short loopYn1;
	unsigned short loopYn2;
};

}
}
}
