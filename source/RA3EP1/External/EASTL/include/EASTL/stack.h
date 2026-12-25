#ifndef EASTL_STACK_H
#define EASTL_STACK_H

#include <EASTL/internal/config.h>
#include <EASTL/vector.h>

namespace eastl
{

template <typename T, typename Container = eastl::vector<T> >
class stack
{
public:
	typedef Container container_type;
	typedef typename Container::value_type value_type;
	typedef typename Container::reference reference;
	typedef typename Container::const_reference const_reference;
	typedef typename Container::size_type size_type;

public:
	container_type c;

public:
	stack();

	bool empty() const;
	size_type size() const;

	reference top();
	const_reference top() const;

	void push( const value_type &value );
	void pop();
};

template <typename T, typename Container>
inline stack<T, Container>::stack() :
	c()
{
}

template <typename T, typename Container>
inline bool stack<T, Container>::empty() const
{
	return c.empty();
}

template <typename T, typename Container>
inline typename stack<T, Container>::size_type
stack<T, Container>::size() const
{
	return c.size();
}

template <typename T, typename Container>
inline typename stack<T, Container>::reference
stack<T, Container>::top()
{
	return c.back();
}

template <typename T, typename Container>
inline typename stack<T, Container>::const_reference
stack<T, Container>::top() const
{
	return c.back();
}

template <typename T, typename Container>
inline void stack<T, Container>::push( const value_type &value )
{
	c.push_back( const_cast<value_type &>( value ) );
}

template <typename T, typename Container>
inline void stack<T, Container>::pop()
{
	c.pop_back();
}

}

#endif
