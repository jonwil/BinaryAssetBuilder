// xmaencoder.lib was built with Visual C++ 2005. In its C runtime stdin, stdout and stderr are an array of
// 32-byte structures; now each is a pointer that only the runtime knows. The library writes its error
// messages with the functions here, which take the old addresses.
#define _NO_CRT_STDIO_INLINE
#include <stdarg.h>
#include <stdio.h>

static char s_oldStreams[3][32];

static FILE *GetStream( FILE *stream )
{
	for ( int i = 0; i < 3; i++ )
	{
		if ( (char *)stream == s_oldStreams[i] )
			return __acrt_iob_func( i );
	}
	return stream;
}

extern "C"
{

FILE *__cdecl __iob_func()
{
	return (FILE *)s_oldStreams;
}

int __cdecl vfprintf( FILE *const stream, const char *const format, va_list arguments )
{
	return __stdio_common_vfprintf( _CRT_INTERNAL_LOCAL_PRINTF_OPTIONS, GetStream( stream ), format, NULL, arguments );
}

int __cdecl fprintf( FILE *const stream, const char *const format, ... )
{
	va_list arguments;
	va_start( arguments, format );
	int count = vfprintf( stream, format, arguments );
	va_end( arguments );
	return count;
}

int __cdecl _vsnprintf_s( char *const buffer, const size_t size, const size_t maximum, const char *const format, va_list arguments )
{
	return __stdio_common_vsnprintf_s( _CRT_INTERNAL_LOCAL_PRINTF_OPTIONS, buffer, size, maximum, format, NULL, arguments );
}

}
