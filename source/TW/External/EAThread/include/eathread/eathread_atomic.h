#pragma once

extern "C" long __cdecl _InterlockedIncrement( long volatile *pAddend );
extern "C" long __cdecl _InterlockedDecrement( long volatile *pAddend );
extern "C" long __cdecl _InterlockedExchange( long volatile *pTarget, long value );
extern "C" long __cdecl _InterlockedExchangeAdd( long volatile *pAddend, long value );
extern "C" long __cdecl _InterlockedCompareExchange( long volatile *pDestination, long exchange, long comparand );

#pragma intrinsic( _InterlockedIncrement )
#pragma intrinsic( _InterlockedDecrement )
#pragma intrinsic( _InterlockedExchange )
#pragma intrinsic( _InterlockedExchangeAdd )
#pragma intrinsic( _InterlockedCompareExchange )

namespace EA
{
namespace Thread
{

template <class T>
class AtomicInt
{
public:
	typedef AtomicInt<T> ThisType;
	typedef T ValueType;

	AtomicInt()
	{
	}

	AtomicInt( ValueType n )
	{
		SetValue( n );
	}

	AtomicInt( const ThisType &x ) : mValue( x.GetValue() )
	{
	}

	AtomicInt &operator=( const ThisType &x )
	{
		mValue = x.GetValue();
		return *this;
	}

	ValueType GetValue() const
	{
#ifdef EA_VIEWER_RA3
		return mValue;
#else
		return _InterlockedExchangeAdd( (long volatile *)&mValue, 0 );
#endif
	}

	ValueType SetValue( ValueType n )
	{
		return _InterlockedExchange( (long volatile *)&mValue, n );
	}

	bool SetValueConditional( ValueType n, ValueType condition )
	{
		return _InterlockedCompareExchange( (long volatile *)&mValue, n, condition ) == condition;
	}

	ValueType Increment()
	{
		return _InterlockedIncrement( (long volatile *)&mValue );
	}

	ValueType Decrement()
	{
		return _InterlockedDecrement( (long volatile *)&mValue );
	}

	ValueType Add( ValueType n )
	{
		return _InterlockedExchangeAdd( (long volatile *)&mValue, n ) + n;
	}

	operator const ValueType() const
	{
		return GetValue();
	}

	ValueType operator=( ValueType n )
	{
		SetValue( n );
		return n;
	}

	ValueType operator+=( ValueType n )
	{
		return Add( n );
	}

	ValueType operator-=( ValueType n )
	{
		return Add( -n );
	}

	ValueType operator++()
	{
		return Increment();
	}

	ValueType operator++( int )
	{
		return Increment() - 1;
	}

	ValueType operator--()
	{
		return Decrement();
	}

	ValueType operator--( int )
	{
		return Decrement() + 1;
	}

protected:
	volatile ValueType mValue;
};

typedef AtomicInt<int> AtomicInt32;

}
}
