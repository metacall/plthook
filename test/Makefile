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
CFLAGS_WARNING = -Wall -Wextra -Wpedantic
# endif
CFLAGS = $(CFLAGS_WARNING) $(EXTRA_CFLAGS) $(OPT_CFLAGS)
LDFLAGS = $(EXTRA_LDFLAGS) $(OPT_LDFLAGS)
EXEEXT =
SOEXT = so
LIBS = -ldl -lm
PLTHOOK_C = plthook_elf.c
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
  PLTHOOK_C = plthook_win32.c
  DEF_FILE = libtest.def -Wl,--out-implib=libtest.a
  # TODO:
  # CFLAGS_WARNING += -Werror
endif

ifneq (,$(findstring CYGWIN,$(UNAME_S)))
  # Cygwin
  CFLAGS_SHARED = -shared
  EXEEXT = .exe
  SOEXT = dll
  LIBS = -ldbghelp
  PLTHOOK_C = plthook_win32.c
  DEF_FILE = libtest.def -Wl,--out-implib=libtest.a
  # TODO:
  # CFLAGS_WARNING += -Werror
endif

ifeq ($(UNAME_S),Darwin)
  # OS X
  CFLAGS_SHARED = -shared -fPIC -Wno-deprecated-declarations
  LIBS = -ldl
  PLTHOOK_C = plthook_osx.c
  CFLAGS_WARNING += -Werror
endif

all: libtest.$(SOEXT) testprog$(EXEEXT)

libtest.$(SOEXT): libtest.c libtest.h
	$(CC) $(CFLAGS_SHARED) $(CFLAGS) -DLIBTEST_DLL -o libtest.$(SOEXT) libtest.c $(DEF_FILE) -lm $(LDFLAGS)

testprog$(EXEEXT): testprog.c testlazybinding.c ../$(PLTHOOK_C) libtest.h
	$(CC) $(CFLAGS_EXE) $(CFLAGS) -o testprog$(EXEEXT) -I.. testprog.c testlazybinding.c ../$(PLTHOOK_C) -L. -ltest $(LIBS) $(LDFLAGS)

