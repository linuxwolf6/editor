#ifndef VARIADICUTIL_H
#define VARIADICUTIL_H

#include <tuple>
#include <algorithm>
#include <functional>

template <std::size_t I, class T>
using tuple_element_t = typename std::tuple_element<I, T>::type;

#endif
