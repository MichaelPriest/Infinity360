#pragma once
#include <limits.h>
#if defined(__GNUC__) && defined(__LONG_LONG_MAX__)
#ifndef LLONG_MAX
#define LLONG_MAX __LONG_LONG_MAX__
#endif
#ifndef LLONG_MIN
#define LLONG_MIN (-LLONG_MAX - 1LL)
#endif
#ifndef ULLONG_MAX
#define ULLONG_MAX (2ULL * LLONG_MAX + 1ULL)
#endif
#endif

// Newlib exposes a legacy global infinity() function which conflicts with
// the dashboard namespace. Parse the math headers once before project headers,
// isolating that unused legacy declaration. Standard C++ math APIs remain intact.
#if defined(__cplusplus) && defined(__XSDK__)
#define infinity xsdk_legacy_infinity_declaration
#include <cmath>
#undef infinity
#endif
