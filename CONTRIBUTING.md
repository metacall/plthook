# Contributing to plthook

Thank you for helping. This file explains how the code is organized, how to
build and test it on each platform, and what a change needs before it is
merged.

## Layout

plthook is meant to be copied into other projects, so each platform is a
single C file, with no build system of its own:

| File | Platforms |
| --- | --- |
| `plthook.h` | the public API, shared by every platform |
| `plthook_elf.c` | Linux, Android, FreeBSD, NetBSD, OpenBSD, Solaris and Haiku |
| `plthook_osx.c` | macOS |
| `plthook_win32.c` | Windows (MSVC, MinGW-w64, Cygwin and MSYS2) |
| `test/` | the tests, the benchmarks and their makefiles |
| `.github/workflows/` | CI: `run-tests.yml`, `oracle-client.yml` and `benchmark.yml` |

Keep it that way: a change to a platform goes in its file, without new files
or dependencies, and a change to `plthook.h` is a change to the API of every
platform (see [API changes](#api-changes)).

## Running the tests

The tests are in `test/`. `testprog` hooks functions called by the executable
and by `libtest`, in every way an object can be opened, and checks the memory
protection plthook reports against the memory, also after `dlopen()` and
`dlclose()`.

### Linux, the BSDs and Haiku (GNU make)

```sh
cd test
make check
```

`make check` runs the main tests of the platform. On Linux it is
`relro_pie_tests`: the tests with no RELRO, partial and full RELRO, and PIE.
CI runs more of these targets:

| Target | What it runs |
| --- | --- |
| `make run_tests` | the tests once, with the current flags |
| `make relro_pie_m32_tests` | the same matrix in 32-bit (needs `gcc-multilib`) |
| `make relro_pie_tests_on_valgrind` | under valgrind, including 32-bit |
| `make run_tests EXTRA_CFLAGS="-O2 -fsanitize=address"` | with your own flags |

Other architectures run on QEMU user mode, with a cross compiler:

```sh
make relro_pie_tests TARGET_PLATFORM=aarch64-linux-gnu
make relro_pie_tests TARGET_PLATFORM=powerpc64le-linux-gnu QEMU_ARCH=ppc64le
```

The `Dockerfile` at the root has every cross compiler that CI uses
(`docker build -t metacall/plthook .`).

### macOS

```sh
cd test
make run_tests
make fat_tests            # universal (fat) libraries, 32 and 64-bit headers
make parse_arm64e_tests   # the arm64e parser, against dyld_info
make arm64e_tests         # arm64e at runtime (Apple Silicon)
```

### Windows

With MSVC, from a Developer Command Prompt (or `test\run-test.bat`, which finds
Visual Studio with `vswhere`):

```bat
cd test
nmake /f Makefile.win32 check
```

With MinGW-w64, Cygwin or MSYS2, use GNU make as on Linux: `make run_tests`.

### Android

The tests are built with the NDK (`test/android/jni`) and run on a device or an
emulator with `test/android/run_tests.sh`.

## Benchmarks

`make bench` (`nmake /f Makefile.win32 bench` with MSVC) measures the public
API: opening objects, enumerating and replacing entries, and opening every
loaded object with 0 to 1024 extra libraries. It writes `benchmark.json`
(Google Benchmark format) and `benchmark.md`:

```sh
cd test
make bench
make bench BENCH_ARGS="-n 0,64 -r 3 -f open"   # fewer libraries, repetitions, a filter
```

CI runs them on Ubuntu, macOS and Windows. Each commit to `master` adds its
results to a history with charts, in the `gh-pages` branch, and each pull
request is compared with it in the summary of its benchmark jobs, which flags
a case more than twice as slow.

The results of two CI runs can differ by up to about 2 times on the same code,
because each run gets another machine: compare a change with the trend over
several commits, or measure before and after on the same machine with
`make bench`. A change made for performance should show its numbers.

## Code style

- C, built with gcc, clang and MSVC: no compiler extensions without a fallback,
  and nothing newer than what those compilers support on the oldest platform
  in CI.
- Four spaces, no tabs, and the style of the surrounding code.
- No warnings. The tests build with `-Wall -Wextra -Wpedantic -Wconversion`
  and `-Werror` with gcc and clang (on Cygwin, only the conversion warnings
  are errors for now), and with MSVC warnings C4244 and C4267 as errors. `-Wconversion` reports implicit conversions that
  can change a value: make them explicit only when the value is known to fit.
- Errors are reported with `set_errmsg()` and an error code from `plthook.h`,
  never by printing or aborting.
- plthook is not thread-safe (the error message and the snapshot of memory
  regions are global): keep new global state to what is necessary.

## API changes

plthook is used by copying it, often pinned to a version, so the API is kept
stable:

- prefer a change inside a platform's file to a new function;
- a new function or field is documented in `plthook.h` and `README.md`, and
  implemented on every platform, or returns `PLTHOOK_NOT_IMPLEMENTED` where it
  cannot be;
- the behavior of an existing function does not change without a strong
  reason, and the change is described in `CHANGELOG.md`.

## Commits and pull requests

- One logical change per commit. The subject starts with the area it changes
  (`elf:`, `osx:`, `win32:`, `test:`, `ci:`), and is a sentence that ends with
  a period, for example `osx: open images with more than 8 segments.` The body
  explains why the change is needed, and how it was tested when that is not
  obvious.
- A fix comes with a test that fails without it, when the platform allows it.
- Add the change to `CHANGELOG.md`, in the version being prepared, with its
  date.
- Pull requests run the whole CI matrix (Linux on several architectures,
  macOS, Windows, the BSDs, Haiku and Android). Some jobs depend on virtual
  machines or emulators that occasionally fail to start: those are re-run, but
  a failure in a test is not merged.

## License

By contributing, you agree that your contributions are licensed under the
2-clause BSD license in [LICENSE](LICENSE).
