#ifndef HEADSTART_DETAIL_SIZE_HPP
#define HEADSTART_DETAIL_SIZE_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

using size_t = decltype(sizeof(0));
using ptrdiff_t =
    decltype(static_cast<int *>(nullptr) - static_cast<int *>(nullptr));
using nullptr_t = decltype(nullptr);

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
