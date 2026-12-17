/*
 * benchmark.c -- performance benchmarks of the plthook public API.
 *
 * Every case times one operation of the library through its public functions
 * only, repeated until a repetition lasts at least the minimum time, and
 * reports the median of the repetitions per operation. The results are
 * printed as a table and, with -o, written as Google Benchmark JSON, which is
 * the format the benchmark history of the CI is stored in.
 *
 * Cases:
 *   open/executable          plthook_open(NULL) + plthook_close()
 *   open/by_handle           plthook_open_by_handle() of the test library + close
 *   open/by_address          plthook_open_by_address() of the test library + close
 *   enum/executable          one plthook_enum() pass over the executable
 *   enum/library             one plthook_enum() pass over the test library
 *   replace/first            plthook_replace() of the first import of the executable
 *   replace/last             plthook_replace() of its last import
 *   open_all/libs:N          plthook_open_by_address() + close of every loaded
 *                            object, with N copies of the test library loaded
 *
 * The replace cases put back the address the slot already holds, so they do
 * not change the behaviour of the program.
 *
 * Usage:
 *   benchmark [-l LIBRARY] [-n COUNTS] [-r REPETITIONS] [-t MILLISECONDS]
 *             [-f FILTER] [-o FILE] [-m FILE]
 *
 *   -l  test library to open and to copy (default ./libtest.so)
 *   -n  comma-separated library counts for open_all (default 0,64,256,1024)
 *   -r  repetitions per case (default 5)
 *   -t  minimum time of a repetition in milliseconds (default 100)
 *   -f  run only the cases whose name contains FILTER
 *   -o  write the results as Google Benchmark JSON to FILE
 *   -m  write the results as a Markdown table to FILE
 */
#if defined(__linux__) || defined(__CYGWIN__)
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#else
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#else
#include <link.h>
#endif
#endif
#include "plthook.h"

#ifdef _WIN32
#define DEFAULT_LIBRARY "./libtest.dll"
#define LIBRARY_SUFFIX ".dll"
#else
#define DEFAULT_LIBRARY "./libtest.so"
#define LIBRARY_SUFFIX ".so"
#endif

#define MAX_RESULTS 64
#define MAX_REPETITIONS 101
#define MAX_COUNTS 16

typedef int (*bench_fn_t)(void *arg);

typedef struct {
    const char *name;
    double divisor; /* nanoseconds per unit */
} unit_t;

static const unit_t unit_ns = {"ns", 1.0};
static const unit_t unit_us = {"us", 1e3};
static const unit_t unit_ms = {"ms", 1e6};

typedef struct {
    char name[64];
    const unit_t *unit;
    uint64_t iterations;
    unsigned int repetitions;
    double real_median, real_min, real_max; /* ns per iteration */
    double cpu_median;                      /* ns per iteration */
    size_t objects;                         /* open_all only */
} result_t;

typedef struct {
    void **items;
    size_t len;
    size_t cap;
} list_t;

static result_t results[MAX_RESULTS];
static size_t num_results;
static unsigned int repetitions = 5;
static uint64_t min_time_ns = 100 * 1000000ull;
static const char *filter;

static void fail(const char *what, const char *detail)
{
    fprintf(stderr, "benchmark: %s%s%s\n", what, detail ? ": " : "", detail ? detail : "");
    exit(1);
}

static void list_add(list_t *list, void *item)
{
    if (list->len == list->cap) {
        size_t cap = list->cap ? list->cap * 2 : 64;
        void **items = realloc(list->items, cap * sizeof(void *));
        if (items == NULL) {
            fail("out of memory", NULL);
        }
        list->items = items;
        list->cap = cap;
    }
    list->items[list->len++] = item;
}

/* ------------------------------------------------------------------------ */
/* platform: clocks, libraries, files and loaded objects                    */

#ifdef _WIN32

static uint64_t real_ns(void)
{
    static LARGE_INTEGER frequency;
    LARGE_INTEGER counter;
    uint64_t c, f;

    if (frequency.QuadPart == 0) {
        QueryPerformanceFrequency(&frequency);
    }
    QueryPerformanceCounter(&counter);
    c = (uint64_t)counter.QuadPart;
    f = (uint64_t)frequency.QuadPart;
    return c / f * 1000000000ull + c % f * 1000000000ull / f;
}

