#include <plthook.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "libtest.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#if defined(__UCLIBC__) && !defined(RTLD_NOLOAD)
#define RTLD_NOLOAD 0
#endif

#define CHK_PH(func) do { \
    if (func != 0) { \
        fprintf(stderr, "%s error: %s\n", #func, plthook_error()); \
        exit(1); \
    } \
} while (0)

typedef struct {
    const char *name;
    int enumerated;
} enum_test_data_t;

enum open_mode {
    OPEN_MODE_DEFAULT,
    OPEN_MODE_BY_HANDLE,
    OPEN_MODE_BY_ADDRESS,
};

/*
https://github.com/metacall/plthook/issues/4
https://github.com/kubo/plthook/pull/55#issuecomment-2863552101
*/
double strtod_lazy_binding(void);

static enum_test_data_t funcs_called_by_libtest[] = {
#if defined(__APPLE__)
#if defined(__LP64__)
    {"_strtod", 0},
#else
    {"_strtod$UNIX2003", 0},
#endif
#else
    {"strtod", 0},
#endif
    {NULL, 0},
};

static enum_test_data_t funcs_called_by_main[] = {
#if defined(_WIN32)
    {"strtod_cdecl", 0},
#if defined(_WIN64)
    {"strtod_stdcall", 0},
    {"strtod_fastcall", 0},
#else
#if defined(__GNUC__)
    {"strtod_stdcall@8", 0},
    {"@strtod_fastcall@8", 0},
#else
    {"_strtod_stdcall@8", 0},
    {"@strtod_fastcall@8", 0},
#endif
#endif
    {"libtest.dll:@10", 0},
#elif defined(__APPLE__)
    {"_strtod_cdecl", 0},
#else
    {"strtod_cdecl", 0},
#endif
    {NULL, 0},
};

#define STRTOD_STR_SIZE 30

typedef struct {
    char str[STRTOD_STR_SIZE];
    double result;
} hooked_val_t;

/* Value captured by hook from executable to libtest */
static hooked_val_t val_exe2lib;
/* Value captured by hook from libtest to libc */
static hooked_val_t val_lib2libc;

static void reset_result(void)
{
    val_exe2lib.str[0] = '\0';
    val_exe2lib.result = 0.0;
    val_lib2libc.str[0] = '\0';
    val_lib2libc.result = 0.0;
}

static void set_result(hooked_val_t *hv, const char *str, double result)
{
    strncpy(hv->str, str, sizeof(hv->str) - 1);
    hv->result = result;
}

static void check_result(const char *str, double result, double expected_result, long line)
{
    if (result != expected_result) {
        goto error;
    }
    if (strcmp(val_exe2lib.str, str) != 0) {
        goto error;
    }
    if (val_exe2lib.result != result) {
        goto error;
    }
    if (strcmp(val_lib2libc.str, str) != 0) {
        goto error;
    }
    if (val_lib2libc.result != result) {
        goto error;
    }
    return;
error:
    fprintf(stderr,
            "Error: ['%s', %f, %f] ['%s', %f] ['%s', %f] at line %ld\n",
            str, result, expected_result,
            val_exe2lib.str, val_exe2lib.result,
            val_lib2libc.str, val_lib2libc.result,
            line);
    exit(1);
}

#define CHK_RESULT(func_name, str, expected_result) do { \
    double result__; \
    reset_result(); \
    result__ = func_name(str, NULL); \
    check_result(str, result__, expected_result, __LINE__); \
} while (0)

static double (*strtod_cdecl_old_func)(const char *, char**);
#if defined(_WIN32)
static double (__stdcall *strtod_stdcall_old_func)(const char *, char**);
static double (__fastcall *strtod_fastcall_old_func)(const char *, char**);
static double (*strtod_export_by_ordinal_old_func)(const char *, char**);
#endif

/* Hook func from libtest to libc */
static double strtod_hook_func(const char *str, char **endptr)
{
    double result = strtod(str, endptr);
    set_result(&val_lib2libc, str, result);
    return result;
}

/* Hook func from testprog to libtest */
static double strtod_cdecl_hook_func(const char *str, char **endptr)
{
    double result = strtod_cdecl_old_func(str, endptr);
    set_result(&val_exe2lib, str, result);
    return result;
}

