#pragma once

#include <stdio.h>

#define FILE_NAME_SIZE 1024
#define FILE_BUFFER_SIZE 8192U

namespace Simex
{

int Remove( const char *filename );
int Rename( const char *from, const char *to );

class FileHandle
{
public:
	static unsigned int GetM( const void *src, int bytes );
	static unsigned int GetI( const void *src, int bytes );
	static void PutM( void *dst, unsigned int data, int bytes );
	static void PutI( void *dst, unsigned int data, int bytes );

	static FileHandle *Open( const char *filename );
	static FileHandle *WOpen( const char *filename );
	static int Close( FileHandle *g );
	static int Read( FileHandle *g, void *buf, int size );
	static int Write( FileHandle *g, const void *buf, int size );
	static int Seek( FileHandle *g, __int64 offset );
	static __int64 Len( FileHandle *g );
	static __int64 Tell( FileHandle *g );

	FILE *fp;
	int pos;
	int len;
	int bufpos;
	char *ptr;
	char *end;
	int writemode;
	int dirty;
	int openmethod;
	char name[FILE_NAME_SIZE];
	char tempname[FILE_NAME_SIZE];
	char buffer[FILE_BUFFER_SIZE];
};

}
