#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef struct STDSTREAM GSTREAM;

// File names are UTF-8 text.
#define GFILENAME_SIZE 1024
#define STDSTREAM_BUFFERSIZE 8192

struct STDSTREAM
{
	FILE *fp;
	int pos;
	int len;
	int bufpos;
	char *ptr;
	char *end;
	int writemode;
	int dirty;
	int openmethod;
	char name[GFILENAME_SIZE];
	char tempname[GFILENAME_SIZE];
	char buffer[STDSTREAM_BUFFERSIZE];
};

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
int __stdcall gclose( GSTREAM *g );
int __stdcall gread( GSTREAM *g, void *buf, int size );
int __stdcall gwrite( GSTREAM *g, const void *buf, int size );
int __stdcall gseek( GSTREAM *g, __int64 offset );
__int64 __stdcall glen( GSTREAM *g );
__int64 __stdcall gtell( GSTREAM *g );

#ifdef __cplusplus
}
#endif
