#pragma once

#ifndef EAT_ASSERT_ENABLED
#define EAT_ASSERT_ENABLED 0
#endif

#if EAT_ASSERT_ENABLED
#define EAT_ASSERT( expression ) ( ( expression ) ? (void)0 : EA::Thread::AssertionFailure( #expression ) )
#else
#define EAT_ASSERT( expression )
#endif

namespace EA
{
namespace Thread
{

typedef void *ThreadId;
typedef unsigned int SysThreadId;
typedef unsigned int ThreadTime;

const ThreadId kThreadIdInvalid = 0;

const ThreadTime kTimeoutImmediate = 0;
const ThreadTime kTimeoutNone = 0xffffffff;

const int kThreadPriorityUnknown = (int)0x80000000;
const int kThreadPriorityMin = -128;
const int kThreadPriorityDefault = 0;
const int kThreadPriorityMax = 127;

const int kProcessorDefault = -1;
const int kProcessorAny = -2;

ThreadId GetThreadId();
SysThreadId GetSysThreadId( ThreadId id );
int GetThreadPriority();
bool SetThreadPriority( int nPriority );
void SetThreadProcessor( int nProcessor );
void ThreadSleep( const ThreadTime &timeRelative = kTimeoutImmediate );
void ThreadEnd( int threadReturnValue );
ThreadTime GetThreadTime();

typedef void ( *AssertionFailureFunction )( const char *pExpression, void *pContext );

void SetAssertionFailureFunction( AssertionFailureFunction pAssertionFailureFunction, void *pContext );
void AssertionFailure( const char *pExpression );

}
}
