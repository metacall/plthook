/*
 * Parser test for Mach-O images that this process cannot execute.
 *
 * GitHub-hosted macOS runners kill any third-party arm64e process at exec
 * (it needs the -arm64e_preview_abi boot-arg), so testprog cannot be run as
 * arm64e there. Parsing the fixup chains does not need to execute any arm64e
 * code though: plthook_open_real only reads the load commands from the mach
 * header in memory, __LINKEDIT through vmaddr - fileoff + slide, and the
 * chain contents from the file on disk.
 *
 * So this program maps the image itself (each segment at its vmaddr relative
 * to a reserved base, the same layout dyld would give it), runs the real
 * parser on it, and checks the result against the fixups reported by
 * `xcrun dyld_info -fixups`: the symbol and slot address of every bind, and
 * for arm64e signed slots (auth-bind) how dyld signs them: key, diversity and
 * address diversity. plthook_replace signs the replacement from those fields,
 * so they must match what dyld uses.
 *
 * usage: testarm64e <image> <expected> [<from>:<to>]
 *   <expected> has one line per bind, as printed by:
 *     xcrun dyld_info -fixups <image> | awk '$4 ~ /bind/ { print $3, $5, $6, $7, $8 }'
 *   i.e. "<address> <dylib>/<symbol>" for a plain bind and
 *   "<address> <dylib>/<symbol> (div=0x0000 ad=1 key=IA)" for an auth-bind.
 *   <from>:<to> (e.g. 1:9) rewrites the pointer format of every chained-fixup
 *   segment from <from> to <to> in a private copy of the mapping before
 *   parsing. The linker never emits DYLD_CHAINED_PTR_ARM64E_USERLAND (9) for
 *   ordinary images, and its bind layout is the same as DYLD_CHAINED_PTR_ARM64E
 *   (1), so this is how format 9 is covered (synthetically).
 *
 * https://github.com/metacall/plthook/pull/27
 */
#include <mach-o/dyld.h>

/* Let the test supply the slide of the image it maps by hand, instead of
   asking dyld for an image it has never loaded. */
static intptr_t test_slide;
#define _dyld_get_image_vmaddr_slide(idx) ((void)(idx), test_slide)

#include "../plthook_osx.c"

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <mach-o/loader.h>

#define MAX_EXPECTED 256

typedef struct {
    uint64_t address;
    char name[256];
    int found;
    int auth;
    unsigned int key;       /* 0 IA, 1 IB, 2 DA, 3 DB */
    unsigned int diversity;
    unsigned int addr_div;
} expected_bind_t;

static void die(const char *fmt, ...) __attribute__((__format__ (__printf__, 1, 2), __noreturn__));

static void die(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "Error: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    exit(1);
}

static const char *cpu_name(cpu_type_t type, cpu_subtype_t subtype)
{
    if (type == CPU_TYPE_ARM64) {
        return (((uint32_t)subtype & ~(uint32_t)CPU_SUBTYPE_MASK) == (uint32_t)CPU_SUBTYPE_ARM64E) ? "arm64e" : "arm64";
    }
    if (type == CPU_TYPE_X86_64) {
        return "x86_64";
    }
    return "unknown";
}

/* Map a thin 64-bit Mach-O file the way dyld lays it out in memory, read only.
   Returns its mach header; *slide_out gets the slide of the mapping. */
