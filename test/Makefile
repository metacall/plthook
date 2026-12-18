#
# This Makefile works only with GNU make.
#

UNAME_S := $(shell uname -s)

# Debug
$(info UNAME_S=$(UNAME_S))
$(info CC=$(CC))

CFLAGS_SHARED = -shared -fPIC
# TODO: Solve issues for -Weverything in Clang
# ifeq ($(findstring clang,$(CC)),clang)
# CFLAGS_WARNING = -Weverything -Wpedantic
# else
# -Wconversion: -Wall and -Wextra do not warn about implicit conversions
# that can change a value, e.g. an int64_t stored into an int.
CFLAGS_WARNING = -Wall -Wextra -Wpedantic -Wconversion
# endif
CFLAGS = $(CFLAGS_WARNING) $(EXTRA_CFLAGS) $(OPT_CFLAGS)
LDFLAGS = $(EXTRA_LDFLAGS) $(OPT_LDFLAGS)
EXEEXT =
SOEXT = so
LIBS = -ldl -lm
PLTHOOK_C = plthook_elf.c
# the last of -z relro and -z norelro is the one used
NORELRO_LDFLAGS = -Wl,-z,norelro
TESTS = run_tests
KICK_CMD =
LIBPATH_ENV = LD_LIBRARY_PATH=.

ifeq ($(UNAME_S),Linux)
  # Linux
  TESTS = relro_pie_tests
  ifneq ($(TARGET_PLATFORM),)
    CC = $(TARGET_PLATFORM)-gcc$(if $(GCC_VERSION),-$(GCC_VERSION))
    KICK_CMD = qemu-$(or $(QEMU_ARCH),$(shell echo $(TARGET_PLATFORM) | sed -e 's/-.*//')) -L /usr/$(TARGET_PLATFORM)
  endif
  CFLAGS_WARNING += -Werror
endif

ifeq ($(UNAME_S),FreeBSD)
  # FreeBSD
  TESTS = relro_pie_tests
  LIBS = -lm -lutil
  CFLAGS_WARNING += -Werror
endif

ifeq ($(UNAME_S),NetBSD)
  # NetBSD
  TESTS = relro_pie_tests
  LIBS = -lm -lutil
  CFLAGS_WARNING += -Werror
endif

ifeq ($(UNAME_S),OpenBSD)
  # OpenBSD
  TESTS = relro_pie_tests
  LIBS = -lm
  LDFLAGS += -Wl,-z,norelro
  CFLAGS_WARNING += -Werror
endif

ifeq ($(UNAME_S),Haiku)
  # Haiku
  TESTS = relro_pie_tests
  LIBS = -lm -lbsd
  LDFLAGS += -Wl,-rpath,.
  LIBPATH_ENV =
  CFLAGS_WARNING += -Werror
endif

ifneq (,$(findstring MINGW,$(UNAME_S)))
  # Mingw
  CFLAGS_SHARED = -shared
  EXEEXT = .exe
  SOEXT = dll
  LIBS = -ldbghelp
  NORELRO_LDFLAGS =
  PLTHOOK_C = plthook_win32.c
  DEF_FILE = libtest.def -Wl,--out-implib=libtest.a
  CFLAGS_WARNING += -Werror
endif

ifneq (,$(findstring CYGWIN,$(UNAME_S)))
  # Cygwin
  CFLAGS_SHARED = -shared
  EXEEXT = .exe
  SOEXT = dll
  LIBS = -ldbghelp
  NORELRO_LDFLAGS =
  PLTHOOK_C = plthook_win32.c
  DEF_FILE = libtest.def -Wl,--out-implib=libtest.a
  # TODO:
  # CFLAGS_WARNING += -Werror
  CFLAGS_WARNING += -Werror=conversion -Werror=sign-conversion
endif

ifeq ($(UNAME_S),Darwin)
  # OS X
  CFLAGS_SHARED = -shared -fPIC -Wno-deprecated-declarations
  LIBS = -ldl
  NORELRO_LDFLAGS =
  PLTHOOK_C = plthook_osx.c
  CFLAGS_WARNING += -Werror
  TESTS = run_tests fat_tests
endif

all: libtest.$(SOEXT) testprog$(EXEEXT)

libtest.$(SOEXT): libtest.c libtest.h
	$(CC) $(CFLAGS_SHARED) $(CFLAGS) $(LIBTEST_CFLAGS) -DLIBTEST_DLL -o libtest.$(SOEXT) libtest.c $(DEF_FILE) -lm $(LDFLAGS)

