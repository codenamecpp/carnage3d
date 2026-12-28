#pragma once

#define OS_WINDOWS 1
#define OS_LINUX   2
#define OS_UNIX    3
#define OS_MACOS   4
#define OS_UNKNOWN 0

#if defined(_WIN32)
    #define OS_NAME OS_WINDOWS
#elif defined(__APPLE__)
    #define OS_NAME OS_MACOS
#elif defined(__linux__) || defined(__linux) || defined(linux) || defined(__gnu_linux__)
    #define OS_NAME OS_LINUX
#else
    #define OS_NAME OS_UNKNOWN
#endif

#if OS_NAME == OS_WINDOWS
    #define _CRT_SECURE_NO_WARNINGS
    #define _SCL_SECURE_NO_WARNINGS

#ifdef _DEBUG
    #define _CRTDBG_MAP_ALLOC
    #include <crtdbg.h>
#endif

#elif OS_NAME == OS_MACOS
    #include <mach-o/dyld.h>
#endif

#include <assert.h>

#ifdef NDEBUG
    // expression is not evaluated, but compiler sees that its variables are in use
    #define debug_assert(expr) ((void) sizeof(!(expr)))
#else
    #define debug_assert(expr) assert(expr)
#endif

// alias
#define cxx_assert(expr) debug_assert(expr)

#if OS_NAME == OS_WINDOWS
    #define cxx_stricmp _stricmp
    #define cxx_strnicmp _strnicmp
#else
    #include <strings.h>
    #define cxx_stricmp strcasecmp
    #define cxx_strnicmp strncasecmp
#endif

#define BIT(i) (1U << (i))
