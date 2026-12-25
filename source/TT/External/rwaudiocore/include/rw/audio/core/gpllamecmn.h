#pragma once

namespace GplLame
{

template <class T> inline const T& Min(const T& a, const T& b)
{
    return (a < b)? a: b;
}

template <class T> inline const T& Max(const T& a, const T& b)
{
    return (a < b)? b: a;
}

void DisplayVersion();

}
