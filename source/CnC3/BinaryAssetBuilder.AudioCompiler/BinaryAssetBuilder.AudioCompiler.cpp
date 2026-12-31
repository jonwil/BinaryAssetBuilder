#include "Stdafx.h"
#include <stdio.h>
#include <sys/stat.h>

extern "C"
{
FILE _iob[] = { *stdin, *stdout, *stderr };
}

#include <coreallocator/icoreallocator_interface.h>
#include <PPMalloc/EAGeneralAllocator.h>
#include "XmlNode.h"
#include <new>
#include "Marshaler.h"
#include "SageBinaryData.cpp"
#include "SageBinaryDataEnums.cpp"
#include "Marshaler.cpp"
#include "SageBinaryDataMarshal.cpp"
#include "Plugin.h"
