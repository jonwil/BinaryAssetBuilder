#pragma once

extern "C" long __cdecl _InterlockedDecrement( long volatile *pAddend );
extern "C" long __cdecl _InterlockedExchange( long volatile *pTarget, long value );

#pragma intrinsic( _InterlockedDecrement )
#pragma intrinsic( _InterlockedExchange )

namespace EA
{
namespace Thread
{

template <class T>
class AtomicInt
{
public:
	typedef T ValueType;

	AtomicInt()
	{
	}

	AtomicInt( ValueType n )
	{
		SetValue( n );
	}

	ValueType SetValue( ValueType n )
	{
		return _InterlockedExchange( (long volatile *)&mValue, n );
	}

	ValueType Decrement()
	{
		return _InterlockedDecrement( (long volatile *)&mValue );
	}

protected:
	volatile ValueType mValue;
};

typedef AtomicInt<int> AtomicInt32;

}
}
