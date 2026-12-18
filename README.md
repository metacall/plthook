# PLTHook

[![Tests](https://github.com/metacall/plthook/actions/workflows/run-tests.yml/badge.svg)](https://github.com/metacall/plthook/actions/workflows/run-tests.yml)
[![Benchmarks](https://github.com/metacall/plthook/actions/workflows/benchmark.yml/badge.svg)](https://github.com/metacall/plthook/actions/workflows/benchmark.yml)
[![Oracle Client Test](https://github.com/metacall/plthook/actions/workflows/oracle-client.yml/badge.svg)](https://github.com/metacall/plthook/actions/workflows/oracle-client.yml)
[![License: BSD-2-Clause](https://img.shields.io/badge/license-BSD--2--Clause-blue.svg)](LICENSE)

A small C library that hooks the calls an executable or a library makes to
functions of other libraries, by changing the entries of its PLT (ELF), IAT
(Windows) or symbol pointers (macOS). In other words, it allows monkey patching
compiled functions from libraries or executables into your own functions and
redirect the flow, consequently modifying the behavior of the program.

This is the fork of [kubo/plthook][kubo] maintained by [MetaCall][metacall] and
used by [metacall/core][core]. For a complete CMake example project, see
[metacall/plthook-poc][poc]; for the performance of each commit, see the
[benchmarks](#benchmarks). Changes are listed in the [changelog](CHANGELOG.md).

[kubo]: https://github.com/kubo/plthook
[metacall]: https://github.com/metacall
[core]: https://github.com/metacall/core
[poc]: https://github.com/metacall/plthook-poc

## Features

- **ELF** (Linux, Android, the BSDs, Solaris and Haiku): PLT entries
  (`JUMP_SLOT`) and GOT entries (`GLOB_DAT`, used by code built with
  `-fno-plt`), with any RELRO, PIE, and lazy or immediate binding.
- **PE** (Windows): the IAT, including delay-loaded DLLs, functions
  imported by ordinal, and decorated 32-bit names (`_name@8`).
- **Mach-O** (macOS): bindings, weak and lazy bindings, chained fixups,
  **arm64e** pointer authentication and universal (fat) binaries.
- Opens an object by file name, by handle or by any address inside it.
- Returns the original function, to call it from the hook.
- Makes read-only entries writable while it replaces them.
- No build system and no dependencies: one header and one C file.

## How it works

Note: this is not a precise explanation; some details are omitted.

### What is the PLT (or the IAT)

When a function calls a function of another file, the call goes through the
PLT (on Unix, with ELF) or the IAT (on Windows).

![Figure 1: calls through the PLT](images/figure1.svg)

When the caller is in the same file as the callee, the distance between them
is known when the file is compiled, so `some_func()` calls `foo_func()` with
relative addressing. When the caller is in another file, it cannot be known:
the callers read the address in the PLT entry of `foo_func()` and jump to it.
The entries are resolved when the process starts or at the first call (lazy
binding).

### What plthook does

![Figure 2: the PLT entry changed by plthook](images/figure2.svg)

plthook changes the address in a PLT entry. When `program` calls `foo_func()`,
`hook_foo_func()` is called instead. The calls from `libfoo.so` and
`libbar.so` do not change.

### Calling the original function from the hook

#### When the hook is outside of the file it modifies

![Figure 3: the hook in another library](images/figure3.svg)

When `hook_foo_func()` is in `libbar.so`, it can simply call `foo_func()`: the
call goes through the PLT entry of `libbar.so`, which still points to the
original.

#### When the hook is inside of the file it modifies

![Figure 4: the hook in the modified file](images/figure4.svg)

When `hook_foo_func()` is in `program`, calling `foo_func()` would call the hook
again, until the stack overflows. Call the original through a pointer instead,
set from the last argument of `plthook_replace()`.

## Usage

Copy `plthook.h` and the file of your platform into your project:
`plthook_elf.c`, `plthook_osx.c` or `plthook_win32.c`. On Linux, link with
`-ldl` if your C library needs it.

To intercept the calls to `recv()` made by `libfoo.so.1`:

```c
#include <stdio.h>
#include <sys/socket.h>
#include "plthook.h"

/* Called instead of recv() when libfoo.so.1 calls it. */
static ssize_t my_recv(int sockfd, void *buf, size_t len, int flags)
{
    ssize_t rv;

    /* ... do your task: logging, etc. ... */
    rv = recv(sockfd, buf, len, flags); /* calls the real recv() */
    /* ... do your task: check the received data, etc. ... */
    return rv;
}

int install_hook_function(void)
{
    plthook_t *plthook;

    if (plthook_open(&plthook, "libfoo.so.1") != 0) {
        printf("plthook_open error: %s\n", plthook_error());
        return -1;
    }
    if (plthook_replace(plthook, "recv", (void*)my_recv, NULL) != 0) {
        printf("plthook_replace error: %s\n", plthook_error());
        plthook_close(plthook);
        return -1;
    }
    plthook_close(plthook);
    return 0;
}
```

When `my_recv()` is in the file it hooks ([figure 4](#when-the-hook-is-inside-of-the-file-it-modifies)),
keep the address of the original and call it:

```c
static ssize_t (*recv_func)(int sockfd, void *buf, size_t len, int flags);

static ssize_t my_recv(int sockfd, void *buf, size_t len, int flags)
{
    return (*recv_func)(sockfd, buf, len, flags); /* calls the real recv() */
}

int install_hook_function(void)
{
    plthook_t *plthook;

    /* opens the file that contains recv_func, that is, this one */
    if (plthook_open_by_address(&plthook, &recv_func) != 0) {
        printf("plthook_open error: %s\n", plthook_error());
        return -1;
    }
    if (plthook_replace(plthook, "recv", (void*)my_recv, (void**)&recv_func) != 0) {
        printf("plthook_replace error: %s\n", plthook_error());
        plthook_close(plthook);
        return -1;
    }
    plthook_close(plthook);
    return 0;
}
```

To list the entries of an object:

```c
int print_plt_entries(const char *filename)
{
    plthook_t *plthook;
    unsigned int pos = 0; /* must start at zero */
    const char *name;
    void **addr;

    if (plthook_open(&plthook, filename) != 0) {
        printf("plthook_open error: %s\n", plthook_error());
        return -1;
    }
    while (plthook_enum(plthook, &pos, &name, &addr) == 0) {
        printf("%p(%p) %s\n", (void*)addr, *addr, name);
    }
    plthook_close(plthook);
    return 0;
}
```

## API

```c
int plthook_open(plthook_t **plthook_out, const char *filename);
int plthook_open_by_handle(plthook_t **plthook_out, void *handle);
int plthook_open_by_address(plthook_t **plthook_out, void *address);
int plthook_enum(plthook_t *plthook, unsigned int *pos, const char **name_out, void ***addr_out);
int plthook_enum_with_prot(plthook_t *plthook, unsigned int *pos, const char **name_out, void ***addr_out, int *prot);
int plthook_enum_entry(plthook_t *plthook, unsigned int *pos, plthook_entry_t *entry);
int plthook_replace(plthook_t *plthook, const char *funcname, void *funcaddr, void **oldfunc);
void plthook_close(plthook_t *plthook);
const char *plthook_error(void);
```

- The functions that return `int` return 0 on success, or a `PLTHOOK_*` error
  code from `plthook.h`; `plthook_error()` describes the last error.
- `plthook_open()` opens a loaded object by name (`NULL` is the executable; on
  Windows, a module name), `plthook_open_by_handle()` by the handle of
  `dlopen()` or `LoadLibrary()`, and `plthook_open_by_address()` by an address
  inside it.
- The `plthook_enum*()` functions return one entry per call, starting with
  `*pos` at 0, and `EOF` after the last one. `plthook_enum_with_prot()` adds
  the memory protection (ELF and macOS); `plthook_enum_entry()` fills a
  `plthook_entry_t` (macOS), with the addend, the protection, whether the
  symbol is weak, and how an arm64e entry is signed.
- `plthook_replace()` writes `funcaddr` in the entry of `funcname`, and the
  original function in `*oldfunc` if it is not `NULL`. On macOS it replaces
  every entry of the symbol. On Windows, functions imported by ordinal are
  named `dll_name:@ordinal`.
- `plthook_close()` frees the handle; the hooks stay installed.

## Supported platforms

| Platform | Architectures | Tested in CI |
| --- | --- | --- |
| Linux (glibc) | x86_64, i386, arm, armhf, arm64, ppc, ppc64le, riscv64, s390x, loongarch64 | yes (on QEMU except x86_64 and i386), also with valgrind and sanitizers |
| Linux (uClibc) | x86_64, i686 | yes |
| Android | x86_64, x86, arm64-v8a, armeabi-v7a | yes (run on x86_64, API 34) |
| FreeBSD | x86_64, arm64 | yes (12.4 and 15.0) |
| NetBSD | x86_64, arm64 | yes (10.1) |
| OpenBSD | x86_64 | no; `plthook_replace()` fails on 7.3 and later ([#21](https://github.com/metacall/plthook/issues/21)) |
| Haiku | x86_64 | yes |
| Solaris | x86_64 | no |
| macOS | x86_64, arm64, arm64e | yes (15 and 26) |
| macOS 10.14 and earlier | x86_64 | no |
| Windows (MSVC) | x86, x64 | yes (Visual Studio 2022 and 2025 runners) |
| Windows (MinGW-w64, MSYS2) | x86, x64 | yes (mingw32, mingw64 and ucrt64) |
| Windows (clang, MSYS2) | x64 | yes (clang64) |
| Windows (Cygwin) | x64 | yes |

## Limitations

- Only calls through the entries are hooked: not calls inside the same file,
  inlined functions, or function pointers taken before the replacement.
- Each object is hooked separately.
- Not thread-safe: open and replace from one thread at a time.
- On glibc, musl, FreeBSD and NetBSD, the memory protection is read again only
  when objects are loaded or unloaded, so a change made with `mprotect()`
  between two opens is not seen.

## Benchmarks

The benchmarks run for every commit, and each pull request is compared with
them:

- [Ubuntu](https://metacall.github.io/plthook/benchmark/ubuntu-latest/)
- [macOS](https://metacall.github.io/plthook/benchmark/macos-latest/)
- [Windows](https://metacall.github.io/plthook/benchmark/windows-latest/)

In 0.3.0, opening every object with 1024 libraries loaded went from 4565 ms to
4.9 ms on Linux, and from 4085 ms to 118 ms on macOS.

## Contributing and tests

Run the tests with `cd test && make check`. See
[CONTRIBUTING.md](CONTRIBUTING.md) for the other platforms and the benchmarks.

## Credits and license

Written by [Kubo Takehiro](https://github.com/kubo).
[Vicente Eduardo Ferrer Garcia](https://github.com/viferga) is now the main
maintainer of this fork, which includes contributions from
[Daniel Deptford](https://github.com/redmercury), [JC Liang](https://github.com/tntljc),
[yug105](https://github.com/yug105), [cdobbyn](https://github.com/cdobbyn),
[mreastman](https://github.com/mreastman), [asymingt](https://github.com/asymingt)
and [zllang](https://github.com/zllang). 2-clause BSD license: see [LICENSE](LICENSE).
