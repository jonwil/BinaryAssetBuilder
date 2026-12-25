#include <windows.h>

#include "coda.h"

namespace SIMEX
{

namespace Coda
{
void *( *gpMemCpy )( void *, const void *, unsigned int ) = memcpy;
}

void *( *CODANew )( unsigned int );
void ( *CODADelete )( void * );

void CODASetNew( void *( *allocate )( unsigned int ) )
{
	CODANew = allocate;
}

void CODASetDelete( void ( *release )( void * ) )
{
	CODADelete = release;
}

int CODA_detectcpuid()
{
	int result;
	__asm
	{
		push ecx
		pushfd
		push ebx
		mov ebx, esp
		sub esp, 32
		pushfd
		pop eax
		mov ecx, eax
		xor eax, 200000h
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

void CODA_getcpuid( unsigned int *regs, unsigned int function )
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
		mov esi, regs
		mov [esi], eax
		mov [esi+4], ebx
		mov [esi+8], ecx
		mov [esi+12], edx
		pop edi
		pop esi
		pop edx
		pop ecx
		pop ebx
		pop eax
	}
}

int CODA_detectcpu()
{
	int win95 = 0;
	OSVERSIONINFO version;
	version.dwOSVersionInfoSize = sizeof( version );
	GetVersionEx( &version );
	if ( version.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS && version.dwMinorVersion == 0 )
		win95 = 1;

	int flags = 1;
	unsigned int regs[4];
	if ( CODA_detectcpuid() )
	{
		CODA_getcpuid( regs, 0 );
		if ( regs[0] >= 1 )
		{
			CODA_getcpuid( regs, 1 );
			if ( ( regs[3] & 0x02000000 ) && !win95 )
				flags |= 2;
			CODA_getcpuid( regs, 0x80000001 );
			if ( regs[3] & 0x80000000 )
				flags |= 4;
		}
	}
	return flags;
}

int CODAcpuid = CODA_detectcpu();

}