#if defined(_WIN32)
/* Hook func from testprog to libtest */
static double __stdcall strtod_stdcall_hook_func(const char *str, char **endptr)
{
    double result = strtod_stdcall_old_func(str, endptr);
    set_result(&val_exe2lib, str, result);
    return result;
}

/* Hook func from testprog to libtest */
static double __fastcall strtod_fastcall_hook_func(const char *str, char **endptr)
{
    double result = strtod_fastcall_old_func(str, endptr);
    set_result(&val_exe2lib, str, result);
    return result;
}

/* Hook func from testprog to libtest */
static double strtod_export_by_ordinal_hook_func(const char *str, char **endptr)
{
    double result = strtod_export_by_ordinal_old_func(str, endptr);
    set_result(&val_exe2lib, str, result);
    return result;
}
#endif

static void test_plthook_enum(plthook_t *plthook, enum_test_data_t *test_data)
{
    unsigned int pos = 0;
    const char *name;
    void **addr;
    int i;

    while (plthook_enum(plthook, &pos, &name, &addr) == 0) {
        for (i = 0; test_data[i].name != NULL; i++) {
            if (strcmp(test_data[i].name, name) == 0) {
                test_data[i].enumerated = 1;
            }
        }
    }
    for (i = 0; test_data[i].name != NULL; i++) {
        if (!test_data[i].enumerated) {
            fprintf(stderr, "%s is not enumerated by plthook_enum.\n", test_data[i].name);
            pos = 0;
            while (plthook_enum(plthook, &pos, &name, &addr) == 0) {
                printf("   %s\n", name);
            }
            exit(1);
        }
    }
}

static void show_usage(const char *arg0)
{
    fprintf(stderr, "Usage: %s (open | open_by_handle | open_by_address)\n", arg0);
}

static void hook_function_calls_in_executable(enum open_mode open_mode)
{
    plthook_t *plthook;
    void *handle;

    switch (open_mode) {
        case OPEN_MODE_DEFAULT:
        {
            CHK_PH(plthook_open(&plthook, NULL));
            break;
        }
        case OPEN_MODE_BY_HANDLE:
        {
#if defined(_WIN32)
            handle = GetModuleHandle(NULL);
#else
            handle = dlopen(NULL, RTLD_LAZY);
#endif
            assert(handle != NULL);
            CHK_PH(plthook_open_by_handle(&plthook, handle));
            break;
        }
        case OPEN_MODE_BY_ADDRESS:
        {
            union {
                void (*fp)(const char *);
                void *ptr;
            } cast = { &show_usage };
            CHK_PH(plthook_open_by_address(&plthook, cast.ptr));
            break;
        }
    }
    test_plthook_enum(plthook, funcs_called_by_main);

    {
        union {
            double (*fp)(const char *, char**);
            void *ptr;
        } cast = { &strtod_cdecl_hook_func };
        CHK_PH(plthook_replace(plthook, "strtod_cdecl", cast.ptr, (void**)&strtod_cdecl_old_func));
    }
#if defined(_WIN32)
    /* a union, not a cast: ISO C does not convert function pointers to void * */
    {
        union {
            double (__stdcall *fp)(const char *, char**);
            void *ptr;
        } cast = { &strtod_stdcall_hook_func };
        CHK_PH(plthook_replace(plthook, "strtod_stdcall", cast.ptr, (void**)&strtod_stdcall_old_func));
    }
    {
        union {
            double (__fastcall *fp)(const char *, char**);
            void *ptr;
        } cast = { &strtod_fastcall_hook_func };
        CHK_PH(plthook_replace(plthook, "strtod_fastcall", cast.ptr, (void**)&strtod_fastcall_old_func));
    }
    {
        union {
            double (*fp)(const char *, char**);
            void *ptr;
        } cast = { &strtod_export_by_ordinal_hook_func };
        CHK_PH(plthook_replace(plthook, "libtest.dll:@10", cast.ptr, (void**)&strtod_export_by_ordinal_old_func));
    }
#endif
    plthook_close(plthook);
}

