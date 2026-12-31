#include <windows.h>
#include <wchar.h>
#include <stdarg.h>
#include <errno.h>

#include "allocator.h"
#include "filehandle.h"

namespace Simex
{

int stdprintf( const char *format, ... )
{
	char buf[2048];
	int result;
	va_list args;

	va_start( args, format );
	result = vsnprintf( buf, sizeof( buf ), format, args );
	printf( "%s", buf );
	va_end( args );
	return result;
}

int gopenmethod = 3;
int ( *gprintf )( const char *format, ... ) = stdprintf;

// File names are UTF-8 text.
void GetWidePath( const char *filename, wchar_t *path, int size )
{
	if ( !MultiByteToWideChar( CP_UTF8, 0, filename, -1, path, size ) )
		path[0] = 0;
}

__int64 WriteFlush( FileHandle *h )
{
	__int64 written = 0;

	if ( h->dirty && h->writemode )
	{
		fseek( h->fp, h->bufpos, SEEK_SET );
		if ( h->end - h->buffer > 0 )
		{
			written = fwrite( h->buffer, 1, h->end - h->buffer, h->fp );
		}
		if ( written < h->end - h->buffer )
		{
			gprintf( "WriteFlush - OUT OF DISK SPACE\n" );
		}
		h->dirty = 0;
	}
	h->end = h->buffer;
	h->ptr = h->end;
	fflush( h->fp );
	return written;
}

void TempName( char *d, const char *s, const char *ext )
{
	strcpy( d, s );
	strcat( d, ext );
}

static int IsReadOnly( const char *filename )
{
	wchar_t path[FILE_NAME_SIZE];

	GetWidePath( filename, path, FILE_NAME_SIZE );
	DWORD attributes = GetFileAttributesW( path );
	return attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_READONLY );
}

static int IsDirectory( const char *filename )
{
	wchar_t path[FILE_NAME_SIZE];

	GetWidePath( filename, path, FILE_NAME_SIZE );
	DWORD attributes = GetFileAttributesW( path );
	return attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_DIRECTORY );
}

void *Allocator::Alloc( int size )
{
	char *mem;

	if ( size <= 0 )
	{
		gprintf( "Allocator::Alloc - INVALID SIZE %ld\n", size );
		return NULL;
	}
	mem = (char *)malloc( size + 12 );
	if ( !mem || mem == (char *)-1 )
	{
		gprintf( "Allocator::Alloc - FAILED. OUT OF MEMORY. SIZE REQUESTED %ld\n", size );
		return NULL;
	}
	memcpy( mem, "GMEM", 4 );
	*(int *)( mem + 4 ) = size;
	memcpy( mem + 8 + size, "GEND", 4 );
	return mem + 8;
}

int Allocator::Free( void *memptr )
{
	int ret = 0;

	if ( (int)memptr > -2048 && (int)memptr < 2048 )
	{
		gprintf( "Allocator::Free - ATTEMPT TO FREE NULL POINTER\n" );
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
				gprintf( "Allocator::Free - ATTEMPT TO FREE MEMORY TWICE\n" );
			}
			else
			{
				gprintf( "Allocator::Free - SENTINAL CORRUPTED; PROBABLE MEMORY DATA CORRUPTION\n" );
			}
		}
		else
		{
			memcpy( (char *)memptr - 8, "GFRE", 4 );
			free( (char *)memptr - 8 );
		}
	}
	return ret;
}

unsigned int FileHandle::GetM( const void *src, int bytes )
{
	unsigned char *s = (unsigned char *)src;
	unsigned int value = 0;

	while ( bytes-- )
	{
		value = ( value << 8 ) + *s++;
	}
	return value;
}

unsigned int FileHandle::GetI( const void *src, int bytes )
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

void FileHandle::PutM( void *dst, unsigned int data, int bytes )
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

void FileHandle::PutI( void *dst, unsigned int data, int bytes )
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

int Remove( const char *filename )
{
	wchar_t path[FILE_NAME_SIZE];

	GetWidePath( filename, path, FILE_NAME_SIZE );
	return !_wremove( path );
}

int Rename( const char *from, const char *to )
{
	wchar_t src[FILE_NAME_SIZE], dest[FILE_NAME_SIZE];

	GetWidePath( from, src, FILE_NAME_SIZE );
	GetWidePath( to, dest, FILE_NAME_SIZE );
	int ok = !_wrename( src, dest );
	if ( !ok && errno == EEXIST && !_wremove( dest ) )
		ok = !_wrename( src, dest );
	return ok;
}

FileHandle *FileHandle::Open( const char *filename )
{
	FileHandle *h;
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
		wchar_t path[FILE_NAME_SIZE];
		GetWidePath( filename, path, FILE_NAME_SIZE );
		fp = _wfopen( path, L"rb" );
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
			h = (FileHandle *)Allocator::Alloc( sizeof( FileHandle ) );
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
	return h;
}