run_tests: clean libtest.$(SOEXT) testprog$(EXEEXT)
	$(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open
	$(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open --cache
	$(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open_by_handle
	$(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open_by_handle --cache
	test "$(SKIP_OPEN_BY_ADDRESS_TEST)" || env $(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open_by_address
	test "$(SKIP_OPEN_BY_ADDRESS_TEST)" || env $(LIBPATH_ENV) $(KICK_CMD) ./testprog$(EXEEXT) open_by_address --cache

check: $(TESTS)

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
arm64e_tests:
	@echo ------------ check arm64e ------------
	$(MAKE) run_tests "EXTRA_CFLAGS=-arch arm64e"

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

# ---------------------------------------------------------------------------
# Scalability benchmark for plthook_mem_prot_cache_begin()/end() (ELF only).
#
#   make scalability                       # sweep SCAL_LIBS, CSV on stdout
#   make scalability SCAL_MAPS=20000       # emulate a process with many maps
#   make scalability_check                 # CI: assert cached < uncached
#   make scalability_profile               # strace syscall counts + gprofng
# ---------------------------------------------------------------------------
SCAL_CFLAGS ?= -O2 -g
SCAL_LIBS ?= 0 25 50 100 200 400 800
SCAL_MAPS ?= 0
SCAL_REPS ?= 7
SCAL_PROFILE_LIBS ?= 400
SCAL_PROFILE_REPS ?= 20

testscalability$(EXEEXT): testscalability.c ../$(PLTHOOK_C) ../plthook.h
	$(CC) $(CFLAGS) $(SCAL_CFLAGS) -I.. -o testscalability$(EXEEXT) testscalability.c ../$(PLTHOOK_C) $(LIBS) $(LDFLAGS)

scalability: libtest.$(SOEXT) testscalability$(EXEEXT)
	@./testscalability$(EXEEXT) --header-only
	@for n in $(SCAL_LIBS); do \
	  $(KICK_CMD) ./testscalability$(EXEEXT) -n $$n -k $(SCAL_MAPS) -r $(SCAL_REPS) -l ./libtest.$(SOEXT) || exit 1; \
	done

# CI check: for every experiment, the cached median must be strictly lower
# than the uncached median. Sizes start at 25 libraries because at n=0 the
# timings are sub-millisecond and too noisy for shared CI runners.
# All sizes run even if one fails, so the report is complete; results are
# written to $(SCAL_CHECK_OUT).csv and a markdown table $(SCAL_CHECK_OUT).md.
SCAL_CHECK_LIBS ?= 25 50 100 200
SCAL_CHECK_REPS ?= 5
SCAL_CHECK_OUT ?= scalability

scalability_check: libtest.$(SOEXT) testscalability$(EXEEXT)
	@rc=0; \
	./testscalability$(EXEEXT) --header-only > $(SCAL_CHECK_OUT).csv; \
	for n in $(SCAL_CHECK_LIBS); do \
	  $(LIBPATH_ENV) $(KICK_CMD) ./testscalability$(EXEEXT) --assert -n $$n -k $(SCAL_MAPS) -r $(SCAL_CHECK_REPS) -l ./libtest.$(SOEXT) >> $(SCAL_CHECK_OUT).csv || rc=1; \
	done; \
	cat $(SCAL_CHECK_OUT).csv; \
	awk -F, -v cc="$(CC)" -v cflags="$(OPT_CFLAGS)" -v arch="`uname -m`" \
	  -f scalability_md.awk $(SCAL_CHECK_OUT).csv > $(SCAL_CHECK_OUT).md; \
	echo "markdown report: $(SCAL_CHECK_OUT).md"; \
	exit $$rc

# Most of the uncached cost is kernel time spent generating /proc/self/maps,
# which user-space samplers (gprof/gprofng) cannot see. So the profile reports:
#   1. how many times /proc/self/maps is opened (strace, exact),
#   2. user vs system CPU time (/usr/bin/time),
#   3. optionally (SCAL_GPROFNG=1) gprofng user-space hot functions.
# Expected /proc/self/maps opens for O objects and R reps:
#   uncached: (R + 2) * O + 1      cached: O + R + 2
# (O opens come from the openability filter, +1 pass is warm-up, +1 from
# counting maps lines.)
SCAL_PROFILE_ARGS = --no-verify -n $(SCAL_PROFILE_LIBS) -k $(SCAL_MAPS) -r $(SCAL_PROFILE_REPS) -l ./libtest.$(SOEXT)

scalability_profile: libtest.$(SOEXT) testscalability$(EXEEXT)
	@for m in uncached cached; do \
	  echo "================ $$m ================"; \
	  strace -f -e trace=openat -o scal_$$m.strace ./testscalability$(EXEEXT) --only $$m $(SCAL_PROFILE_ARGS) || exit 1; \
	  echo "/proc/self/maps opens: `grep -c '/proc/self/maps' scal_$$m.strace`"; \
	  /usr/bin/time -f "time: wall %es  user %Us  sys %Ss" ./testscalability$(EXEEXT) --only $$m $(SCAL_PROFILE_ARGS) >/dev/null || exit 1; \
	  if [ -n "$(SCAL_GPROFNG)" ]; then \
	    rm -rf scal_$$m.er; \
	    gprofng collect app -o scal_$$m.er ./testscalability$(EXEEXT) --only $$m $(SCAL_PROFILE_ARGS) >/dev/null 2>&1 || exit 1; \
	    gprofng display text -limit 15 -functions scal_$$m.er 2>/dev/null | head -30; \
	  fi; \
	done

clean:
	$(RM) libtest.$(SOEXT) testprog$(EXEEXT) testscalability$(EXEEXT)
	$(RM) scalability*.csv scalability*.md
	$(RM) -r scal_uncached.er scal_cached.er scal_uncached.strace scal_cached.strace
