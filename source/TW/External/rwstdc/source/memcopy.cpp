#include <rw/core/stdc/memory.h>

namespace rw
{
namespace core
{
namespace stdc
{

__declspec( naked ) void MemCopy( void *dst, const void *src, unsigned int size )
{
	__asm
	{
		mov eax, [esp + 4]
		mov edx, [esp + 8]
		mov ecx, [esp + 12]
		push ebx
		cmp ecx, 512
		jae Large
		cmp ecx, 8
		jb Bytes
		push esi
		mov esi, 8
	Pairs:
		mov ebx, [edx]
		mov [eax], ebx
		mov ebx, [edx + 4]
		mov [eax + 4], ebx
		add edx, esi
		add eax, esi
		sub ecx, esi
		cmp ecx, esi
		jae Pairs
		pop esi
	Bytes:
		or ecx, ecx
		je Done
	ByteLoop:
		mov bl, [edx]
		mov [eax], bl
		inc edx
		inc eax
		dec ecx
		jne ByteLoop
	Done:
		pop ebx
		ret
	Large:
		test eax, 3
		jne Unaligned
	Aligned:
		sub ecx, 32
		jns Blocks
		jmp Eights
		ALIGN 16
		nop
	Blocks:
		mov ebx, [edx]
		mov [eax], ebx
		mov ebx, [edx + 4]
		mov [eax + 4], ebx
		mov ebx, [edx + 8]
		mov [eax + 8], ebx
		mov ebx, [edx + 12]
		mov [eax + 12], ebx
		mov ebx, [edx + 16]
		mov [eax + 16], ebx
		mov ebx, [edx + 20]
		mov [eax + 20], ebx
		mov ebx, [edx + 24]
		mov [eax + 24], ebx
		mov ebx, [edx + 28]
		mov [eax + 28], ebx
		add edx, 32
		add eax, 32
		sub ecx, 32
		jns Blocks
	Eights:
		add ecx, 24
		js Tail
	EightLoop:
		mov ebx, [edx]
		mov [eax], ebx
		mov ebx, [edx + 4]
		mov [eax + 4], ebx
		add edx, 8
		add eax, 8
		sub ecx, 8
		jns EightLoop
	Tail:
		add ecx, 8
		jne Rest
		pop ebx
		ret
	Rest:
		cmp ecx, 4
		jb Rest2
		mov ebx, [edx]
		add edx, 4
		mov [eax], ebx
		add eax, 4
		sub ecx, 4
	Rest2:
		cmp ecx, 2
		jb Rest1
		mov bx, [edx]
		add edx, 2
		mov [eax], bx
		add eax, 2
		sub ecx, 2
	Rest1:
		cmp ecx, 1
		jb RestDone
		mov bl, [edx]
		inc edx
		mov [eax], bl
		inc eax
		dec ecx
	RestDone:
		pop ebx
		ret
	Unaligned:
		test eax, 1
		je Align2
		cmp ecx, 1
		jl Align2
		mov bl, [edx]
		inc edx
		mov [eax], bl
		inc eax
		dec ecx
	Align2:
		test eax, 2
		je Align4
		cmp ecx, 2
		jl Align4
		mov bx, [edx]
		add edx, 2
		mov [eax], bx
		add eax, 2
		sub ecx, 2
	Align4:
		test eax, 4
		je Align8
		cmp ecx, 4
		jl Align8
		mov ebx, [edx]
		add edx, 4
		mov [eax], ebx
		add eax, 4
		sub ecx, 4
	Align8:
		jmp Aligned
	}
}

}
}
}
