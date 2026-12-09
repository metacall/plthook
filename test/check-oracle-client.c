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

static const char *image_of(void *addr, const char **sname)
{
    Dl_info info;
    if (addr == NULL || !dladdr(addr, &info)) {
        *sname = "?";
        return NULL;
    }
    *sname = info.dli_sname ? info.dli_sname : "?";
    return info.dli_fname;
}

static int check_import_addresses(plthook_t *ph)
{
    unsigned int pos = 0;
    plthook_entry_t entry;
    int cnt = 0;
    int variants = 0;
    int err = 0;

    fprintf(stderr, "Checking import addresses\n");
    while (plthook_enum_entry(ph, &pos, &entry) == 0) {
        cnt++;
        void *symaddr = dlsym(RTLD_DEFAULT, entry.name + 1);
        if ((size_t)*entry.addr != (size_t)symaddr + entry.addend) {
            const char *got_sname, *sym_sname;
            const char *got_image = image_of(*entry.addr, &got_sname);
            const char *sym_image = image_of(symaddr, &sym_sname);
            /* Since macOS 15, some libsystem functions (e.g. strcmp) have
             * CPU-specific variants: dyld binds the import to the variant it
             * selected, while dlsym() returns the default implementation.
             * Both live in the same image, so accept that case. */
            if (entry.addend == 0 && got_image != NULL && sym_image != NULL &&
                strcmp(got_image, sym_image) == 0) {
                fprintf(stderr, "variant: %s bound to %p (%s), dlsym %p (%s), both in %s\n",
                        entry.name, *entry.addr, got_sname, symaddr, sym_sname, got_image);
                variants++;
                continue;
            }
            if (entry.addend) {
                fprintf(stderr, "%p:%p:%p:%s + 0x%x\n", entry.addr, *entry.addr, symaddr, entry.name, entry.addend);
            } else {
                fprintf(stderr, "%p:%p:%p:%s\n", entry.addr, *entry.addr, symaddr, entry.name);
            }
            fprintf(stderr, "  bound: %s in %s\n  dlsym: %s in %s\n",
                    got_sname, got_image ? got_image : "?", sym_sname, sym_image ? sym_image : "?");
            err++;
        }
    }
    fprintf(stderr, "number of entries: %d (function variants: %d, mismatches: %d)\n", cnt, variants, err);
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