testprog$(EXEEXT): testprog.c testlazybinding.c ../$(PLTHOOK_C) libtest.h
	$(CC) $(CFLAGS_EXE) $(CFLAGS) -o testprog$(EXEEXT) -I.. testprog.c testlazybinding.c ../$(PLTHOOK_C) -L. -ltest $(LIBS) $(LDFLAGS)

# a copy of libtest, which the loader takes as another library, and libtest
# without RELRO, where the protection of the slots differs (see the prot test
# in testprog.c); Mach-O and PE have no RELRO, and there it is another copy
libtest_prot.$(SOEXT): libtest.$(SOEXT)
	cp libtest.$(SOEXT) libtest_prot.$(SOEXT)

ifeq ($(NORELRO_LDFLAGS),)
libtest_norelro.$(SOEXT): libtest.$(SOEXT)
	cp libtest.$(SOEXT) libtest_norelro.$(SOEXT)
else
libtest_norelro.$(SOEXT): libtest.c libtest.h
	$(CC) $(CFLAGS_SHARED) $(CFLAGS) $(LIBTEST_CFLAGS) -DLIBTEST_DLL -DLIBTEST_PADDING=4096 -o libtest_norelro.$(SOEXT) libtest.c -lm $(LDFLAGS) $(NORELRO_LDFLAGS)
endif

