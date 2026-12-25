#pragma once

namespace EA
{
namespace Thread
{

typedef void *ThreadId;
typedef unsigned int ThreadTime;

const ThreadTime kTimeoutImmediate = 0;
const ThreadTime kTimeoutNone = 0xffffffff;

const int kProcessorAny = -2;

ThreadId GetThreadId();
void ThreadEnd( int threadReturnValue );
void ThreadSleep( const ThreadTime &timeRelative = kTimeoutImmediate );

typedef void ( *AssertionFailureFunction )( const char *pExpression, void *pContext );

void SetAssertionFailureFunction( AssertionFailureFunction pAssertionFailureFunction, void *pContext );
void AssertionFailure( const char *pExpression );

}
}