static const struct mach_header_64 *map_image(const char *path, intptr_t *slide_out, int writable)
{
    struct mach_header_64 hdr;
    struct stat st;
    uint8_t *cmds, *reserved;
    const struct load_command *cmd;
    uint64_t min_vmaddr = UINT64_MAX, max_vmaddr = 0, mh_vmaddr = UINT64_MAX;
    uint32_t i;
    int fd = open(path, O_RDONLY);

    if (fd == -1) {
        die("cannot open %s: %s", path, strerror(errno));
    }
    if (fstat(fd, &st) != 0) {
        die("cannot stat %s: %s", path, strerror(errno));
    }
    if (pread(fd, &hdr, sizeof(hdr), 0) != (ssize_t)sizeof(hdr)) {
        die("cannot read the mach header of %s", path);
    }
    if (hdr.magic != MH_MAGIC_64) {
        die("%s is not a thin 64-bit Mach-O file (magic 0x%x)", path, hdr.magic);
    }
    cmds = malloc(hdr.sizeofcmds);
    if (cmds == NULL) {
        die("out of memory");
    }
    if (pread(fd, cmds, hdr.sizeofcmds, sizeof(hdr)) != (ssize_t)hdr.sizeofcmds) {
        die("cannot read the load commands of %s", path);
    }

    /* The address range covered by the segments with file contents.
       __PAGEZERO has no file contents and is left out. */
    cmd = (const struct load_command *)cmds;
    for (i = 0; i < hdr.ncmds; i++) {
        if (cmd->cmd == LC_SEGMENT_64) {
            const struct segment_command_64 *seg = (const struct segment_command_64 *)cmd;
            if (seg->filesize != 0) {
                if (seg->vmaddr < min_vmaddr) {
                    min_vmaddr = seg->vmaddr;
                }
                if (seg->vmaddr + seg->vmsize > max_vmaddr) {
                    max_vmaddr = seg->vmaddr + seg->vmsize;
                }
                if (seg->fileoff == 0) {
                    mh_vmaddr = seg->vmaddr;
                }
            }
        }
        cmd = (const struct load_command *)((const uint8_t *)cmd + cmd->cmdsize);
    }
    if (min_vmaddr == UINT64_MAX || mh_vmaddr == UINT64_MAX) {
        die("no segment maps the mach header of %s", path);
    }

    reserved = mmap(NULL, max_vmaddr - min_vmaddr, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (reserved == MAP_FAILED) {
        die("cannot reserve %llu bytes: %s", (unsigned long long)(max_vmaddr - min_vmaddr), strerror(errno));
    }

    cmd = (const struct load_command *)cmds;
    for (i = 0; i < hdr.ncmds; i++) {
        if (cmd->cmd == LC_SEGMENT_64) {
            const struct segment_command_64 *seg = (const struct segment_command_64 *)cmd;
            if (seg->filesize != 0) {
                void *at = reserved + (seg->vmaddr - min_vmaddr);
                if (seg->fileoff + seg->filesize > (uint64_t)st.st_size) {
                    die("segment %.16s of %s is past the end of the file", seg->segname, path);
                }
                /* MAP_PRIVATE: a writable mapping is copy-on-write, the file is never changed */
                int prot = writable ? (PROT_READ | PROT_WRITE) : PROT_READ;
                if (mmap(at, seg->filesize, prot, MAP_PRIVATE | MAP_FIXED, fd, (off_t)seg->fileoff) == MAP_FAILED) {
                    die("cannot map segment %.16s of %s: %s", seg->segname, path, strerror(errno));
                }
            }
        }
        cmd = (const struct load_command *)((const uint8_t *)cmd + cmd->cmdsize);
    }
    free(cmds);
    close(fd);

    *slide_out = (intptr_t)reserved - (intptr_t)min_vmaddr;
    return (const struct mach_header_64 *)(reserved + (mh_vmaddr - min_vmaddr));
}

/* Rewrite the pointer format of every chained-fixup segment of a writable
   mapping from `from` to `to`. plthook reads the segment starts from memory
   (only the chain contents come from the file), so it sees the new format. */
static void override_pointer_format(const struct mach_header_64 *mh, intptr_t slide, unsigned int from, unsigned int to)
{
    const struct load_command *cmd = (const struct load_command *)(mh + 1);
    const struct segment_command_64 *linkedit = NULL;
    const struct linkedit_data_command *fixups = NULL;
    const struct dyld_chained_fixups_header *header;
    struct dyld_chained_starts_in_image *starts;
    unsigned int changed = 0;
    uint32_t i;

    for (i = 0; i < mh->ncmds; i++) {
        if (cmd->cmd == LC_SEGMENT_64 && strcmp(((const struct segment_command_64 *)cmd)->segname, "__LINKEDIT") == 0) {
            linkedit = (const struct segment_command_64 *)cmd;
        } else if (cmd->cmd == LC_DYLD_CHAINED_FIXUPS) {
            fixups = (const struct linkedit_data_command *)cmd;
        }
        cmd = (const struct load_command *)((const uint8_t *)cmd + cmd->cmdsize);
    }
    if (linkedit == NULL || fixups == NULL) {
        die("no __LINKEDIT segment or LC_DYLD_CHAINED_FIXUPS to override the pointer format");
    }
    header = (const struct dyld_chained_fixups_header *)(uintptr_t)(linkedit->vmaddr + (uint64_t)slide + (fixups->dataoff - linkedit->fileoff));
    starts = (struct dyld_chained_starts_in_image *)(uintptr_t)((uintptr_t)header + header->starts_offset);
    for (i = 0; i < starts->seg_count; i++) {
        struct dyld_chained_starts_in_segment *seg;
        if (starts->seg_info_offset[i] == 0) {
            continue;
        }
        seg = (struct dyld_chained_starts_in_segment *)(uintptr_t)((uintptr_t)starts + starts->seg_info_offset[i]);
        if (seg->pointer_format != from) {
            die("segment %u has pointer_format %u, expected %u", i, (unsigned int)seg->pointer_format, from);
        }
        seg->pointer_format = (uint16_t)to;
        changed++;
    }
    if (changed == 0) {
        die("no chained-fixup segment to override");
    }
}

static size_t read_expected(const char *path, expected_bind_t *expected)
{
    FILE *fp = fopen(path, "r");
    char line[1024];
    size_t num = 0;

    if (fp == NULL) {
        die("cannot open %s: %s", path, strerror(errno));
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char addr[64], target[512], key[3] = "";
        unsigned int diversity = 0, addr_div = 0;
        const char *sym;
        int n = sscanf(line, "%63s %511s (div=%x ad=%u key=%2s", addr, target, &diversity, &addr_div, key);

        if (n < 2) {
            continue;
        }
        /* "libSystem/_strtod" -> "_strtod" */
        sym = strrchr(target, '/');
        sym = sym ? sym + 1 : target;
        if (strcmp(sym, "__tlv_bootstrap") == 0) {
            continue; /* plthook_enum_entry skips it too */
        }
        if (num == MAX_EXPECTED) {
            die("too many binds in %s", path);
        }
        expected[num].address = strtoull(addr, NULL, 16);
        strncpy(expected[num].name, sym, sizeof(expected[num].name) - 1);
        expected[num].found = 0;
        expected[num].auth = (n == 5);
        if (expected[num].auth) {
            static const char *const keys[] = {"IA", "IB", "DA", "DB"};
            unsigned int k;
            for (k = 0; k < 4 && strcmp(keys[k], key) != 0; k++) {
            }
            if (k == 4) {
                die("unknown key '%s' for %s in %s", key, sym, path);
            }
            expected[num].key = k;
            expected[num].diversity = diversity;
            expected[num].addr_div = addr_div;
        }
        num++;
    }
    fclose(fp);
    if (num == 0) {
        die("no binds in %s, check the output of dyld_info -fixups", path);
    }
    return num;
}

int main(int argc, char **argv)
{
    static expected_bind_t expected[MAX_EXPECTED];
    const struct mach_header_64 *mh;
    plthook_t *plthook;
    plthook_entry_t entry;
    unsigned int pos = 0;
    size_t num_expected, num_entries = 0, i;
    int failed = 0;
    unsigned int format_from = 0, format_to = 0;

    /* stdout is a pipe in CI: line-buffer it, so the entry lines stay in
       order with the errors on stderr and are not lost if this crashes */
    setvbuf(stdout, NULL, _IOLBF, 0);

    if (argc != 3 && argc != 4) {
        fprintf(stderr, "usage: %s <image> <expected> [<from>:<to>]\n", argv[0]);
        return 2;
    }
    if (argc == 4 && sscanf(argv[3], "%u:%u", &format_from, &format_to) != 2) {
        fprintf(stderr, "invalid pointer format override '%s', expected <from>:<to>\n", argv[3]);
        return 2;
    }
    num_expected = read_expected(argv[2], expected);
    mh = map_image(argv[1], &test_slide, argc == 4);
    if (argc == 4) {
        override_pointer_format(mh, test_slide, format_from, format_to);
        printf("%s: pointer_format %u read as %u (synthetic)\n", argv[1], format_from, format_to);
    }

    printf("%s: %s, %zu binds expected\n", argv[1], cpu_name(mh->cputype, mh->cpusubtype), num_expected);

    if (plthook_open_real(&plthook, 0, (const struct mach_header *)mh, argv[1]) != 0) {
        die("plthook_open_real(%s): %s", argv[1], plthook_error());
    }

    while (plthook_enum_entry(plthook, &pos, &entry) == 0) {
        /* dyld_info prints addresses relative to the mach header for
           dylibs; accept the unslid vmaddr as well. */
        uint64_t from_mh = (uint64_t)((uintptr_t)entry.addr - (uintptr_t)mh);
        uint64_t vmaddr = (uint64_t)((uintptr_t)entry.addr - (uintptr_t)test_slide);
        const char *status = "UNEXPECTED";

        num_entries++;
        for (i = 0; i < num_expected; i++) {
            expected_bind_t *e = &expected[i];
            if (strcmp(e->name, entry.name) == 0
                && (e->address == from_mh || e->address == vmaddr)) {
                e->found = 1;
                if (!e->auth) {
                    status = entry.auth ? "AUTH MISMATCH (dyld_info: plain bind)" : "ok";
                } else if (!entry.auth) {
                    status = "AUTH MISMATCH (dyld_info: auth-bind)";
                } else if ((unsigned int)entry.key != e->key || (unsigned int)entry.diversity != e->diversity
                           || (entry.addr_div != 0) != (e->addr_div != 0)) {
                    status = "AUTH MISMATCH";
                } else {
                    status = "ok";
                }
            }
        }
        if (entry.auth) {
            printf("  %-24s 0x%08llx key=%u div=0x%04x ad=%d %s\n", entry.name, (unsigned long long)from_mh,
                   (unsigned int)entry.key, (unsigned int)entry.diversity, entry.addr_div != 0, status);
        } else {
            printf("  %-24s 0x%08llx %s\n", entry.name, (unsigned long long)from_mh, status);
        }
        if (strcmp(status, "ok") != 0) {
            failed = 1;
        }
    }
    plthook_close(plthook);

    for (i = 0; i < num_expected; i++) {
        if (!expected[i].found) {
            fprintf(stderr, "Error: %s at 0x%08llx is not enumerated by plthook\n",
                    expected[i].name, (unsigned long long)expected[i].address);
            failed = 1;
        }
    }
    if (num_entries != num_expected) {
        fprintf(stderr, "Error: plthook enumerated %zu binds, dyld_info reports %zu\n", num_entries, num_expected);
        failed = 1;
    }
    if (failed) {
        return 1;
    }
    printf("success\n");
    return 0;
}
