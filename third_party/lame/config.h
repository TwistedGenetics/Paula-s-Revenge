/* Twisted Tracker: how LAME 4.1 is configured for the Mac and Linux app (./configure's choices, written out). No source file of LAME is changed.
   Left out on purpose: decoding, terminal colours, iconv (the app writes the title itself), the processor-specific routines (the plain C ones are used). */
#ifndef LAME_CONFIG_H
#define LAME_CONFIG_H
#define STDC_HEADERS 1
#define HAVE_ERRNO_H 1
#define HAVE_FCNTL_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRINGS_H 1
#define HAVE_STRING_H 1
#define HAVE_STRTOL 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_UNISTD_H 1
typedef float ieee754_float32_t;
typedef double ieee754_float64_t;
#define LAME_LIBRARY_BUILD 1
#define PACKAGE "lame"
#define PACKAGE_NAME "lame"
#define PACKAGE_STRING "lame 4.1"
#define PACKAGE_VERSION "4.1"
#define VERSION "4.1"
#define TAKEHIRO_IEEE754_HACK 0
#define USE_FAST_LOG 1
#endif
