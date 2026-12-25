#ifndef QTML_H
#define QTML_H

#pragma pack( push, 2 )

typedef unsigned char Boolean;
typedef signed char SInt8;
typedef short OSErr;
typedef unsigned long OSType;
typedef long Size;
typedef char *Ptr;
typedef Ptr *Handle;
typedef unsigned char Str255[256];
typedef unsigned char *StringPtr;
typedef const unsigned char *ConstStr255Param;
typedef Str255 StrFileName;

struct FSSpec
{
	short vRefNum;
	long parID;
	StrFileName name;
};

#pragma pack( pop )

extern "C"
{
	OSErr InitializeQTML( long flag );
	void TerminateQTML( void );
}

#endif
