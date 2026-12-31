#include "rw/audio/core/detectcpu.h"

namespace rw
{
namespace audio
{
namespace core
{

DetectCPU staticDetectCPU;

DetectCPU::DetectCPU()
{
	hasSSE = false;
	detectcpu();
}

int DetectCPU::detectcpuid()
{
	int result;
	__asm
	{
		push ecx
		pushfd
		push ebx
		mov ebx, esp
		sub esp, 0x20
		pushfd
		pop eax
		mov ecx, eax
		xor eax, 0x200000
		push eax
		popfd
		pushfd
		pop eax
		xor eax, ecx
		mov result, eax
		mov esp, ebx
		pop ebx
		popfd
		pop ecx
	}
	return result;
}

void DetectCPU::getcpuid( unsigned int *pRegisters, unsigned int function )
{
	__asm
	{
		push eax
		push ebx
		push ecx
		push edx
		push esi
		push edi
		mov eax, function
		cpuid
		mov esi, pRegisters
		mov [esi], eax
		mov [esi + 4], ebx
		mov [esi + 8], ecx
		mov [esi + 12], edx
		pop edi
		pop esi
		pop edx
		pop ecx
		pop ebx
		pop eax
	}
}

void DetectCPU::detectcpu()
{
	unsigned int registers[4];
	if ( detectcpuid() )
	{
		getcpuid( registers, 0 );
		if ( registers[0] >= 1 )
		{
			getcpuid( registers, 1 );
			if ( registers[3] & 0x2000000 )
			{
				hasSSE = true;
			}
		}
	}
}

}
}
}
