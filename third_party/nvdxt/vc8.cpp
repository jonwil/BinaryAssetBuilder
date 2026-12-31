// nvDXTlibMTDLL.vc8.lib was built with Visual C++ 2005 and imports functions of its C++ runtime that
// newer ones do not export. All of them are only called to throw "vector<T> too long" or bad_alloc from
// a std::vector, so the first one called throws the exception instead.
#include <new>
#include <stdexcept>

static void __fastcall ThrowLengthError( void *, void *, const void * )
{
	throw std::length_error( "vector<T> too long" );
}

static void __fastcall ThrowBadAlloc( void *, void *, const void * )
{
	throw std::bad_alloc();
}

static void __fastcall Nothing( void * )
{
}

extern "C"
{
	extern void *const nvdxtThrowLengthError = &ThrowLengthError;
	extern void *const nvdxtThrowBadAlloc = &ThrowBadAlloc;
	extern void *const nvdxtNothing = &Nothing;
}

// basic_string( const char * ), basic_string( const basic_string & ) and ~basic_string()
#pragma comment( linker, "/alternatename:__imp_??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z=_nvdxtThrowLengthError" )
#pragma comment( linker, "/alternatename:__imp_??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV01@@Z=_nvdxtThrowLengthError" )
#pragma comment( linker, "/alternatename:__imp_??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ=_nvdxtNothing" )
// exception( const char *const & ) and exception()
#pragma comment( linker, "/alternatename:__imp_??0exception@std@@QAE@ABQBD@Z=_nvdxtThrowBadAlloc" )
#pragma comment( linker, "/alternatename:__imp_??0exception@std@@QAE@XZ=_nvdxtThrowBadAlloc" )
