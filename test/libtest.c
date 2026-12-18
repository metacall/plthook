#if defined(_WIN32) \
    || defined(__CYGWIN__) || defined(__MINGW32__) || defined(__MINGW64__) \
    || ((defined(__MSYS__) || defined(__MSYS2__)) && defined(__clang__))
/* MingW requires to explicitly import strtod otherwise it gets compiled statically */
__declspec(dllimport) double strtod(const char *str, char **endptr);
#else
#include <stdlib.h>
#endif

#include "libtest.h"

double strtod_cdecl(const char *str, char **endptr)
{
    return strtod(str, endptr);
}


#if defined(_WIN32) \
    || defined(__CYGWIN__) || defined(__MINGW32__) || defined(__MINGW64__) \
    || ((defined(__MSYS__) || defined(__MSYS2__)) && defined(__clang__))
double __stdcall strtod_stdcall(const char *str, char **endptr)
{
    return strtod(str, endptr);
}

double __fastcall strtod_fastcall(const char *str, char **endptr)
{
    return strtod(str, endptr);
}

double strtod_export_by_ordinal(const char *str, char **endptr)
{
    return strtod(str, endptr);
}
#endif

#if defined(__APPLE__)
int atoi_dummy(const char *str)
{
    /* Just to avoid to put "strtod" at the beginning of GOT. */
    return atoi(str);
}
#endif

#ifdef LIBTEST_PADDING
/* one more page of .bss: libtest built without RELRO has one page less, and
   with this one it takes the place of libtest closed before it (see the prot
   test in testprog.c) */
char libtest_padding[LIBTEST_PADDING];
#endif