static uint64_t cpu_ns(void)
{
    FILETIME creation, exit_time, kernel, user;
    ULARGE_INTEGER k, u;

    GetProcessTimes(GetCurrentProcess(), &creation, &exit_time, &kernel, &user);
    k.LowPart = kernel.dwLowDateTime;
    k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime;
    u.HighPart = user.dwHighDateTime;
    return (k.QuadPart + u.QuadPart) * 100; /* in units of 100 ns */
}

static const char *last_error(void)
{
    static char buf[256];
    DWORD len = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                               NULL, GetLastError(), 0, buf, (DWORD)sizeof(buf), NULL);
    while (len > 0 && (buf[len - 1] == '\r' || buf[len - 1] == '\n')) {
        buf[--len] = '\0';
    }
    return buf;
}

static void *lib_open(const char *path)
{
    void *handle = LoadLibraryA(path);
    if (handle == NULL) {
        fail(path, last_error());
    }
    return handle;
}

static void *lib_symbol(void *handle, const char *name)
{
    FARPROC proc = GetProcAddress(handle, name);
    void *address;
    if (proc == NULL) {
        fail(name, last_error());
    }
    memcpy(&address, &proc, sizeof(address)); /* a function pointer as data */
    return address;
}

static void lib_close(void *handle)
{
    FreeLibrary(handle);
}

static void copy_file(const char *from, const char *to)
{
    if (!CopyFileA(from, to, FALSE)) {
        fail(to, last_error());
    }
}

static void remove_file(const char *path)
{
    DeleteFileA(path);
}

static void make_temp_dir(char *dir, size_t size)
{
    char tmp[MAX_PATH];
    DWORD len = GetTempPathA((DWORD)sizeof(tmp), tmp);
    if (len == 0 || len >= sizeof(tmp)) {
        fail("cannot get the temporary directory", last_error());
    }
    snprintf(dir, size, "%splthook-benchmark-%lu-%lu", tmp,
             (unsigned long)GetCurrentProcessId(), (unsigned long)GetTickCount());
    if (!CreateDirectoryA(dir, NULL)) {
        fail(dir, last_error());
    }
}

static void remove_dir(const char *dir)
{
    RemoveDirectoryA(dir);
}

static void collect_objects(list_t *objects)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    MODULEENTRY32 module;

    if (snapshot == INVALID_HANDLE_VALUE) {
        fail("cannot list the loaded modules", last_error());
    }
    module.dwSize = sizeof(module);
    if (Module32First(snapshot, &module)) {
        do {
            list_add(objects, module.modBaseAddr);
        } while (Module32Next(snapshot, &module));
    }
    CloseHandle(snapshot);
}

static void host_name(char *buf, size_t size)
{
    DWORD len = (DWORD)size;
    if (!GetComputerNameA(buf, &len)) {
        buf[0] = '\0';
    }
}

static long cpu_count(void)
{
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return (long)info.dwNumberOfProcessors;
}

#else /* _WIN32 */

