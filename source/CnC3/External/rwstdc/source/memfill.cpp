#include <rw/core/stdc/memory.h>

namespace rw
{
namespace core
{
namespace stdc
{

__declspec( naked ) void MemFill32( void *dst, unsigned int value, unsigned int size )
{
	__asm
	{
		mov eax, [esp + 4]
		mov edx, [esp + 8]
		mov ecx, [esp + 12]
		sub ecx, 32
		jns Blocks
		jmp Eights
		ALIGN 16
	Blocks:
		sub ecx, 32
		mov [eax], edx
		mov [eax + 4], edx
		mov [eax + 8], edx
		mov [eax + 12], edx
		mov [eax + 16], edx
		mov [eax + 20], edx
		mov [eax + 24], edx
		mov [eax + 28], edx
		lea eax, [eax + 32]
		jns Blocks
	Eights:
		add ecx, 24
		js Tail
	EightLoop:
		mov [eax], edx
		mov [eax + 4], edx
		add eax, 8
		sub ecx, 8
		jns EightLoop
	Tail:
		add ecx, 8
		jne Rest
		ret
	Rest:
		cmp ecx, 4
		jb Rest2
		mov [eax], edx
		add eax, 4
		sub ecx, 4
	Rest2:
		cmp ecx, 2
		jb Rest1
		mov [eax], dx
		ror edx, 16
		add eax, 2
		sub ecx, 2
	Rest1:
		cmp ecx, 1
		jb RestDone
		mov [eax], dl
		inc eax
		dec ecx
	RestDone:
		ret
	}
}

}
}
}
