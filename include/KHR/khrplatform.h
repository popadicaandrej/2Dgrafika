#ifndef __khrplatform_h_
#define __khrplatform_h_

#if defined(__SCITECH_SNAP__) && !defined(KHRONOS_STATIC)
#   define KHRONOS_STATIC 1
#endif

#if defined(_WIN32) && !defined(APIENTRY) && !defined(__CYGWIN__) && !defined(__SCITECH_SNAP__)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN 1
#endif
#ifndef NOGDI
#define NOGDI
#endif
#include <windows.h>
#undef NOGDI
#endif

#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef APIENTRYP
#define APIENTRYP APIENTRY *
#endif
#ifndef GLAPI
#define GLAPI extern
#endif

#if defined(_MSC_VER) && !defined(__clang__)
typedef __int64 khronos_int64_t;
typedef unsigned __int64 khronos_uint64_t;
typedef __int32 khronos_ssize_t;
#else
#include <stdint.h>
typedef int64_t khronos_int64_t;
typedef uint64_t khronos_uint64_t;
typedef ssize_t khronos_ssize_t;
#endif

typedef float khronos_float_t;
typedef khronos_uint64_t khronos_utime_nanoseconds_t;
typedef khronos_int64_t khronos_stime_nanoseconds_t;

#ifdef KHRONOS_STATIC
    #if defined(_MSC_VER) && !defined(__clang__)
        typedef __int32 khronos_intptr_t;
    #else
        typedef intptr_t khronos_intptr_t;
    #endif
#else
    typedef void* khronos_intptr_t;
#endif

typedef khronos_ssize_t khronos_usize_t;

#define KHRONOS_SUPPORT_INT64   1
#define KHRONOS_SUPPORT_FLOAT   1

#endif