static void hook_function_calls_in_library(enum open_mode open_mode)
{
    plthook_t *plthook;
    void *handle;
#if defined(_WIN32)
    const char *filename = "libtest.dll";
#else
    const char *filename = "libtest.so";
#endif
#ifndef WIN32
    void *address;
#endif

    switch (open_mode) {
    case OPEN_MODE_DEFAULT:
        CHK_PH(plthook_open(&plthook, filename));
        break;
    case OPEN_MODE_BY_HANDLE:
#if defined(_WIN32)
        handle = GetModuleHandle(filename);
#else
#if defined(__HAIKU__) && !defined(RTLD_NOLOAD)
#define RTLD_NOLOAD 4
#endif
        handle = dlopen(filename, RTLD_LAZY | RTLD_NOLOAD);
#endif
        assert(handle != NULL);
        CHK_PH(plthook_open_by_handle(&plthook, handle));
        break;
    case OPEN_MODE_BY_ADDRESS:
#if defined(_WIN32)
        handle = GetModuleHandle(filename);
        assert(handle != NULL);
        CHK_PH(plthook_open_by_address(&plthook, handle));
#else
        handle = dlopen(filename, RTLD_LAZY | RTLD_NOLOAD);
        address = dlsym(handle, "strtod_cdecl");
        assert(address != NULL);
        CHK_PH(plthook_open_by_address(&plthook, (char*)address));
#endif
        break;
    }
    test_plthook_enum(plthook, funcs_called_by_libtest);
    {
        union {
            double (*fp)(const char *, char**);
            void *ptr;
        } cast = { &strtod_hook_func };
        CHK_PH(plthook_replace(plthook, "strtod", cast.ptr, NULL));
    }
    plthook_close(plthook);
}

#if defined(__APPLE__) && defined(__arm64e__)
#include <ptrauth.h>
#include <signal.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>

/* arm64e: a plain __got slot (a data import such as ___stderrp) holds a raw
   pointer that is used without authentication. plthook_replace must write a
   raw pointer there even when it is handed a signed function pointer, and
   must hand back the raw original. */
static void test_plain_got_slot_arm64e(void)
{
    plthook_t *plthook;
    plthook_entry_t entry;
    unsigned int pos = 0;
    void **slot = NULL;
    void *orig, *old = NULL, *written;
    union {
        void (*fp)(const char *);
        void *ptr;
    } cast = { &show_usage };
    void *signed_fp = cast.ptr; /* C function pointers are signed on arm64e */
    void *raw_fp = ptrauth_strip(signed_fp, ptrauth_key_function_pointer);

    CHK_PH(plthook_open(&plthook, NULL));
    while (plthook_enum_entry(plthook, &pos, &entry) == 0) {
        if (strcmp(entry.name, "___stderrp") == 0) {
            slot = entry.addr;
            break;
        }
    }
    if (slot == NULL) {
        fprintf(stderr, "___stderrp is not enumerated by plthook_enum_entry\n");
        exit(1);
    }
    if (entry.auth) {
        fprintf(stderr, "___stderrp is expected in a plain __got slot, not a signed one\n");
        exit(1);
    }
    if (raw_fp == signed_fp) {
        fprintf(stderr, "show_usage is not a signed function pointer, the check below is meaningless\n");
        exit(1);
    }
    orig = *slot;

    /* Nothing may use stderr until the slot is restored. */
    CHK_PH(plthook_replace(plthook, "__stderrp", signed_fp, &old));
    written = *slot;
    CHK_PH(plthook_replace(plthook, "__stderrp", orig, NULL));
    plthook_close(plthook);

    if (old != orig) {
        fprintf(stderr, "plain __got: oldfunc %p, expected the raw original %p\n", old, orig);
        exit(1);
    }
    if (written != raw_fp) {
        fprintf(stderr, "plain __got: wrote %p, expected the stripped pointer %p (signed %p)\n", written, raw_fp, signed_fp);
        exit(1);
    }
    if (*slot != orig) {
        fprintf(stderr, "plain __got: slot not restored, %p != %p\n", *slot, orig);
        exit(1);
    }
}

#define PAC_FAULT_EXIT_CODE 77

static void pac_fault_handler(int sig)
{
    (void)sig;
    _exit(PAC_FAULT_EXIT_CODE);
}

/* Negative control: every other arm64e check only means something if this
   process really authenticates __auth_got slots, since otherwise a broken
   signer passes too. In a child process, write an unsigned pointer into the
   __auth_got slot of strtod_cdecl and call through it: the call must fault.
   If it returns, pointer authentication is not enforced. The child installs
   its own fault handler because ASan would otherwise report the fault and
   exit with 1; macOS may also kill it outright, so any signal counts too.
   Returns 1 if pointer authentication is enforced. macOS 15 runs third-party
   arm64e programs without it, so returning 0 is only an error when the
   environment variable ARM64E_REQUIRE_PAC is set (CI sets it on macOS 26). */