FileHandle *FileHandle::WOpen( const char *filename )
{
	FileHandle *h;
	FILE *fp;
	int openmethod;
	int length;
	char tempname[FILE_NAME_SIZE];

	fp = NULL;
	h = NULL;
	openmethod = gopenmethod;
	tempname[0] = 0;
	if ( !strncmp( filename, "con:", 4 ) )
	{
		fp = stdout;
		openmethod = 0;
	}
	else if ( IsReadOnly( filename ) )
	{
		gprintf( "gwopen - ATTEMPT TO OPEN READONLY FILE FOR WRITING (%s)\n", filename );
	}
	else if ( IsDirectory( filename ) )
	{
		gprintf( "gwopen - ATTEMPT TO OPEN DIRECTORY FOR WRITING (%s)\n", filename );
	}
	else
	{
		if ( openmethod == 2 || openmethod == 3 )
		{
			TempName( tempname, filename, ".tm1" );
		}
		else
		{
			strcpy( tempname, filename );
		}
		wchar_t path[FILE_NAME_SIZE];
		GetWidePath( tempname, path, FILE_NAME_SIZE );
		fp = _wfopen( path, L"w+b" );
		if ( !fp )
		{
			fp = _wfopen( path, L"wb" );
			if ( !fp )
				gprintf( "gwopen - UNABLE TO OPEN FILE FOR WRITE (%s)\n", tempname );
		}
	}
	length = 0;
	if ( fp )
	{
		h = (FileHandle *)Allocator::Alloc( sizeof( FileHandle ) );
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
			if ( fp != stdin && fp != stdout )
				fclose( fp );
			gprintf( "gwopen - UNABLE TO ALLOCATE MEMORY FOR FILE HANDLE (%s)\n", filename );
		}
	}
	return h;
}

int FileHandle::Close( FileHandle *g )
{
	FileHandle *h = g;
	int ok = 1;
	int openmethod;
	char backupname[FILE_NAME_SIZE];
	char tempname[FILE_NAME_SIZE];

	if ( g )
	{
		WriteFlush( h );
		openmethod = h->openmethod;
		if ( openmethod )
		{
			ok = !fclose( h->fp );
			if ( ok && ( openmethod == 2 || openmethod == 3 ) )
			{
				TempName( tempname, h->name, ".tm2" );
				Remove( tempname );
				Rename( h->name, tempname );
				ok = Rename( h->tempname, h->name );
				if ( ok )
				{
					if ( openmethod == 2 )
					{
						TempName( backupname, h->name, ".bak" );
						Remove( backupname );
						Rename( tempname, backupname );
					}
					else
					{
						Remove( tempname );
					}
				}
			}
		}
		ok &= Allocator::Free( g );
	}
	return ok;
}

int FileHandle::Read( FileHandle *g, void *buf, int size )
{
	FileHandle *h = g;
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
	count = min( size, (int)( h->end - h->ptr ) );
	if ( count > 0 )
	{
		memcpy( buf, h->ptr, count );
		h->ptr += count;
		h->pos += count;
		buf = (char *)buf + count;
		size -= count;
		total += count;
	}
	size = min( size, h->len - h->pos );
	if ( size < 0 )
	{
		gprintf( "gread - ATTEMPT TO READ PAST END OF FILE\n" );
		return total;
	}
	if ( !( h->end - h->ptr ) && size )
	{
		blockpos = ( h->pos + size ) / FILE_BUFFER_SIZE * FILE_BUFFER_SIZE;
		WriteFlush( h );
		if ( h->pos < blockpos )
		{
			bytesread = (int)fread( buf, 1, blockpos - h->pos, h->fp );
			buf = (char *)buf + bytesread;
			size -= bytesread;
		}
		h->bufpos = blockpos;
		count = min( FILE_BUFFER_SIZE, h->len - blockpos );
		fread( h->buffer, 1, count, h->fp );
		memcpy( buf, h->ptr, size );
		bytesread += size;
		h->ptr += size;
		h->end += count;
		h->pos += bytesread;
	}
	return total + bytesread;
}

int FileHandle::Write( FileHandle *g, const void *buf, int size )
{
	FileHandle *h = g;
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
	count = min( size, (int)( h->buffer + FILE_BUFFER_SIZE - h->ptr ) );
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
		blockpos = ( h->pos + size ) / FILE_BUFFER_SIZE * FILE_BUFFER_SIZE;
		WriteFlush( h );
		if ( h->len > blockpos )
		{
			count = min( FILE_BUFFER_SIZE, h->len - blockpos );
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

int FileHandle::Seek( FileHandle *g, __int64 offset )
{
	FileHandle *h = g;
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
		blockpos = h->pos / FILE_BUFFER_SIZE * FILE_BUFFER_SIZE;
		WriteFlush( h );
		ok = !fseek( h->fp, blockpos, SEEK_SET ) && ok;
		h->bufpos = blockpos;
		if ( h->len > blockpos )
		{
			count = min( FILE_BUFFER_SIZE, h->len - blockpos );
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

__int64 FileHandle::Len( FileHandle *g )
{
	return g->len;
}

__int64 FileHandle::Tell( FileHandle *g )
{
	return g->pos;
}

}
