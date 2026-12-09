/*
 * testscalability.c -- scalability benchmark for plthook_mem_prot_cache_*().
 *
 * Without the memory protection cache, every plthook_open*() call re-reads
 * the whole process memory map (/proc/self/maps on Linux, vm_region_64() on
 * macOS). Opening N loaded objects in a process with M mappings therefore
 * costs O(N * M), and since M grows with N this is effectively quadratic.
 * With plthook_mem_prot_cache_begin() the map is read once and every open
 * only scans an in-memory array.
 *
 * This program reproduces that situation and times both code paths:
 *
 *   1. It copies a shared library (default: ./libtest.so) N times into a
 *      temporary directory and dlopen()s every copy (distinct files give
 *      distinct loaded images), adding N objects and several mappings each.
 *   2. It optionally adds K extra anonymous mappings with alternating
 *      protections (so the kernel cannot merge them), to emulate a large
 *      process without building more libraries.
 *   3. It collects every loaded object (dl_iterate_phdr() on ELF platforms,
 *      the dyld image list on macOS) and verifies that
 *      plthook_enum_with_prot() yields identical entries with and without
 *      the cache.
 *   4. It times R passes of plthook_open_by_address() + plthook_close() over
 *      all objects, uncached and cached (alternating order), and prints a CSV
 *      line with median/min timings and the speedup.
 *
 * The maps_lines column is the number of /proc/self/maps lines on Linux and
 * the number of vm_region_64() regions on macOS.
 *
 * Usage:
 *   testscalability [-n LIBS] [-k EXTRA_MAPS] [-r REPS] [-l LIBPATH]
 *                   [--only cached|uncached] [--no-verify] [--assert]
 *                   [--header] [--header-only]
 *
 * --only runs just one mode (handy under strace / gprofng to attribute cost).
 * --assert exits with status 1 unless the cached median is strictly lower
 *          than the uncached median (used by `make scalability_check` in CI).
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach/mach.h>
#include <mach-o/dyld.h>
#else
#include <link.h>
#endif
#include "plthook.h"

#define MODE_BOTH     0
#define MODE_CACHED   1
#define MODE_UNCACHED 2

typedef struct {
    void *addr;   /* an address inside the object (its program headers) */
    char *name;
} object_t;

typedef struct {
    object_t *objs;
    size_t len;
    size_t cap;
} object_list_t;

static const char csv_header[] =
    "libs,extra_maps,maps_lines,objects,reps,"
    "uncached_median_ms,uncached_min_ms,cached_median_ms,cached_min_ms,"
    "uncached_us_per_open,cached_us_per_open,speedup\n";

static void die(const char *fmt, const char *arg)
{
    fprintf(stderr, "testscalability: ");
    fprintf(stderr, fmt, arg);
    fprintf(stderr, "\n");
    exit(1);
}

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static double median(double *v, size_t n)
{
    qsort(v, n, sizeof(double), cmp_double);
    return (n % 2) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

#ifdef __APPLE__
/* Number of memory regions, as walked by plthook_osx.c's set_mem_prot(). */
static size_t count_maps_lines(void)
{
    mach_port_t task = mach_task_self();
    vm_address_t addr = 0;
    vm_size_t size;
    vm_region_basic_info_data_64_t info;
    mach_msg_type_number_t info_count;
    memory_object_name_t object = 0;
    size_t n = 0;

    for (;;) {
        info_count = VM_REGION_BASIC_INFO_COUNT_64;
        if (vm_region_64(task, &addr, &size, VM_REGION_BASIC_INFO_64,
                         (vm_region_info_t)&info, &info_count, &object) != KERN_SUCCESS) {
            break;
        }
        n++;
        if (addr + size <= addr) {
            break;
        }
        addr += size;
    }
    return n;
}
#else
static size_t count_maps_lines(void)
{
    FILE *fp = fopen("/proc/self/maps", "r");
    size_t n = 0;
    int c;
    if (fp == NULL) {
        return 0;
    }
    while ((c = fgetc(fp)) != EOF) {
        if (c == '\n') {
            n++;
        }
    }
    fclose(fp);
    return n;
}
#endif

static void copy_file(const char *src, const char *dst)
{
    char buf[65536];
    ssize_t r;
    int in = open(src, O_RDONLY);
    int out;
    if (in < 0) {
        die("cannot open %s (run `make libtest.so` first or pass -l)", src);
    }
    out = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0700);
    if (out < 0) {
        die("cannot create %s", dst);
    }
    while ((r = read(in, buf, sizeof(buf))) > 0) {
        if (write(out, buf, (size_t)r) != r) {
            die("short write to %s", dst);
        }
    }
    close(in);
    close(out);
}

