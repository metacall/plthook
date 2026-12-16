#define _GNU_SOURCE
#include <stdio.h>
#include <dlfcn.h>
#include <string.h>
#include <plthook.h>

typedef signed int sword;

void OCIClientVersion(sword *featureRelease,
                      sword *releaseUpdate,
                      sword *releaseUpdateRevision,
                      sword *increment,
                      sword *ext);

/* Print the image and symbol an address belongs to, as dladdr sees it. */
static void describe(const char *what, void *addr)
{
    Dl_info info;

    if (addr == NULL) {
        fprintf(stderr, "    %-5s NULL\n", what);
        return;
    }
    if (!dladdr(addr, &info)) {
        /* dladdr need not set an error, so dlerror may return NULL */
        const char *error = dlerror();
        fprintf(stderr, "    %-5s %p: dladdr failed: %s\n", what, addr, error ? error : "unknown error");
        return;
    }
    fprintf(stderr, "    %-5s %p: %s in %s", what, addr,
            info.dli_sname ? info.dli_sname : "?", info.dli_fname ? info.dli_fname : "?");
    if (info.dli_saddr != NULL) {
        fprintf(stderr, " +0x%llx", (unsigned long long)((size_t)addr - (size_t)info.dli_saddr));
    }
    fprintf(stderr, "\n");
}

static int check_import_addresses(plthook_t *ph)
{
    unsigned int pos = 0;
    plthook_entry_t entry;
    int cnt = 0;
    int err = 0;

    fprintf(stderr, "Checking import addresses\n");
    while (plthook_enum_entry(ph, &pos, &entry) == 0) {
        cnt++;
        void *symaddr = dlsym(RTLD_DEFAULT, entry.name + 1);
        if ((size_t)*entry.addr != (size_t)symaddr + (size_t)entry.addend) {
            if (entry.addend) {
                fprintf(stderr, "%p:%p:%p:%s + 0x%llx\n", (void *)entry.addr, *entry.addr, symaddr, entry.name, (unsigned long long)entry.addend);
            } else {
                fprintf(stderr, "%p:%p:%p:%s\n", (void *)entry.addr, *entry.addr, symaddr, entry.name);
            }
            /* where the slot points and where dlsym says the symbol is */
            describe("bound", *entry.addr);
            describe("dlsym", symaddr);
            err++;
        }
    }
    fprintf(stderr, "number of entries: %d, mismatches: %d\n", cnt, err);
    return (err || cnt == 0) ? 1 : 0;
}

int main()
{
    sword ver[5];
    OCIClientVersion(&ver[0], &ver[1], &ver[2], &ver[3], &ver[4]);
    fprintf(stderr, "Oracle Client Version: %d.%d.%d.%d.%d\n", ver[0], ver[1], ver[2], ver[3], ver[4]);

    void *symaddr = dlsym(RTLD_DEFAULT, "OCIClientVersion");
    if (symaddr == NULL) {
        fprintf(stderr, "dlsym error: %s\n", dlerror());
        return 1;
    }
    plthook_t *ph;
    if (plthook_open_by_address(&ph, symaddr) != 0) {
        fprintf(stderr, "plthook_open error: %s\n", plthook_error());
        return 1;
    }
    if (check_import_addresses(ph) != 0) {
        return 1;
    }
    plthook_close(ph);
    return 0;
}
