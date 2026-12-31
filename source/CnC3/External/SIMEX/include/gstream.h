#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// File names are UTF-8 text.
#define GFILENAME_SIZE 1024

typedef struct
{
	int Unknown00;
} GSTREAM;

extern int gopenmethod;
extern int ( *gprintf )( const char *format, ... );

void * __stdcall galloc( int size );
int __stdcall gfree( void *memptr );

unsigned int __cdecl ggetm( const void *src, int bytes );
unsigned int __cdecl ggeti( const void *src, int bytes );
void __cdecl gputm( void *dst, unsigned int data, int bytes );
void __cdecl gputi( void *dst, unsigned int data, int bytes );

GSTREAM * __stdcall gopen( const char *filename );
GSTREAM * __stdcall gwopen( const char *filename );
int __stdcall gremove( const char *filename );
int __stdcall grename( const char *from, const char *to );
int __stdcall gclose( GSTREAM *g );
int __stdcall gread( GSTREAM *g, void *buf, int size );
int __stdcall gwrite( GSTREAM *g, const void *buf, int size );
int __stdcall gseek( GSTREAM *g, __int64 offset );
__int64 __stdcall glen( GSTREAM *g );
__int64 __stdcall gtell( GSTREAM *g );

#ifdef __cplusplus
}
#endif
