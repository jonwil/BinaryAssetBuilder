#include <PPMalloc/EAGeneralAllocator.h>
#include <windows.h>

void EA::Allocator::PPM_DebugBreak()
{
	__debugbreak();
}

void EA::Allocator::TraceFunctionDefault( const char *pTraceText, void *pContext )
{
	if ( pTraceText )
		OutputDebugStringA( pTraceText );
}

size_t EA::Allocator::GetPageSize()
{
	SYSTEM_INFO systemInfo;
	GetSystemInfo( &systemInfo );
	return systemInfo.dwPageSize;
}
