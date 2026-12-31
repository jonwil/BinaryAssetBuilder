#include "Stdafx.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <gstream.h>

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

int stdprintf( const char *format, ... )
{
	char buf[2048];
	int result;
	va_list args;

	va_start( args, format );
	result = vsnprintf( buf, sizeof( buf ), format, args );
	printf( "%s", buf );
	fflush( stdout );
	va_end( args );
	return result;
}

int galloccount;
int gopenmethod = 1;
int ( *gprintf )( const char *format, ... ) = stdprintf;

static int gwriteflush( STDSTREAM *h )
{
	int written = 0;

	if ( h->dirty && h->writemode )
	{
		fseek( h->fp, h->bufpos, SEEK_SET );
		if ( h->end - h->buffer > 0 )
		{
			written = (int)fwrite( h->buffer, 1, h->end - h->buffer, h->fp );
		}
		if ( written < h->end - h->buffer )
		{
			gprintf( "gwriteflush - OUT OF DISK SPACE\n" );
		}
		h->dirty = 0;
	}
	h->end = h->buffer;
	h->ptr = h->end;
	fflush( h->fp );
	return written;
}

static void GIMEX_tempname( char *d, const char *s, const char *ext )
{
	char *p;

	strcpy( d, s );
	p = d + strlen( d ) - 1;
	while ( p > d )
	{
		if ( *p == '.' )
		{
			break;
		}
		if ( *p == ':' || *p == '/' || *p == '\\' )
		{
			break;
		}
		--p;
	}
	if ( *p != '.' )
	{
		p = d + strlen( d );
	}
	*p++ = 0;
	strcat( d, ext );
}

// File names are UTF-8 text.
struct WidePath
{
	wchar_t path[GFILENAME_SIZE];

	WidePath( const char *filename )
	{
		if ( !MultiByteToWideChar( CP_UTF8, 0, filename, -1, path, GFILENAME_SIZE ) )
			path[0] = 0;
	}
};

static int GIMEX_isreadonly( const char *filename )
{
	DWORD attributes = GetFileAttributesW( WidePath( filename ).path );

	return attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_READONLY );
}

static int GIMEX_isdirectory( const char *filename )
{
	DWORD attributes = GetFileAttributesW( WidePath( filename ).path );

	return attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_DIRECTORY );
}

int __stdcall gremove( const char *filename )
{
	return !_wremove( WidePath( filename ).path );
}

int __stdcall grename( const char *from, const char *to )
{
	return !_wrename( WidePath( from ).path, WidePath( to ).path );
}

void * __stdcall galloc( int size )
{
	char *mem;

	if ( size <= 0 )
	{
		gprintf( "galloc - INVALID SIZE %ld\n", size );
		return NULL;
	}
	mem = (char *)malloc( size + 12 );
	if ( !mem || mem == (char *)-1 )
	{
		gprintf( "galloc - FAILED. OUT OF MEMORY. SIZE REQUESTED %ld\n", size );
		return NULL;
	}
	memcpy( mem, "GMEM", 4 );
	++galloccount;
	*(int *)( mem + 4 ) = size;
	memcpy( mem + 8 + size, "GEND", 4 );
	return mem + 8;
}

int __stdcall gfree( void *memptr )
{
	int ret = 0;

	if ( (int)memptr > -2048 && (int)memptr < 2048 )
	{
		gprintf( "gfree - ATTEMPT TO FREE NULL POINTER\n" );
	}
	else
	{
		int size = *(int *)( (char *)memptr - 4 );
		if ( !memcmp( (char *)memptr - 8, "GMEM", 4 ) && size > 0 && !memcmp( (char *)memptr + size, "GEND", 4 ) )
		{
			ret = 1;
		}
		if ( !ret )
		{
			if ( !memcmp( (char *)memptr - 8, "GFRE", 4 ) )
			{
				gprintf( "gfree - ATTEMPT TO FREE MEMORY TWICE\n" );
			}
			else
			{
				gprintf( "gfree - SENTINAL CORRUPTED; PROBABLE MEMORY DATA CORRUPTION\n" );
			}
		}
		else
		{
			memcpy( (char *)memptr - 8, "GFRE", 4 );
			free( (char *)memptr - 8 );
			--galloccount;
		}
	}
	return ret;
}

