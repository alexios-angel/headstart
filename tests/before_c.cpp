// A program may read the headers of C after ours. Some of their functions are
// declared in both, and the two declarations have to agree.
#include <headstart/headstart.hpp>

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#endif
