#ifndef HEADSTART_DETAIL_TYPE_INFO_HPP
#define HEADSTART_DETAIL_TYPE_INFO_HPP

/// \file
/// What typeid(T) gives. Its members are functions of a C++ library, so a
/// program without one has only the name, and no typeid.

#if __has_include(<typeinfo>)
#include <typeinfo>
#else
namespace std {
class type_info;
} // namespace std
#endif

#endif