/* Temporary directory holding the library copies, removed at exit. */
static char copies_dir[4096];
static int copies_count = 0;

static void remove_library_copies(void)
{
    char path[4200];
    int i;
    for (i = 0; i < copies_count; i++) {
        snprintf(path, sizeof(path), "%s/libscal_%d.so", copies_dir, i);
        unlink(path);
    }
    if (copies_dir[0] != '\0') {
        rmdir(copies_dir);
    }
}

/* dlopen() `n` distinct copies of `libpath`. The files are kept until process
 * exit because plthook_osx.c re-reads chained fixups from the image file. */
static void load_library_copies(const char *libpath, int n)
{
    char path[4200];
    const char *tmpdir = getenv("TMPDIR");
    int i;

    if (n <= 0) {
        return;
    }
    snprintf(copies_dir, sizeof(copies_dir), "%s/plthook-scal-XXXXXX", tmpdir ? tmpdir : "/tmp");
    if (mkdtemp(copies_dir) == NULL) {
        die("mkdtemp failed for %s", copies_dir);
    }
    atexit(remove_library_copies);
    for (i = 0; i < n; i++) {
        snprintf(path, sizeof(path), "%s/libscal_%d.so", copies_dir, i);
        copy_file(libpath, path);
        copies_count = i + 1;
        if (dlopen(path, RTLD_NOW | RTLD_LOCAL) == NULL) {
            die("dlopen failed: %s", dlerror());
        }
    }
}

/* Add `k` extra VMAs by alternating page protections in one anonymous map. */
static void add_extra_mappings(int k)
{
    long pagesz = sysconf(_SC_PAGESIZE);
    char *base;
    int i;

    if (k <= 0) {
        return;
    }
    base = mmap(NULL, (size_t)k * (size_t)pagesz, PROT_READ,
                MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED) {
        die("mmap failed: %s", strerror(errno));
    }
    for (i = 1; i < k; i += 2) {
        if (mprotect(base + (size_t)i * (size_t)pagesz, (size_t)pagesz,
                     PROT_READ | PROT_WRITE) != 0) {
            die("mprotect failed: %s (raise vm.max_map_count?)", strerror(errno));
        }
    }
}

static void object_list_add(object_list_t *list, const void *addr, const char *name)
{
    if (list->len == list->cap) {
        list->cap = list->cap ? list->cap * 2 : 64;
        list->objs = realloc(list->objs, list->cap * sizeof(object_t));
        if (list->objs == NULL) {
            die("%s", "out of memory");
        }
    }
    list->objs[list->len].addr = (void *)(uintptr_t)addr;
    list->objs[list->len].name = strdup((name && name[0]) ? name : "(main)");
    list->len++;
}

#ifdef __APPLE__
static void collect_objects(object_list_t *list)
{
    uint32_t i, cnt = _dyld_image_count();
    for (i = 0; i < cnt; i++) {
        const struct mach_header *mh = _dyld_get_image_header(i);
        if (mh != NULL) {
            /* The mach header is the image base, which dladdr() resolves. */
            object_list_add(list, mh, _dyld_get_image_name(i));
        }
    }
}
#else
static int collect_cb(struct dl_phdr_info *info, size_t size, void *data)
{
    (void)size;
    if (info->dlpi_phdr != NULL) {
        /* dlpi_phdr lies inside the object even for non-PIE executables,
         * where dlpi_addr is 0. */
        object_list_add((object_list_t *)data, info->dlpi_phdr, info->dlpi_name);
    }
    return 0;
}

static void collect_objects(object_list_t *list)
{
    dl_iterate_phdr(collect_cb, list);
}
#endif