unsigned int __cdecl ggetm( const void *src, int bytes )
{
	unsigned char *s = (unsigned char *)src;
	unsigned int value = 0;

	while ( bytes-- )
	{
		value = ( value << 8 ) + *s++;
	}
	return value;
}

unsigned int __cdecl ggeti( const void *src, int bytes )
{
	unsigned char *s = (unsigned char *)src;
	int shift = 0;
	unsigned int value = 0;

	while ( bytes-- )
	{
		value += *s++ << shift;
		shift += 8;
	}
	return value;
}

void __cdecl gputm( void *dst, unsigned int data, int bytes )
{
	unsigned char *d = (unsigned char *)dst;

	data <<= ( 4 - bytes ) * 8;
	while ( bytes )
	{
		unsigned int c = data >> 24;

		*d++ = (unsigned char)c;
		data <<= 8;
		--bytes;
	}
}

void __cdecl gputi( void *dst, unsigned int data, int bytes )
{
	unsigned char *d = (unsigned char *)dst;

	while ( bytes )
	{
		unsigned int c = data;

		*d++ = (unsigned char)c;
		data >>= 8;
		--bytes;
	}
}

GSTREAM * __stdcall gopen( const char *filename )
{
	STDSTREAM *h;
	FILE *fp;
	int openmethod;
	int length = 0;
	int seekok;

	if ( !strncmp( filename, "con:", 4 ) )
	{
		fp = stdin;
		openmethod = 0;
	}
	else
	{
		fp = _wfopen( WidePath( filename ).path, L"rb" );
		openmethod = 1;
	}
	h = NULL;
	if ( fp )
	{
		seekok = !fseek( fp, 0, SEEK_END );
		if ( seekok )
		{
			length = ftell( fp );
			fseek( fp, 0, SEEK_SET );
			h = (STDSTREAM *)galloc( sizeof( STDSTREAM ) );
			if ( h )
			{
				h->fp = fp;
				h->pos = 0;
				h->len = length;
				h->ptr = h->buffer;
				h->end = h->buffer;
				h->writemode = 0;
				h->dirty = 0;
				h->openmethod = openmethod;
				h->bufpos = 0;
				strcpy( h->name, filename );
			}
			else
			{
				if ( fp != stdin && fp != stdout )
					fclose( fp );
				gprintf( "gopen - UNABLE TO ALLOCATE MEMORY FOR FILE HANDLE (%s)\n", filename );
			}
		}
		else
		{
			if ( fp != stdin && fp != stdout )
				fclose( fp );
			gprintf( "gopen - SEEK ON OPEN FAILED (%s)\n", filename );
		}
	}
	return (GSTREAM *)h;
}

