#pragma once

namespace rw
{
namespace audio
{
namespace core
{

class DetectCPU
{
public:
	DetectCPU();

	bool hasSSE;

private:
	int detectcpuid();
	void getcpuid( unsigned int *pRegisters, unsigned int function );
	void detectcpu();
};

extern DetectCPU staticDetectCPU;

}
}
}