static int test_pac_enforced_arm64e(void)
{
    plthook_t *plthook;
    plthook_entry_t entry;
    unsigned int pos = 0;
    void **slot = NULL;
    int auth = 0;
    pid_t pid;
    int status;

    CHK_PH(plthook_open(&plthook, NULL));
    while (plthook_enum_entry(plthook, &pos, &entry) == 0) {
        if (strcmp(entry.name, "_strtod_cdecl") == 0) {
            slot = entry.addr;
            auth = entry.auth;
            break;
        }
    }
    plthook_close(plthook);
    if (slot == NULL || !auth) {
        fprintf(stderr, "_strtod_cdecl is expected in a signed __auth_got slot\n");
        exit(1);
    }

    fflush(stdout);
    fflush(stderr);
    pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(1);
    }
    if (pid == 0) {
        size_t page_size = (size_t)sysconf(_SC_PAGESIZE);
        void *base = (void *)((uintptr_t)slot & ~(uintptr_t)(page_size - 1));
        struct sigaction sa;
        volatile double result;

        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = pac_fault_handler;
        sigaction(SIGSEGV, &sa, NULL);
        sigaction(SIGBUS, &sa, NULL);
        sigaction(SIGILL, &sa, NULL);
        sigaction(SIGTRAP, &sa, NULL);
        if (mprotect(base, page_size, PROT_READ | PROT_WRITE) != 0) {
            _exit(2);
        }
        *slot = ptrauth_strip(*slot, ptrauth_key_asia);
        result = strtod_cdecl("3.7", NULL);
        (void)result;
        _exit(0);
    }
    if (waitpid(pid, &status, 0) != pid) {
        perror("waitpid");
        exit(1);
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        const char *required = getenv("ARM64E_REQUIRE_PAC");

        if (required != NULL && *required != '\0') {
            fprintf(stderr, "pointer authentication is not enforced: a call through an unsigned "
                            "__auth_got slot did not fault, so the arm64e results cannot be trusted\n");
            exit(1);
        }
        fprintf(stderr, "note: pointer authentication is not enforced in this process, "
                        "skipping the arm64e signing checks\n");
        return 0;
    }
    if (!WIFSIGNALED(status) && !(WIFEXITED(status) && WEXITSTATUS(status) == PAC_FAULT_EXIT_CODE)) {
        fprintf(stderr, "pointer authentication check: unexpected child status 0x%x\n", status);
        exit(1);
    }
    return 1;
}

/* Signed slots with the IA and DA keys, with and without address
   diversity and with non-zero diversity. A constant initializer of a
   __ptrauth-qualified pointer with an imported function becomes an auth-bind
   with that schema, so plthook_replace must sign the replacement the same way
   and return a callable oldfunc (DA slots need xpacd to strip). Each slot has
   its own import so that plthook_replace finds that slot and not a
   __auth_got one.
   The IB and DB keys are not tested: they are per-process, so an image
   cannot carry fixups signed with them. The kernel's page-in linker
   (xnu osfmk/vm/vm_dyld_pager.c, signPointer) rejects them with "Invalid ptr
   auth key" and leaves the rest of that page's fixups unapplied, so the
   compiler and linker never emit them in real binaries.
   The DA slots are not called through directly either: a call through a
   DA-qualified function pointer is miscompiled (Apple clang 21 emits blrab,
   the IB key, which never matches a DA signature, so even dyld's own value
   fails). auth_da_slot authenticates them explicitly instead. */
typedef double (*atof_t)(const char *);
typedef float (*strtof_t)(const char *, char **);
typedef long double (*strtold_t)(const char *, char **);
typedef long (*atol_t)(const char *);

static atof_t __ptrauth(ptrauth_key_asia, 0, 0) volatile ptrauth_ia_noaddr = atof;
static strtof_t __ptrauth(ptrauth_key_asia, 1, 0x1234) volatile ptrauth_ia_addr = strtof;
static strtold_t __ptrauth(ptrauth_key_asda, 0, 0x5678) volatile ptrauth_da_noaddr = strtold;
static atol_t __ptrauth(ptrauth_key_asda, 1, 0x9abc) volatile ptrauth_da_addr = atol;