GSTREAM * __stdcall gwopen( const char *filename )
{
	STDSTREAM *h;
	FILE *fp;
	int openmethod;
	int length;
	char tempname[GFILENAME_SIZE];

	fp = NULL;
	h = NULL;
	openmethod = gopenmethod;
	tempname[0] = 0;
	if ( !strncmp( filename, "con:", 4 ) )
	{
		fp = stdout;
		openmethod = 0;
	}
	else if ( GIMEX_isreadonly( filename ) )
	{
		gprintf( "gwopen - ATTEMPT TO OPEN READONLY FILE FOR WRITING (%s)\n", filename );
	}
	else if ( GIMEX_isdirectory( filename ) )
	{
		gprintf( "gwopen - ATTEMPT TO OPEN DIRECTORY FOR WRITING (%s)\n", filename );
	}
	else
	{
		if ( openmethod == 2 || openmethod == 3 )
		{
			GIMEX_tempname( tempname, filename, ".tm1" );
		}
		else
		{
			strcpy( tempname, filename );
		}
		fp = _wfopen( WidePath( tempname ).path, L"w+b" );
		if ( !fp )
		{
			gprintf( "gwopen - UNABLE TO OPEN FILE FOR WRITE (%s)\n", tempname );
		}
	}
	length = 0;
	if ( fp )
	{
		h = (STDSTREAM *)galloc( sizeof( STDSTREAM ) );
		if ( h )
		{
			h->fp = fp;
			h->pos = 0;
			h->len = length;
			h->ptr = h->buffer;
			h->end = h->buffer;
			h->writemode = 1;
			h->dirty = 0;
			h->openmethod = openmethod;
			h->bufpos = 0;
			strcpy( h->name, filename );
			strcpy( h->tempname, tempname );
		}
		else
		{
			if ( fp != stdout )
				fclose( fp );
			gprintf( "gwopen - UNABLE TO ALLOCATE MEMORY FOR FILE HANDLE (%s)\n", filename );
		}
	}
	return (GSTREAM *)h;
}

int __stdcall gclose( GSTREAM *g )
{
	STDSTREAM *h = (STDSTREAM *)g;
	int ok = 1;
	int openmethod;
	char backupname[GFILENAME_SIZE];
	char tempname[GFILENAME_SIZE];

	if ( g )
	{
		gwriteflush( h );
		openmethod = h->openmethod;
		if ( openmethod )
		{
			ok = !fclose( h->fp );
			if ( ok && ( openmethod == 2 || openmethod == 3 ) )
			{
				GIMEX_tempname( tempname, h->name, ".tm2" );
				gremove( tempname );
				grename( h->name, tempname );
				ok = grename( h->tempname, h->name );
				if ( ok )
				{
					if ( openmethod == 2 )
					{
						GIMEX_tempname( backupname, h->name, ".bak" );
						gremove( backupname );
						grename( tempname, backupname );
					}
					else
					{
						gremove( tempname );
					}
				}
			}
		}
		ok &= gfree( g );
	}
	return ok;
}

int __stdcall gread( GSTREAM *g, void *buf, int size )
{
	STDSTREAM *h = (STDSTREAM *)g;
	int count;
	int total = 0;
	int blockpos;
	int bytesread = 0;

	if ( !g )
	{
		return 0;
	}
	if ( size < 0 )
	{
		size = 0;
	}
	count = size < h->end - h->ptr ? size : (int)( h->end - h->ptr );
	if ( count > 0 )
	{
		memcpy( buf, h->ptr, count );
		h->ptr += count;
		h->pos += count;
		buf = (char *)buf + count;
		size -= count;
		total += count;
	}
	size = size < h->len - h->pos ? size : h->len - h->pos;
	if ( size < 0 )
	{
		gprintf( "gread - ATTEMPT TO READ PAST END OF FILE\n" );
		return total;
	}
	if ( !( h->end - h->ptr ) && size )
	{
		blockpos = ( h->pos + size ) / STDSTREAM_BUFFERSIZE * STDSTREAM_BUFFERSIZE;
		gwriteflush( h );
		if ( h->pos < blockpos )
		{
			bytesread = (int)fread( buf, 1, blockpos - h->pos, h->fp );
			buf = (char *)buf + bytesread;
			size -= bytesread;
		}
		h->bufpos = blockpos;
		count = STDSTREAM_BUFFERSIZE < h->len - blockpos ? STDSTREAM_BUFFERSIZE : h->len - blockpos;
		fread( h->buffer, 1, count, h->fp );
		memcpy( buf, h->ptr, size );
		bytesread += size;
		h->ptr += size;
		h->end += count;
		h->pos += bytesread;
	}
	return total + bytesread;
}