/* Keep only objects plthook can open (e.g. drops linux-vdso if unsupported). */
static void filter_openable(object_list_t *list, size_t *skipped)
{
    size_t i, j = 0;
    *skipped = 0;
    for (i = 0; i < list->len; i++) {
        plthook_t *ph;
        if (plthook_open_by_address(&ph, list->objs[i].addr) == 0) {
            plthook_close(ph);
            list->objs[j++] = list->objs[i];
        } else {
            if (*skipped < 5) {
                fprintf(stderr, "skip: %s: %s\n", list->objs[i].name, plthook_error());
            }
            free(list->objs[i].name);
            (*skipped)++;
        }
    }
    list->len = j;
}

static uint64_t fnv1a(uint64_t h, const void *data, size_t len)
{
    const unsigned char *p = (const unsigned char *)data;
    while (len--) {
        h ^= *p++;
        h *= 1099511628211ULL;
    }
    return h;
}

static uint64_t object_signature(void *addr, unsigned int *count)
{
    plthook_t *ph;
    unsigned int pos = 0;
    const char *name;
    void **slot;
    int prot;
    uint64_t h = 1469598103934665603ULL;

    *count = 0;
    if (plthook_open_by_address(&ph, addr) != 0) {
        die("plthook_open_by_address: %s", plthook_error());
    }
    while (plthook_enum_with_prot(ph, &pos, &name, &slot, &prot) == 0) {
        h = fnv1a(h, name, strlen(name));
        h = fnv1a(h, &slot, sizeof(slot));
        h = fnv1a(h, &prot, sizeof(prot));
        (*count)++;
    }
    plthook_close(ph);
    return h;
}

static void verify(const object_list_t *list)
{
    size_t i;
    uint64_t *sig = malloc(list->len * sizeof(uint64_t));
    unsigned int *cnt = malloc(list->len * sizeof(unsigned int));
    unsigned long total = 0;

    if (sig == NULL || cnt == NULL) {
        die("%s", "out of memory");
    }
    for (i = 0; i < list->len; i++) {
        sig[i] = object_signature(list->objs[i].addr, &cnt[i]);
        total += cnt[i];
    }
    if (plthook_mem_prot_cache_begin() != 0) {
        die("plthook_mem_prot_cache_begin: %s", plthook_error());
    }
    for (i = 0; i < list->len; i++) {
        unsigned int c;
        uint64_t s = object_signature(list->objs[i].addr, &c);
        if (s != sig[i] || c != cnt[i]) {
            plthook_mem_prot_cache_end();
            die("cached/uncached enum mismatch for %s", list->objs[i].name);
        }
    }
    plthook_mem_prot_cache_end();
    fprintf(stderr, "verify: OK (%lu objects, %lu PLT/GOT entries identical cached vs uncached)\n",
            (unsigned long)list->len, total);
    free(sig);
    free(cnt);
}

/* One timed pass: open + close every object. Returns elapsed milliseconds. */
static double run_pass(const object_list_t *list, int cached)
{
    size_t i;
    double t0 = now_ms();
    if (cached && plthook_mem_prot_cache_begin() != 0) {
        die("plthook_mem_prot_cache_begin: %s", plthook_error());
    }
    for (i = 0; i < list->len; i++) {
        plthook_t *ph;
        if (plthook_open_by_address(&ph, list->objs[i].addr) != 0) {
            die("plthook_open_by_address: %s", plthook_error());
        }
        plthook_close(ph);
    }
    if (cached) {
        plthook_mem_prot_cache_end();
    }
    return now_ms() - t0;
}