static atof_t orig_atof;
static strtof_t orig_strtof;
static strtold_t orig_strtold;
static atol_t orig_atol;
static int hooked_atof;
static int hooked_strtof;
static int hooked_strtold;
static int hooked_atol;

static double hook_atof(const char *s)
{
    hooked_atof = 1;
    return orig_atof(s);
}

static float hook_strtof(const char *s, char **e)
{
    hooked_strtof = 1;
    return orig_strtof(s, e);
}

static long double hook_strtold(const char *s, char **e)
{
    hooked_strtold = 1;
    return orig_strtold(s, e);
}

static long hook_atol(const char *s)
{
    hooked_atol = 1;
    return orig_atol(s);
}

/* Authenticate a DA-signed slot with its schema and return the pointer
   signed as a plain function pointer (IA, 0), ready to call. A wrong
   signature traps in the authentication or crashes the call. */
static void *auth_da_slot(void *volatile *slot, int addr_div, uint16_t diversity)
{
    uintptr_t disc = addr_div
        ? ptrauth_blend_discriminator((void *)(uintptr_t)slot, diversity)
        : (uintptr_t)diversity;
    void *raw = ptrauth_auth_data(*slot, ptrauth_key_asda, disc);
    return ptrauth_sign_unauthenticated(raw, ptrauth_key_function_pointer, 0);
}

#define REPLACE_SIGNED(name, hook, orig) do { \
    union { __typeof__(&hook) fp; void *ptr; } h__ = { &hook }; \
    union { __typeof__(orig) *fpp; void **ptr; } o__ = { &orig }; \
    CHK_PH(plthook_replace(plthook, name, h__.ptr, o__.ptr)); \
} while (0)

static void test_ptrauth_schemas_arm64e(void)
{
    plthook_t *plthook;

    CHK_PH(plthook_open(&plthook, NULL));
    REPLACE_SIGNED("atof", hook_atof, orig_atof);         /* IA, no address diversity */
    REPLACE_SIGNED("strtof", hook_strtof, orig_strtof);   /* IA, address diversity, 0x1234 */
    REPLACE_SIGNED("strtold", hook_strtold, orig_strtold); /* DA, no address diversity, 0x5678 */
    REPLACE_SIGNED("atol", hook_atol, orig_atol);         /* DA, address diversity, 0x9abc */
    plthook_close(plthook);

    /* Each call authenticates its slot with that slot's schema (a wrong
       signature faults), runs the hook, and calls the original through
       oldfunc. The DA slots are authenticated explicitly, see above. */
    if (ptrauth_ia_noaddr("1.5") != 1.5 || !hooked_atof) {
        goto error;
    }
    if (ptrauth_ia_addr("2.5", NULL) != 2.5f || !hooked_strtof) {
        goto error;
    }
    {
        union { void *p; strtold_t f; } fn = {
            auth_da_slot((void *volatile *)(uintptr_t)&ptrauth_da_noaddr, 0, 0x5678)
        };
        if (fn.f("3.5", NULL) != 3.5L || !hooked_strtold) {
            goto error;
        }
    }
    {
        union { void *p; atol_t f; } fn = {
            auth_da_slot((void *volatile *)(uintptr_t)&ptrauth_da_addr, 1, 0x9abc)
        };
        if (fn.f("42") != 42 || !hooked_atol) {
            goto error;
        }
    }
    return;
error:
    fprintf(stderr, "ptrauth schemas: hooked atof %d, strtof %d, strtold %d, atol %d\n",
            hooked_atof, hooked_strtof, hooked_strtold, hooked_atol);
    exit(1);
}
#endif

#if defined(__APPLE__)
/*
https://github.com/metacall/plthook/pull/28

A symbol can own more than one slot: atoll is called directly, through the
__got slot of its stub, and is stored in a data pointer, which is a bind of
its own in __data. plthook_replace must patch every slot of the symbol, or
calls through the other ones stay unhooked although it returns 0.
*/
typedef long long (*atoll_t)(const char *);
static atoll_t volatile atoll_via_data = atoll;
static atoll_t orig_atoll;
/* volatile: the compiler knows atoll as a C library function that cannot
   touch this counter, so with optimization it would fold the checks after
   each call to a failure and drop every reference to atoll */
static volatile int hooked_atoll;

static long long hook_atoll(const char *s)
{
    hooked_atoll++;
    return orig_atoll(s) + 1;
}