static uint64_t clock_ns(clockid_t id)
{
    struct timespec ts;
    clock_gettime(id, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static uint64_t real_ns(void)
{
    return clock_ns(CLOCK_MONOTONIC);
}

static uint64_t cpu_ns(void)
{
    return clock_ns(CLOCK_PROCESS_CPUTIME_ID);
}

static void *lib_open(const char *path)
{
    void *handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL) {
        fail("dlopen failed", dlerror());
    }
    return handle;
}

static void *lib_symbol(void *handle, const char *name)
{
    void *address = dlsym(handle, name);
    if (address == NULL) {
        fail("dlsym failed", dlerror());
    }
    return address;
}

static void lib_close(void *handle)
{
    dlclose(handle);
}

static void copy_file(const char *from, const char *to)
{
    char buf[65536];
    int in = open(from, O_RDONLY), out;
    ssize_t n;

    if (in < 0) {
        fail("cannot open", from);
    }
    out = open(to, O_WRONLY | O_CREAT | O_TRUNC, 0700);
    if (out < 0) {
        fail("cannot create", to);
    }
    while ((n = read(in, buf, sizeof(buf))) > 0) {
        if (write(out, buf, (size_t)n) != n) {
            fail("cannot write", to);
        }
    }
    if (n < 0) {
        fail("cannot read", from);
    }
    close(in);
    close(out);
}

static void remove_file(const char *path)
{
    unlink(path);
}

static void make_temp_dir(char *dir, size_t size)
{
    const char *tmp = getenv("TMPDIR");
    snprintf(dir, size, "%s/plthook-benchmark-XXXXXX", tmp ? tmp : "/tmp");
    if (mkdtemp(dir) == NULL) {
        fail("cannot create a temporary directory", strerror(errno));
    }
}

static void remove_dir(const char *dir)
{
    rmdir(dir);
}

#ifdef __APPLE__
static void collect_objects(list_t *objects)
{
    uint32_t i, n = _dyld_image_count();
    for (i = 0; i < n; i++) {
        list_add(objects, (void *)_dyld_get_image_header(i));
    }
}
#else
static int collect_object(struct dl_phdr_info *info, size_t size, void *data)
{
    (void)size;
    /* the program headers are inside the object */
    list_add(data, (void *)info->dlpi_phdr);
    return 0;
}

static void collect_objects(list_t *objects)
{
    dl_iterate_phdr(collect_object, objects);
}
#endif

static void host_name(char *buf, size_t size)
{
    if (gethostname(buf, size - 1) != 0) {
        buf[0] = '\0';
    }
}

static long cpu_count(void)
{
    return sysconf(_SC_NPROCESSORS_ONLN);
}

#endif /* _WIN32 */

/* ------------------------------------------------------------------------ */
/* runner                                                                   */

static void run_iterations(bench_fn_t fn, void *arg, uint64_t iterations)
{
    uint64_t i;
    for (i = 0; i < iterations; i++) {
        if (fn(arg) != 0) {
            fail("plthook error", plthook_error());
        }
    }
}

static int compare_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static double median(double *values, unsigned int n)
{
    qsort(values, n, sizeof(double), compare_double);
    return (n % 2) ? values[n / 2] : (values[n / 2 - 1] + values[n / 2]) / 2;
}

static int selected(const char *name)
{
    return filter == NULL || strstr(name, filter) != NULL;
}

/*
 * Time fn: find how many iterations a repetition needs to last at least the
 * minimum time (which also warms up), then time the repetitions.
 */
static result_t *run_case(const char *name, const unit_t *unit, bench_fn_t fn, void *arg)
{
    double real[MAX_REPETITIONS], cpu[MAX_REPETITIONS];
    uint64_t iterations = 1;
    result_t *result;
    unsigned int r;

    if (num_results == MAX_RESULTS) {
        fail("too many results", name);
    }
    for (;;) {
        uint64_t start = real_ns(), elapsed, next;
        run_iterations(fn, arg, iterations);
        elapsed = real_ns() - start;
        if (elapsed >= min_time_ns || iterations >= 1000000000ull) {
            break;
        }
        /* aim at the minimum time, growing at most tenfold per round */
        next = elapsed ? iterations * min_time_ns / elapsed + 1 : iterations * 10;
        if (next > iterations * 10) {
            next = iterations * 10;
        }
        iterations = next > iterations ? next : iterations * 2;
    }
    for (r = 0; r < repetitions; r++) {
        uint64_t real_start = real_ns(), cpu_start = cpu_ns();
        run_iterations(fn, arg, iterations);
        real[r] = (double)(real_ns() - real_start) / (double)iterations;
        cpu[r] = (double)(cpu_ns() - cpu_start) / (double)iterations;
    }

    result = &results[num_results++];
    memset(result, 0, sizeof(*result));
    snprintf(result->name, sizeof(result->name), "%s", name);
    result->unit = unit;
    result->iterations = iterations;
    result->repetitions = repetitions;
    result->real_median = median(real, repetitions);
    result->real_min = real[0];                 /* sorted by median() */
    result->real_max = real[repetitions - 1];
    result->cpu_median = median(cpu, repetitions);
    fprintf(stderr, "%-24s %12.3f %s\n", name, result->real_median / unit->divisor, unit->name);
    return result;
}

/* ------------------------------------------------------------------------ */
/* cases                                                                    */

static int bench_open_executable(void *arg)
{
    plthook_t *plthook;
    int rv = plthook_open(&plthook, NULL);
    (void)arg;
    if (rv == 0) {
        plthook_close(plthook);
    }
    return rv;
}

static int bench_open_by_handle(void *handle)
{
    plthook_t *plthook;
    int rv = plthook_open_by_handle(&plthook, handle);
    if (rv == 0) {
        plthook_close(plthook);
    }
    return rv;
}

static int bench_open_by_address(void *address)
{
    plthook_t *plthook;
    int rv = plthook_open_by_address(&plthook, address);
    if (rv == 0) {
        plthook_close(plthook);
    }
    return rv;
}

static int bench_enum(void *plthook)
{
    unsigned int pos = 0;
    const char *name;
    void **addr;
    int rv;

    while ((rv = plthook_enum(plthook, &pos, &name, &addr)) == 0) {
    }
    return rv == EOF ? 0 : rv;
}

typedef struct {
    plthook_t *plthook;
    const char *name;
    void *address;
} replace_arg_t;

static int bench_replace(void *arg)
{
    replace_arg_t *replace = arg;
    return plthook_replace(replace->plthook, replace->name, replace->address, NULL);
}

static int bench_open_all(void *arg)
{
    list_t *objects = arg;
    size_t i;

    for (i = 0; i < objects->len; i++) {
        int rv = bench_open_by_address(objects->items[i]);
        if (rv != 0) {
            return rv;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------------ */
/* loaded objects and library copies                                        */

static int contains(const list_t *list, const void *item)
{
    size_t i;
    for (i = 0; i < list->len; i++) {
        if (list->items[i] == item) {
            return 1;
        }
    }
    return 0;
}

/*
 * The loaded objects plthook can open (not e.g. the vDSO on Linux). Why an
 * object cannot be opened is printed once per object.
 */
static size_t openable_objects(list_t *objects)
{
    static list_t reported = {NULL, 0, 0};
    list_t all = {NULL, 0, 0};
    size_t i;

    collect_objects(&all);
    objects->len = 0;
    for (i = 0; i < all.len; i++) {
        plthook_t *plthook;
        if (plthook_open_by_address(&plthook, all.items[i]) == 0) {
            plthook_close(plthook);
            list_add(objects, all.items[i]);
        } else if (!contains(&reported, all.items[i])) {
            fprintf(stderr, "open_all: cannot open the object at %p: %s\n", all.items[i], plthook_error());
            list_add(&reported, all.items[i]);
        }
    }
    fprintf(stderr, "open_all: %lu of the %lu loaded objects can be opened\n",
            (unsigned long)objects->len, (unsigned long)all.len);
    free(all.items);
    return objects->len;
}

typedef struct {
    char dir[256];
    list_t paths;
    list_t handles;
} copies_t;

/* global so that it is removed also when the benchmark fails */
static copies_t copies;

/*
 * Load copies of the library until there are count of them. Each copy is a
 * different file, as the dynamic loader loads a file only once.
 */
static void load_copies(const char *library, size_t count)
{
    while (copies.handles.len < count) {
        char *path = malloc(sizeof(copies.dir) + 32);
        void *handle;
        if (path == NULL) {
            fail("out of memory", NULL);
        }
        snprintf(path, sizeof(copies.dir) + 32, "%s/lib%lu" LIBRARY_SUFFIX, copies.dir,
                 (unsigned long)copies.handles.len);
        list_add(&copies.paths, path);
        copy_file(library, path);
        handle = lib_open(path);
        list_add(&copies.handles, handle);
    }
}

static void unload_copies(void)
{
    size_t i;
    for (i = 0; i < copies.paths.len; i++) {
        if (i < copies.handles.len) {
            lib_close(copies.handles.items[i]);
        }
        remove_file(copies.paths.items[i]);
        free(copies.paths.items[i]);
    }
    free(copies.handles.items);
    free(copies.paths.items);
    memset(&copies.paths, 0, sizeof(copies.paths));
    memset(&copies.handles, 0, sizeof(copies.handles));
    if (copies.dir[0] != '\0') {
        remove_dir(copies.dir);
        copies.dir[0] = '\0';
    }
}

/* ------------------------------------------------------------------------ */
/* output                                                                   */

static void print_table(void)
{
    size_t i;
    printf("%-24s %12s %14s %14s %14s %14s %6s\n",
           "case", "iterations", "median", "min", "max", "cpu", "unit");
    for (i = 0; i < num_results; i++) {
        const result_t *r = &results[i];
        double d = r->unit->divisor;
        printf("%-24s %12llu %14.3f %14.3f %14.3f %14.3f %6s",
               r->name, (unsigned long long)r->iterations, r->real_median / d,
               r->real_min / d, r->real_max / d, r->cpu_median / d, r->unit->name);
        if (r->objects) {
            printf("  (%lu objects)", (unsigned long)r->objects);
        }
        printf("\n");
    }
}

static void write_json(const char *path, const char *executable)
{
    FILE *fp = fopen(path, "w");
    char host[256] = "", date[64] = "";
    time_t t = time(NULL);
    size_t i;

    if (fp == NULL) {
        fail("cannot create", path);
    }
    host_name(host, sizeof(host));
    strftime(date, sizeof(date), "%Y-%m-%dT%H:%M:%SZ", gmtime(&t));
    fprintf(fp, "{\n  \"context\": {\n");
    fprintf(fp, "    \"date\": \"%s\",\n", date);
    fprintf(fp, "    \"host_name\": \"%s\",\n", host);
    fprintf(fp, "    \"executable\": \"%s\",\n", executable);
    fprintf(fp, "    \"num_cpus\": %ld,\n", cpu_count());
    fprintf(fp, "    \"library_build_type\": \"release\"\n");
    fprintf(fp, "  },\n  \"benchmarks\": [\n");
    for (i = 0; i < num_results; i++) {
        const result_t *r = &results[i];
        double d = r->unit->divisor;
        fprintf(fp, "    {\n");
        fprintf(fp, "      \"name\": \"%s\",\n", r->name);
        fprintf(fp, "      \"run_name\": \"%s\",\n", r->name);
        fprintf(fp, "      \"run_type\": \"iteration\",\n");
        fprintf(fp, "      \"repetitions\": %u,\n", r->repetitions);
        fprintf(fp, "      \"threads\": 1,\n");
        fprintf(fp, "      \"iterations\": %llu,\n", (unsigned long long)r->iterations);
        fprintf(fp, "      \"real_time\": %.3f,\n", r->real_median / d);
        fprintf(fp, "      \"cpu_time\": %.3f,\n", r->cpu_median / d);
        fprintf(fp, "      \"time_unit\": \"%s\",\n", r->unit->name);
        fprintf(fp, "      \"real_time_min\": %.3f,\n", r->real_min / d);
        fprintf(fp, "      \"real_time_max\": %.3f", r->real_max / d);
        if (r->objects) {
            fprintf(fp, ",\n      \"objects\": %lu", (unsigned long)r->objects);
        }
        fprintf(fp, "\n    }%s\n", i + 1 < num_results ? "," : "");
    }
    fprintf(fp, "  ]\n}\n");
    if (fclose(fp) != 0) {
        fail("cannot write", path);
    }
}

static void write_markdown(const char *path)
{
    FILE *fp = fopen(path, "w");
    size_t i;

    if (fp == NULL) {
        fail("cannot create", path);
    }
    fprintf(fp, "| case | median | min | max | cpu | unit | iterations | objects |\n");
    fprintf(fp, "|---|--:|--:|--:|--:|---|--:|--:|\n");
    for (i = 0; i < num_results; i++) {
        const result_t *r = &results[i];
        double d = r->unit->divisor;
        fprintf(fp, "| `%s` | %.3f | %.3f | %.3f | %.3f | %s | %llu | ",
                r->name, r->real_median / d, r->real_min / d, r->real_max / d,
                r->cpu_median / d, r->unit->name, (unsigned long long)r->iterations);
        if (r->objects) {
            fprintf(fp, "%lu |\n", (unsigned long)r->objects);
        } else {
            fprintf(fp, " |\n");
        }
    }
    if (fclose(fp) != 0) {
        fail("cannot write", path);
    }
}

/* ------------------------------------------------------------------------ */

static void usage(const char *arg0)
{
    fprintf(stderr, "Usage: %s [-l LIBRARY] [-n COUNTS] [-r REPETITIONS] [-t MILLISECONDS] [-f FILTER] [-o FILE] [-m FILE]\n", arg0);
    exit(1);
}

static unsigned long parse_number(const char *text, unsigned long max, const char *arg0)
{
    char *end;
    unsigned long value;

    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || value > max) {
        usage(arg0);
    }
    return value;
}

int main(int argc, char **argv)
{
    const char *library = DEFAULT_LIBRARY;
    const char *count_list = "0,64,256,1024";
    unsigned long counts[MAX_COUNTS];
    size_t num_counts = 0, c;
    const char *output = NULL;
    const char *markdown = NULL;
    const char *p;
    void *handle, *address;
    plthook_t *executable, *lib;
    int i;

    for (i = 1; i < argc; i += 2) {
        const char *opt = argv[i];
        const char *value = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (strlen(opt) != 2 || opt[0] != '-' || value == NULL) {
            usage(argv[0]);
        }
        switch (opt[1]) {
        case 'l': library = value; break;
        case 'n': count_list = value; break;
        case 'r': repetitions = (unsigned int)parse_number(value, MAX_REPETITIONS, argv[0]); break;
        case 't': min_time_ns = parse_number(value, 3600000, argv[0]) * 1000000ull; break;
        case 'f': filter = value; break;
        case 'o': output = value; break;
        case 'm': markdown = value; break;
        default: usage(argv[0]);
        }
    }
    if (repetitions == 0) {
        usage(argv[0]);
    }
    /* library counts for open_all, increasing, as copies are only added */
    for (p = count_list; *p != '\0'; ) {
        char number[32];
        size_t len = strcspn(p, ",");
        if (len == 0 || len >= sizeof(number) || num_counts == MAX_COUNTS) {
            usage(argv[0]);
        }
        memcpy(number, p, len);
        number[len] = '\0';
        p += len + (p[len] == ',');
        counts[num_counts] = parse_number(number, 100000, argv[0]);
        if (num_counts > 0 && counts[num_counts] <= counts[num_counts - 1]) {
            fail("the library counts must be increasing", count_list);
        }
        num_counts++;
    }

    handle = lib_open(library);
    address = lib_symbol(handle, "strtod_cdecl");

    if (selected("open/executable")) {
        run_case("open/executable", &unit_us, bench_open_executable, NULL);
    }
    if (selected("open/by_handle")) {
        run_case("open/by_handle", &unit_us, bench_open_by_handle, handle);
    }
    if (selected("open/by_address")) {
        run_case("open/by_address", &unit_us, bench_open_by_address, address);
    }

    if (plthook_open(&executable, NULL) != 0 || plthook_open_by_handle(&lib, handle) != 0) {
        fail("plthook_open failed", plthook_error());
    }
    if (selected("enum/executable")) {
        run_case("enum/executable", &unit_ns, bench_enum, executable);
    }
    if (selected("enum/library")) {
        run_case("enum/library", &unit_ns, bench_enum, lib);
    }
    if (selected("replace/")) {
        replace_arg_t first = {executable, NULL, NULL}, last = {executable, NULL, NULL};
        unsigned int pos = 0;
        const char *name;
        void **addr;
        while (plthook_enum(executable, &pos, &name, &addr) == 0) {
            if (first.name == NULL) {
                first.name = name;
                first.address = *addr;
            }
            last.name = name;
            last.address = *addr;
        }
        if (first.name == NULL) {
            fail("the executable has no imports", NULL);
        }
        if (selected("replace/first")) {
            run_case("replace/first", &unit_ns, bench_replace, &first);
        }
        if (selected("replace/last")) {
            run_case("replace/last", &unit_ns, bench_replace, &last);
        }
    }
    plthook_close(lib);
    plthook_close(executable);

    if (selected("open_all/")) {
        list_t objects = {NULL, 0, 0};

        make_temp_dir(copies.dir, sizeof(copies.dir));
        atexit(unload_copies);
        for (c = 0; c < num_counts; c++) {
            char name[64];
            snprintf(name, sizeof(name), "open_all/libs:%lu", counts[c]);
            if (selected(name)) {
                load_copies(library, counts[c]);
                openable_objects(&objects);
                run_case(name, &unit_ms, bench_open_all, &objects)->objects = objects.len;
            }
        }
        free(objects.items);
        unload_copies();
    }

    lib_close(handle);
    print_table();
    if (output != NULL) {
        write_json(output, argv[0]);
    }
    if (markdown != NULL) {
        write_markdown(markdown);
    }
    return 0;
}