run_tests: clean libtest.$(SOEXT) testprog$(EXEEXT) libtest_prot.$(SOEXT) libtest_norelro.$(SOEXT)
	$(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open
	$(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open_by_handle
	test "$(SKIP_OPEN_BY_ADDRESS_TEST)" || env $(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open_by_address
	$(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) prot ./libtest_prot.$(SOEXT) ./libtest_norelro.$(SOEXT)

check: $(TESTS)

# Benchmarks of the public API (see benchmark.c), built with optimization.
# BENCH_ARGS passes options, e.g. make bench BENCH_ARGS="-n 0,64 -r 3".
BENCH_CFLAGS = -O2
BENCH_ARGS =

benchmark$(EXEEXT): benchmark.c ../$(PLTHOOK_C) ../plthook.h
	$(CC) $(CFLAGS_WARNING) $(EXTRA_CFLAGS) $(BENCH_CFLAGS) -o benchmark$(EXEEXT) -I.. benchmark.c ../$(PLTHOOK_C) $(LIBS) $(LDFLAGS)

bench: libtest.$(SOEXT) benchmark$(EXEEXT)
	$(LIBPATH_ENV) $(KICK_CMD) ./benchmark$(EXEEXT) -l ./libtest.$(SOEXT) -o benchmark.json -m benchmark.md $(BENCH_ARGS)

# A universal library puts each slice partway into the file, which is a
# different path through the chained-fixups reader than a thin one.
# It is checked with both fat header layouts: FAT_MAGIC (the lipo default)
# and FAT_MAGIC_64 (lipo -fat64). The arm64e slice shares its cputype with
# arm64 and differs only in cpusubtype, so on Apple Silicon (where testprog
# loads the arm64 slice) picking the slice by cputype alone would parse the
# wrong one. No process here loads that slice, so it is built without
# OPT_CFLAGS (the sanitizer runtimes need not have an arm64e slice).
FAT_SLICES = libtest.x86_64.$(SOEXT) libtest.arm64.$(SOEXT) libtest.arm64e.$(SOEXT)

fat_tests:
	@echo ------------ fat check ------------
	$(MAKE) clean
	$(CC) $(CFLAGS_SHARED) $(CFLAGS) -arch x86_64 -DLIBTEST_DLL -Wl,-install_name,libtest.$(SOEXT) -o libtest.x86_64.$(SOEXT) libtest.c -lm $(LDFLAGS)
	$(CC) $(CFLAGS_SHARED) $(CFLAGS) -arch arm64 -DLIBTEST_DLL -Wl,-install_name,libtest.$(SOEXT) -o libtest.arm64.$(SOEXT) libtest.c -lm $(LDFLAGS)
	$(CC) $(CFLAGS_SHARED) $(CFLAGS_WARNING) -arch arm64e -DLIBTEST_DLL -Wl,-install_name,libtest.$(SOEXT) -o libtest.arm64e.$(SOEXT) libtest.c -lm
	@set -e; for layout in "" -fat64; do \
	  echo "------------ fat check ($${layout:-fat32}) ------------"; \
	  $(RM) libtest.$(SOEXT) testprog$(EXEEXT); \
	  lipo -create $$layout -output libtest.$(SOEXT) $(FAT_SLICES); \
	  lipo -detailed_info libtest.$(SOEXT); \
	  $(CC) $(CFLAGS_EXE) $(CFLAGS) -o testprog$(EXEEXT) -I.. testprog.c testlazybinding.c ../$(PLTHOOK_C) -L. -ltest $(LIBS) $(LDFLAGS); \
	  $(LIBPATH_ENV) ./testprog$(EXEEXT) open; \
	  $(LIBPATH_ENV) ./testprog$(EXEEXT) open_by_handle; \
	  test "$(SKIP_OPEN_BY_ADDRESS_TEST)" || env $(LIBPATH_ENV) ./testprog$(EXEEXT) open_by_address; \
	done
	$(RM) $(FAT_SLICES)

relro_pie_tests:
	@echo ------------ check ------------
	$(MAKE) run_tests "EXTRA_CFLAGS="
	@echo ------------ check Partial RELRO ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-Wl,-z,relro"
	@echo ------------ check Full RELRO ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-Wl,-z,relro,-z,now"
	@echo ------------ check PIE ------------
	$(MAKE) run_tests "CFLAGS_EXE=-fPIE -pie"
	@echo ------------ check PIE Partial RELRO ------------
	$(MAKE) run_tests "CFLAGS_EXE=-fPIE -pie" "EXTRA_CFLAGS=-Wl,-z,relro"
	@echo ------------ check PIE Full RELRO ------------
	$(MAKE) run_tests "CFLAGS_EXE=-fPIE -pie" "EXTRA_CFLAGS=-Wl,-z,relro,-z,now"
	@echo ------------ check Partial RELRO + -fno-plt ------------
	@touch dummy.c
	@if $(CC) -c dummy.c -fno-plt; then \
	  $(MAKE) run_tests "EXTRA_CFLAGS=-Wl,-z,relro -fno-plt"; \
	else \
	  echo "skip: -fno-plt isn't supported"; \
	fi

# arm64e (pointer authentication) on Apple Silicon. The images use the
# DYLD_CHAINED_PTR_ARM64E* chained-fixup formats and imports go through
# __auth_got, whose slots hold signed pointers. testprog both enumerates the
# imports and calls through the hooked slots, so this covers parsing the
# arm64e chains and writing correctly signed replacements.
# macOS only runs third-party arm64e binaries built with ptrauth ABI version
# 1 (`otool -hv` shows USR01), which the Xcode 26 toolchain produces; ABI
# version 0 (USR00, older toolchains) is killed at exec unless the
# -arm64e_preview_abi boot-arg is set. Where the probe cannot run this is
# skipped, or fails with ARM64E_REQUIRED=1 (used by CI, so the test cannot
# silently stop running). parse_arm64e_tests covers the parser everywhere.
arm64e_tests:
	@echo ------------ check arm64e ------------
	@echo 'int main(void) { return 0; }' > arm64e_probe.c
	$(CC) -arch arm64e -o arm64e_probe arm64e_probe.c
	otool -hv arm64e_probe
	@if ./arm64e_probe; then \
	  $(MAKE) run_tests "EXTRA_CFLAGS=-arch arm64e" && \
	  echo "------------ check arm64e with libtest in DYLD_CHAINED_PTR_ARM64E (1) ------------" && \
	  $(MAKE) run_tests "EXTRA_CFLAGS=-arch arm64e" "LIBTEST_CFLAGS=$(ARM64E_FMT1_CFLAGS)" && \
	  otool -hv libtest.so && \
	  xcrun dyld_info -fixup_chains libtest.so | grep -E 'pointer_format: +1 '; \
	elif [ -n "$(ARM64E_REQUIRED)" ]; then \
	  echo "error: this machine cannot execute arm64e binaries (needs ptrauth ABI USR01 from the Xcode 26 toolchain, or the -arm64e_preview_abi boot-arg)"; \
	  exit 1; \
	else \
	  echo "skip: this machine cannot execute arm64e binaries (needs ptrauth ABI USR01 from the Xcode 26 toolchain, or the -arm64e_preview_abi boot-arg)"; \
	fi

# Deployment target that makes the linker emit DYLD_CHAINED_PTR_ARM64E (1)
# instead of DYLD_CHAINED_PTR_ARM64E_USERLAND24 (12). The tests below check
# the format they get, so a toolchain change cannot silently drop coverage.
ARM64E_FMT1_CFLAGS = -mmacosx-version-min=11.0

# Run the Mach-O parser on arm64 and arm64e images (libtest and testprog)
# without executing them, and compare the enumerated binds with
# `dyld_info -fixups`, including the signing details (key, diversity, address
# diversity) of arm64e auth-binds. testarm64e runs natively, so this works on any
# macOS host. arm64 is the control: it must always pass.
PARSE_ARCHS = arm64 arm64e

testarm64e$(EXEEXT): testarm64e.c ../plthook_osx.c ../plthook.h
	$(CC) $(CFLAGS) -o testarm64e$(EXEEXT) -I.. testarm64e.c $(LDFLAGS)

parse_arm64e_tests: testarm64e$(EXEEXT)
	@set -e; for arch in $(PARSE_ARCHS); do \
	  echo "------------ check parser on $$arch images ------------"; \
	  $(CC) $(CFLAGS_SHARED) $(CFLAGS_WARNING) -arch $$arch -DLIBTEST_DLL -o libtest_$$arch.so libtest.c; \
	  $(CC) $(CFLAGS_WARNING) -arch $$arch -o testprog_$$arch -I.. testprog.c testlazybinding.c ../plthook_osx.c libtest_$$arch.so -ldl; \
	  for img in libtest_$$arch.so testprog_$$arch; do \
	    xcrun dyld_info -fixups $$img; \
	    xcrun dyld_info -fixups $$img | awk '$$4 ~ /bind/ { print $$3, $$5, $$6, $$7, $$8 }' > $$img.binds; \
	    ./testarm64e$(EXEEXT) $$img $$img.binds; \
	  done; \
	done
	@set -e; \
	echo "------------ check that arm64e images default to DYLD_CHAINED_PTR_ARM64E_USERLAND24 (12) ------------"; \
	xcrun dyld_info -fixup_chains libtest_arm64e.so | grep -E 'pointer_format: +12 '; \
	echo "------------ check parser on DYLD_CHAINED_PTR_ARM64E (1) ------------"; \
	$(CC) $(CFLAGS_SHARED) $(CFLAGS_WARNING) -arch arm64e $(ARM64E_FMT1_CFLAGS) -DLIBTEST_DLL -o libtest_arm64e_fmt1.so libtest.c; \
	xcrun dyld_info -fixups libtest_arm64e_fmt1.so; \
	xcrun dyld_info -fixup_chains libtest_arm64e_fmt1.so | grep -E 'pointer_format: +1 '; \
	xcrun dyld_info -fixups libtest_arm64e_fmt1.so | awk '$$4 ~ /bind/ { print $$3, $$5, $$6, $$7, $$8 }' > libtest_arm64e_fmt1.so.binds; \
	./testarm64e$(EXEEXT) libtest_arm64e_fmt1.so libtest_arm64e_fmt1.so.binds; \
	echo "------------ check parser on DYLD_CHAINED_PTR_ARM64E_USERLAND (9), synthetic ------------"; \
	./testarm64e$(EXEEXT) libtest_arm64e_fmt1.so libtest_arm64e_fmt1.so.binds 1:9

relro_pie_m32_tests:
	@echo ------------ check 32-bit ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-m32"
	@echo ------------ check 32-bit Partial RELRO ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-m32 -Wl,-z,relro"
	@echo ------------ check 32-bit Full RELRO ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-m32 -Wl,-z,relro,-z,now"
	@echo ------------ check 32-bit PIE ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-m32" "CFLAGS_EXE=-fPIE -pie"

relro_pie_tests_on_valgrind:
	@echo ------------ check on valgrind ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=" KICK_CMD=valgrind
	@echo ------------ check Full RELRO on valgrind  ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-Wl,-z,relro,-z,now" KICK_CMD=valgrind
	@echo ------------ check 32-bit on valgrind ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-m32" KICK_CMD=valgrind
	@echo ------------ check 32-bit Full RELRO on valgrind ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-m32 -Wl,-z,relro,-z,now" KICK_CMD=valgrind

clean:
	$(RM) libtest.$(SOEXT) libtest_prot.$(SOEXT) libtest_norelro.$(SOEXT) testprog$(EXEEXT) benchmark$(EXEEXT) benchmark.json benchmark.md
	$(RM) testarm64e$(EXEEXT) libtest_*.so testprog_* *.binds arm64e_probe arm64e_probe.c
	$(RM) $(FAT_SLICES)