int __stdcall gwrite( GSTREAM *g, const void *buf, int size )
{
	STDSTREAM *h = (STDSTREAM *)g;
	int count;
	int blockpos;
	int total = 0;

	if ( !g )
	{
		return 0;
	}
	if ( !h->writemode )
	{
		gprintf( "gwrite - ATTEMPT TO WRITE TO A READ ONLY FILE\n" );
		return 0;
	}
	count = size < h->buffer + STDSTREAM_BUFFERSIZE - h->ptr ? size : (int)( h->buffer + STDSTREAM_BUFFERSIZE - h->ptr );
	if ( count > 0 )
	{
		memcpy( h->ptr, buf, count );
		h->ptr += count;
		h->pos += count;
		if ( h->end < h->ptr )
		{
			h->end = h->ptr;
		}
		if ( h->pos > h->len )
		{
			h->len = h->pos;
		}
		h->dirty = 1;
		buf = (const char *)buf + count;
		size -= count;
		total += count;
	}
	if ( !( h->end - h->ptr ) && size )
	{
		blockpos = ( h->pos + size ) / STDSTREAM_BUFFERSIZE * STDSTREAM_BUFFERSIZE;
		gwriteflush( h );
		if ( h->len > blockpos )
		{
			count = STDSTREAM_BUFFERSIZE < h->len - blockpos ? STDSTREAM_BUFFERSIZE : h->len - blockpos;
			fseek( h->fp, blockpos, SEEK_SET );
			fread( h->buffer, 1, count, h->fp );
			h->end += count;
		}
		fseek( h->fp, h->pos, SEEK_SET );
		count = 0;
		if ( blockpos - h->pos > 0 )
		{
			count = (int)fwrite( buf, 1, blockpos - h->pos, h->fp );
		}
		if ( count < blockpos - h->pos )
		{
			gprintf( "gwrite - OUT OF DISK SPACE\n" );
			return total + count;
		}
		h->pos += count;
		total += size;
		size -= count;
		memcpy( h->buffer, (const char *)buf + count, size );
		h->pos += size;
		h->bufpos = blockpos;
		h->ptr += size;
		if ( h->pos > h->len )
		{
			h->len = h->pos;
		}
		if ( h->ptr > h->end )
		{
			h->end = h->ptr;
		}
		h->dirty = 1;
	}
	return total;
}

int __stdcall gseek( GSTREAM *g, __int64 offset )
{
	STDSTREAM *h = (STDSTREAM *)g;
	int blockpos;
	int count;
	int ok = 1;
	__int64 delta;

	if ( !g )
	{
		return 0;
	}
	if ( offset < 0 )
	{
		offset = 0;
		ok = 0;
	}
	else if ( offset > h->len )
	{
		if ( !h->writemode )
		{
			offset = h->len;
			ok = 0;
		}
	}
	delta = offset - h->pos;
	h->pos += (int)delta;
	if ( delta < h->buffer - h->ptr || delta > h->end - h->ptr )
	{
		blockpos = h->pos / STDSTREAM_BUFFERSIZE * STDSTREAM_BUFFERSIZE;
		gwriteflush( h );
		ok = !fseek( h->fp, blockpos, SEEK_SET ) && ok;
		h->bufpos = blockpos;
		if ( h->len > blockpos )
		{
			count = STDSTREAM_BUFFERSIZE < h->len - blockpos ? STDSTREAM_BUFFERSIZE : h->len - blockpos;
			fread( h->buffer, 1, count, h->fp );
			h->end += count;
			h->ptr += h->pos - blockpos;
		}
		else
		{
			count = h->pos - blockpos;
			memset( h->buffer, 0, count );
			h->end = h->buffer + count;
			h->ptr = h->end;
		}
	}
	else
	{
		h->ptr += (int)delta;
	}
	return ok;
}

__int64 __stdcall glen( GSTREAM *g )
{
	return ( (STDSTREAM *)g )->len;
}

__int64 __stdcall gtell( GSTREAM *g )
{
	return ( (STDSTREAM *)g )->pos;
}
