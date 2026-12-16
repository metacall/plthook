#define _GNU_SOURCE
#include <stdio.h>
#include <dlfcn.h>
#include <stdint.h>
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

/*
 * Functions exported with a resolver (e.g. memcpy or strcmp in
 * libsystem_platform, whose resolver picks a $VARIANT$ for the CPU) are bound
 * by dyld to a stub in the exporting image, while dlsym runs the resolver and
 * returns the implementation. So such a slot does not hold the dlsym address
 * although it is bound correctly. How the stub is found (resolver flags,
 * re-exports under another name, function variants) changes between macOS
 * releases, so this does not follow it: a mismatch is accepted when there is
 * no addend, the bound address is in the same image as the dlsym result, and
 * no symbol starts at the bound address, as for a stub. A slot pointing at
 * another function, or into another image, is still a mismatch.
 */
static int is_resolver_stub(void *bound, void *symaddr, int64_t addend, const char **why)
{
    Dl_info bound_info, sym_info;

    if (addend != 0 || bound == NULL || symaddr == NULL) {
        *why = "it has an addend or no address";
        return 0;
    }
    if (!dladdr(bound, &bound_info) || !dladdr(symaddr, &sym_info)) {
        *why = "dladdr failed";
        return 0;
    }
    if (bound_info.dli_fbase != sym_info.dli_fbase) {
        *why = "the bound address and the dlsym result are not in the same image";
        return 0;
    }
    if (bound_info.dli_sname != NULL && bound_info.dli_saddr == bound) {
        *why = "the bound address is another symbol, not a stub";
        return 0;
    }
    return 1;
}

static int check_import_addresses(plthook_t *ph)
{
    unsigned int pos = 0;
    plthook_entry_t entry;
    int cnt = 0;
    int exact = 0;
    int stubs = 0;
    int err = 0;

    fprintf(stderr, "Checking import addresses\n");
    while (plthook_enum_entry(ph, &pos, &entry) == 0) {
        cnt++;
        void *symaddr = dlsym(RTLD_DEFAULT, entry.name + 1);
        if ((size_t)*entry.addr == (size_t)symaddr + (size_t)entry.addend) {
            exact++;
        } else {
            const char *why = NULL;
            if (is_resolver_stub(*entry.addr, symaddr, entry.addend, &why)) {
                fprintf(stderr, "resolver stub: %s bound to stub %p (dlsym %p)\n",
                        entry.name, *entry.addr, symaddr);
                stubs++;
                continue;
            }
            if (entry.addend) {
                fprintf(stderr, "%p:%p:%p:%s + 0x%llx\n", (void *)entry.addr, *entry.addr, symaddr, entry.name, (unsigned long long)entry.addend);
            } else {
                fprintf(stderr, "%p:%p:%p:%s\n", (void *)entry.addr, *entry.addr, symaddr, entry.name);
            }
            /* where the slot points and where dlsym says the symbol is */
            describe("bound", *entry.addr);
            describe("dlsym", symaddr);
            fprintf(stderr, "    not a resolver stub: %s\n", why);
            err++;
        }
    }
    fprintf(stderr, "number of entries: %d, exact: %d, resolver stubs: %d, mismatches: %d\n",
            cnt, exact, stubs, err);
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