static void test_replace_every_slot(void)
{
    const char *volatile num = "41";
    plthook_t *plthook;
    plthook_entry_t entry;
    unsigned int pos = 0;
    int slots = 0;
    union { atoll_t fp; void *ptr; } hook = { &hook_atoll };
    union { atoll_t *fpp; void **ptr; } orig = { &orig_atoll };

    CHK_PH(plthook_open(&plthook, NULL));
    while (plthook_enum_entry(plthook, &pos, &entry) == 0) {
        if (strcmp(entry.name, "_atoll") == 0) {
            slots++;
        }
    }
    if (slots < 2) {
        /* otherwise this test would not check anything; list what the
           executable imports, to see what the compiler made of atoll */
        unsigned int total = 0;
        fprintf(stderr, "replace every slot: expected at least 2 slots for _atoll, found %d\n", slots);
        pos = 0;
        while (plthook_enum_entry(plthook, &pos, &entry) == 0) {
            fprintf(stderr, "  %p %s%s\n", (void *)entry.addr, entry.name, entry.weak ? " (weak)" : "");
            total++;
        }
        fprintf(stderr, "  %u entries\n", total);
        exit(1);
    }
    CHK_PH(plthook_replace(plthook, "atoll", hook.ptr, orig.ptr));

    hooked_atoll = 0;
    if (atoll(num) != 42 || hooked_atoll != 1) {
        fprintf(stderr, "replace every slot: direct call of atoll is not hooked (%d slots)\n", slots);
        exit(1);
    }
    hooked_atoll = 0;
    if (atoll_via_data(num) != 42 || hooked_atoll != 1) {
        fprintf(stderr, "replace every slot: call of atoll through a data pointer is not hooked (%d slots)\n", slots);
        exit(1);
    }

    {
        union { atoll_t fp; void *ptr; } restore = { orig_atoll };
        CHK_PH(plthook_replace(plthook, "atoll", restore.ptr, NULL));
    }
    plthook_close(plthook);
    if (atoll(num) != 41 || atoll_via_data(num) != 41) {
        fprintf(stderr, "replace every slot: atoll is not restored\n");
        exit(1);
    }
}
#endif

int main(int argc, char **argv)
{
    double expected_result = strtod("3.7", NULL);
    enum open_mode open_mode;

    /* stdout is a pipe under make: make it unbuffered, so its lines stay in
       order with stderr and are not lost if the test crashes (_IOLBF needs a
       buffer size on Windows, where a size of 0 aborts the program) */
    setvbuf(stdout, NULL, _IONBF, 0);

    if (argc != 2) {
        show_usage(argv[0]);
        exit(1);
    }
    if (strcmp(argv[1], "open") == 0) {
        open_mode = OPEN_MODE_DEFAULT;
    } else if (strcmp(argv[1], "open_by_handle") == 0) {
        open_mode = OPEN_MODE_BY_HANDLE;
    } else if (strcmp(argv[1], "open_by_address") == 0) {
        open_mode = OPEN_MODE_BY_ADDRESS;
    } else {
        show_usage(argv[0]);
        exit(1);
    }

    /* Resolve the function addresses by lazy binding */
    // strtod_cdecl("3.7", NULL);
    strtod_lazy_binding();
#if defined(_WIN32)
    strtod_stdcall("3.7", NULL);
    strtod_fastcall("3.7", NULL);
    strtod_export_by_ordinal("3.7", NULL);
#endif

#if defined(__APPLE__) && defined(__arm64e__)
    if (test_pac_enforced_arm64e()) {
        /* needs signed function pointers to tell a stripped write apart */
        test_plain_got_slot_arm64e();
    }
    /* without pointer authentication this still checks that the slots are
       found, replaced, called through and that the originals are returned */
    test_ptrauth_schemas_arm64e();
#endif
#if defined(__APPLE__)
    test_replace_every_slot();
#endif
    hook_function_calls_in_executable(open_mode);
    hook_function_calls_in_library(open_mode);

    CHK_RESULT(strtod_cdecl, "3.7", expected_result);
#if defined(_WIN32)
    CHK_RESULT(strtod_stdcall, "3.7", expected_result);
    CHK_RESULT(strtod_fastcall, "3.7", expected_result);
    CHK_RESULT(strtod_export_by_ordinal, "3.7", expected_result);
#endif

    printf("success\n");
    return 0;
}
