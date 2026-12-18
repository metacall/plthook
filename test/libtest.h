#ifndef LISTTEST_H
#define LISTTEST_H 1

#if defined(_WIN32) || defined(__CYGWIN__)
#ifdef LIBTEST_DLL
#define LIBTESTAPI __declspec(dllexport)
#else
#define LIBTESTAPI __declspec(dllimport)
#endif
#else
#define LIBTESTAPI __attribute__((visibility("default")))
#endif

LIBTESTAPI
double strtod_cdecl(const char *str, char **endptr);

#if defined(_WIN32) \
    || defined(__CYGWIN__) || defined(__MINGW32__) || defined(__MINGW64__) \
    || ((defined(__MSYS__) || defined(__MSYS2__)) && defined(__clang__))
LIBTESTAPI
double __stdcall strtod_stdcall(const char *str, char **endptr);

LIBTESTAPI
double __fastcall strtod_fastcall(const char *str, char **endptr);

double strtod_export_by_ordinal(const char *str, char **endptr);
#endif

#endif