int main(int argc, char **argv)
{
    int nlibs = 0, extra = 0, reps = 7, mode = MODE_BOTH;
    int do_verify = 1, header = 0, do_assert = 0, status = 0;
    const char *libpath = "./libtest.so";
    object_list_t list = {NULL, 0, 0};
    size_t skipped, maps_lines;
    double *tu, *tc;
    double u_med = 0, u_min = 0, c_med = 0, c_min = 0;
    int i;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "-n") == 0 && i + 1 < argc) {
            nlibs = atoi(argv[++i]);
        } else if (strcmp(a, "-k") == 0 && i + 1 < argc) {
            extra = atoi(argv[++i]);
        } else if (strcmp(a, "-r") == 0 && i + 1 < argc) {
            reps = atoi(argv[++i]);
        } else if (strcmp(a, "-l") == 0 && i + 1 < argc) {
            libpath = argv[++i];
        } else if (strcmp(a, "--only") == 0 && i + 1 < argc) {
            const char *m = argv[++i];
            if (strcmp(m, "cached") == 0) {
                mode = MODE_CACHED;
            } else if (strcmp(m, "uncached") == 0) {
                mode = MODE_UNCACHED;
            } else {
                die("unknown --only mode: %s", m);
            }
        } else if (strcmp(a, "--no-verify") == 0) {
            do_verify = 0;
        } else if (strcmp(a, "--assert") == 0) {
            do_assert = 1;
        } else if (strcmp(a, "--header") == 0) {
            header = 1;
        } else if (strcmp(a, "--header-only") == 0) {
            fputs(csv_header, stdout);
            return 0;
        } else {
            fprintf(stderr,
                    "Usage: %s [-n LIBS] [-k EXTRA_MAPS] [-r REPS] [-l LIBPATH]\n"
                    "          [--only cached|uncached] [--no-verify] [--assert] [--header] [--header-only]\n",
                    argv[0]);
            return 2;
        }
    }
    if (do_assert && mode != MODE_BOTH) {
        die("%s", "--assert needs both modes; it cannot be combined with --only");
    }
    if (reps < 1) {
        reps = 1;
    }

    load_library_copies(libpath, nlibs);
    add_extra_mappings(extra);
    collect_objects(&list);
    filter_openable(&list, &skipped);
    maps_lines = count_maps_lines();
    fprintf(stderr, "setup: %d library copies, %d extra maps -> %lu objects (%lu skipped), %lu maps lines\n",
            nlibs, extra, (unsigned long)list.len, (unsigned long)skipped, (unsigned long)maps_lines);
    if (list.len < (size_t)nlibs) {
        /* e.g. the dynamic loader deduplicated the copies into one image. */
        die("%s", "fewer openable objects than library copies were loaded");
    }

    if (do_verify) {
        verify(&list);
    }

    tu = calloc((size_t)reps, sizeof(double));
    tc = calloc((size_t)reps, sizeof(double));
    if (tu == NULL || tc == NULL) {
        die("%s", "out of memory");
    }
    /* Warm-up pass so page faults / dl caches don't land in the first sample. */
    run_pass(&list, mode != MODE_UNCACHED);

    for (i = 0; i < reps; i++) {
        /* Alternate order so neither mode systematically runs "second". */
        if (i % 2 == 0) {
            if (mode != MODE_CACHED) tu[i] = run_pass(&list, 0);
            if (mode != MODE_UNCACHED) tc[i] = run_pass(&list, 1);
        } else {
            if (mode != MODE_UNCACHED) tc[i] = run_pass(&list, 1);
            if (mode != MODE_CACHED) tu[i] = run_pass(&list, 0);
        }
    }
    if (mode != MODE_CACHED) {
        u_med = median(tu, (size_t)reps);
        u_min = tu[0];
    }
    if (mode != MODE_UNCACHED) {
        c_med = median(tc, (size_t)reps);
        c_min = tc[0];
    }

    if (header) {
        fputs(csv_header, stdout);
    }
    printf("%d,%d,%lu,%lu,%d,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f\n",
           nlibs, extra, (unsigned long)maps_lines, (unsigned long)list.len, reps,
           u_med, u_min, c_med, c_min,
           list.len ? u_med * 1e3 / (double)list.len : 0.0,
           list.len ? c_med * 1e3 / (double)list.len : 0.0,
           (c_med > 0 && u_med > 0) ? u_med / c_med : 0.0);
    fflush(stdout);

    if (do_assert) {
        if (c_med < u_med) {
            fprintf(stderr, "assert: PASS n=%d k=%d: cached median %.3f ms < uncached median %.3f ms\n",
                    nlibs, extra, c_med, u_med);
        } else {
            fprintf(stderr, "assert: FAIL n=%d k=%d: cached median %.3f ms >= uncached median %.3f ms\n",
                    nlibs, extra, c_med, u_med);
            status = 1;
        }
    }

    free(tu);
    free(tc);
    for (i = 0; (size_t)i < list.len; i++) {
        free(list.objs[i].name);
    }
    free(list.objs);
    return status;
}
