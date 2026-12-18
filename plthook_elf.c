/* -*- indent-tabs-mode: nil -*-
 *
 * plthook_elf.c -- implementation of plthook for ELF format
 *
 * URL: https://github.com/metacall/plthook
 *
 * ------------------------------------------------------
 *
 * Copyright 2013-2019 Kubo Takehiro <kubo@jiubao.org>
 * Copyright 2024-2027 Vicente Eduardo Ferrer Garcia <vic798@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without modification, are
 * permitted provided that the following conditions are met:
 *
 *    1. Redistributions of source code must retain the above copyright notice, this list of
 *       conditions and the following disclaimer.
 *
 *    2. Redistributions in binary form must reproduce the above copyright notice, this list
 *       of conditions and the following disclaimer in the documentation and/or other materials
 *       provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHORS ''AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
 * FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * The views and conclusions contained in the software and documentation are those of the
 * authors and should not be interpreted as representing official policies, either expressed
 * or implied, of the authors.
 *
 */
#if defined(__sun) && defined(_XOPEN_SOURCE) && !defined(__EXTENSIONS__)
#define __EXTENSIONS__
#endif
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include <stdio.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <sys/mman.h>
#include <errno.h>
#include <dlfcn.h>
#ifdef __sun
#include <sys/auxv.h>
#include <procfs.h>
#define ELF_TARGET_ALL
#endif /* __sun */
#ifdef __FreeBSD__
#include <sys/types.h>
#include <sys/user.h>
#include <libutil.h>
#endif
#ifdef __NetBSD__
#include <sys/types.h>
#include <sys/sysctl.h>
#include <util.h>
#endif
#ifdef __OpenBSD__
#include <sys/types.h>
#include <sys/sysctl.h>
#endif
#ifdef __HAIKU__
#include <OS.h>
#include <image.h>
#endif
#include <elf.h>
#if defined __OpenBSD__ && (defined __aarch64__ || defined __aarch64)
#define R_AARCH64_GLOB_DAT 1025
#define R_AARCH64_JUMP_SLOT 1026
#endif
#include <link.h>
#include "plthook.h"

#if defined __HAIKU__ && !defined RTLD_NOLOAD
#define RTLD_NOLOAD 4
#endif
#if defined __UCLIBC__ && !defined RTLD_NOLOAD
#define RTLD_NOLOAD 0
#endif

#ifndef __GNUC__
#define __attribute__(arg)
#endif

#if defined __FreeBSD__ && defined __i386__ && __ELF_WORD_SIZE == 64
#error 32-bit application on 64-bit OS is not supported.
#endif

#if !defined(R_X86_64_JUMP_SLOT) && defined(R_X86_64_JMP_SLOT)
#define R_X86_64_JUMP_SLOT R_X86_64_JMP_SLOT
#endif
#ifndef R_X86_64_JUMP_SLOT
#define R_X86_64_JUMP_SLOT 7
#endif
#ifndef R_X86_64_GLOB_DAT
#define R_X86_64_GLOB_DAT 6
#endif

#if defined __x86_64__ || defined __x86_64
#define R_JUMP_SLOT   R_X86_64_JUMP_SLOT
#define R_GLOBAL_DATA R_X86_64_GLOB_DAT
#elif defined __i386__ || defined __i386
#define R_JUMP_SLOT   R_386_JMP_SLOT
#define R_GLOBAL_DATA R_386_GLOB_DAT
#define USE_REL
#elif defined __arm__ || defined __arm
#define R_JUMP_SLOT   R_ARM_JUMP_SLOT
#define R_GLOBAL_DATA R_ARM_GLOB_DAT
#define USE_REL
#elif defined __aarch64__ || defined __aarch64 /* ARM64 */
#define R_JUMP_SLOT   R_AARCH64_JUMP_SLOT
#define R_GLOBAL_DATA R_AARCH64_GLOB_DAT
#elif defined __powerpc64__
#define R_JUMP_SLOT   R_PPC64_JMP_SLOT
#define R_GLOBAL_DATA R_PPC64_GLOB_DAT
#elif defined __powerpc__
#define R_JUMP_SLOT   R_PPC_JMP_SLOT
#define R_GLOBAL_DATA R_PPC_GLOB_DAT
#elif defined __riscv
#define R_JUMP_SLOT   R_RISCV_JUMP_SLOT
#if __riscv_xlen == 32
#define R_GLOBAL_DATA R_RISCV_32
#elif __riscv_xlen == 64
#define R_GLOBAL_DATA R_RISCV_64
#else
#error unsupported RISCV implementation
#endif
#elif 0 /* disabled because not tested */ && (defined __s390__)
#define R_JUMP_SLOT   R_390_JMP_SLOT
#define R_GLOBAL_DATA R_390_GLOB_DAT
#elif defined __s390x__
#define R_JUMP_SLOT   R_390_JMP_SLOT
#define R_GLOBAL_DATA R_390_GLOB_DAT
#elif defined __loongarch64
#define R_JUMP_SLOT   R_LARCH_JUMP_SLOT
#define R_GLOBAL_DATA R_LARCH_64
#elif 0 /* disabled because not working, needs to patch the GOT instead of PLT */ && defined __mips__
#define R_JUMP_SLOT   R_MIPS_JUMP_SLOT
#define R_GLOBAL_DATA R_MIPS_GLOB_DAT
#elif 0 /* disabled because not tested */ && (defined __sparc || defined __sparc__)
#define R_JUMP_SLOT   R_SPARC_JMP_SLOT
#define R_GLOBAL_DATA R_SPARC_GLOB_DAT
#elif 0 /* disabled because not tested */ && (defined __sparcv9 || defined __sparc_v9__)
#define R_JUMP_SLOT   R_SPARC_JMP_SLOT
#define R_GLOBAL_DATA R_SPARC_GLOB_DAT
#elif 0 /* disabled because not tested */ && (defined __ia64 || defined __ia64__)
#define R_JUMP_SLOT   R_IA64_IPLTMSB
#else
#error unsupported OS
#endif

#ifdef USE_REL
#define Elf_Plt_Rel   Elf_Rel
#define PLT_DT_REL    DT_REL
#define PLT_DT_RELSZ  DT_RELSZ
#define PLT_DT_RELENT DT_RELENT
#else
#define Elf_Plt_Rel   Elf_Rela
#define PLT_DT_REL    DT_RELA
#define PLT_DT_RELSZ  DT_RELASZ
#define PLT_DT_RELENT DT_RELAENT
#endif

#if defined __LP64__
#ifndef ELF_CLASS
#define ELF_CLASS     ELFCLASS64
#endif
#define SIZE_T_FMT "lu"
#define ELF_WORD_FMT "u"
#if defined __ANDROID__ || defined __OpenBSD__
#define ELF_XWORD_FMT "llu"
#else
#define ELF_XWORD_FMT "lu"
#endif
#define ELF_SXWORD_FMT "ld"
#define Elf_Half Elf64_Half
#define Elf_Xword Elf64_Xword
#define Elf_Sxword Elf64_Sxword
#define Elf_Ehdr Elf64_Ehdr
#define Elf_Phdr Elf64_Phdr
#define Elf_Sym  Elf64_Sym
#define Elf_Dyn  Elf64_Dyn
#define Elf_Rel  Elf64_Rel
#define Elf_Rela Elf64_Rela
#ifndef ELF_R_SYM
#define ELF_R_SYM ELF64_R_SYM
#endif
#ifndef ELF_R_TYPE
#define ELF_R_TYPE ELF64_R_TYPE
#endif
#else /* __LP64__ */
#ifndef ELF_CLASS
#define ELF_CLASS     ELFCLASS32
#endif
#define SIZE_T_FMT "u"
#ifdef __sun
#define ELF_WORD_FMT "lu"
#define ELF_XWORD_FMT "lu"
#define ELF_SXWORD_FMT "ld"
#else
#define ELF_WORD_FMT "u"
#define ELF_XWORD_FMT "u"
#define ELF_SXWORD_FMT "d"
#endif
#define Elf_Half Elf32_Half
#define Elf_Xword Elf32_Word
#define Elf_Sxword Elf32_Sword
#define Elf_Ehdr Elf32_Ehdr
#define Elf_Phdr Elf32_Phdr
#define Elf_Sym  Elf32_Sym
#define Elf_Dyn  Elf32_Dyn
#define Elf_Rel  Elf32_Rel
#define Elf_Rela Elf32_Rela
#ifndef ELF_R_SYM
#define ELF_R_SYM ELF32_R_SYM
#endif
#ifndef ELF_R_TYPE
#define ELF_R_TYPE ELF32_R_TYPE
#endif
#endif /* __LP64__ */

#ifdef __HAIKU__
struct link_map {
    uintptr_t l_addr;
    Elf_Dyn *l_ld;
};
#endif

#ifdef PLTHOOK_DEBUG
#define DEBUG_MSG(...) fprintf(stderr, __VA_ARGS__)
#else
#define DEBUG_MSG(...)
#endif

typedef struct mem_prot {
    size_t start;
    size_t end;
    int prot;
} mem_prot_t;

#define NUM_MEM_PROT 20

struct plthook {
    const Elf_Sym *dynsym;
    const char *dynstr;
    size_t dynstr_size;
    uintptr_t plt_addr_base;
    const Elf_Plt_Rel *rela_plt;
    size_t rela_plt_cnt;
#ifdef R_GLOBAL_DATA
    const Elf_Plt_Rel *rela_dyn;
    size_t rela_dyn_cnt;
#endif
    mem_prot_t mem_prot[NUM_MEM_PROT];
};

static char errmsg[512];
static size_t page_size;
#define ALIGN_ADDR(addr) ((void*)((size_t)(addr) & ~(page_size - 1)))

static int plthook_open_executable(plthook_t **plthook_out);
static int plthook_open_shared_library(plthook_t **plthook_out, const char *filename);

#if defined __NetBSD__ || defined __OpenBSD__
typedef Elf_Xword dyn_tag_t;
#else
typedef Elf_Sxword dyn_tag_t;
#endif
static const Elf_Dyn *find_dyn_by_tag(const Elf_Dyn *dyn, dyn_tag_t tag);

typedef struct mem_prot_iter mem_prot_iter_t;
static int mem_prot_begin(mem_prot_iter_t *iter);
static int mem_prot_next(mem_prot_iter_t *iter, mem_prot_t *mem_prot);
static void mem_prot_end(mem_prot_iter_t *iter);
#if (defined __linux__ && !defined __ANDROID__ && !defined __UCLIBC__) || defined __FreeBSD__ || defined __NetBSD__
/* dl_phdr_info has dlpi_adds and dlpi_subs (glibc, musl, FreeBSD, NetBSD) */
#define PLTHOOK_MEM_PROT_SNAPSHOT
static int mem_prot_snapshot_find(plthook_t *plthook, size_t start, size_t end);
#endif

static int plthook_open_real(plthook_t **plthook_out, struct link_map *lmap);
static int plthook_set_mem_prot(plthook_t *plthook);
static int plthook_get_mem_prot(plthook_t *plthook, void *addr);
#if defined __FreeBSD__ || defined __NetBSD__ || defined __OpenBSD__ || defined __HAIKU__ || defined __sun
static int check_elf_header(const Elf_Ehdr *ehdr);
#endif
static void set_errmsg(const char *fmt, ...) __attribute__((__format__ (__printf__, 1, 2)));

#if defined __ANDROID__ || defined __UCLIBC__ || defined __HAIKU__ || defined __FreeBSD__ || defined __NetBSD__ || defined __OpenBSD__
struct dl_iterate_data {
    char* addr;
    struct link_map lmap;
};
#endif
#if defined __ANDROID__ || defined __UCLIBC__
static int dl_iterate_cb_android(struct dl_phdr_info *info, size_t size, void *cb_data)
{
    struct dl_iterate_data *data = (struct dl_iterate_data*)cb_data;
    Elf_Half idx;

    (void)size;

    for (idx = 0; idx < info->dlpi_phnum; ++idx) {
        const Elf_Phdr *phdr = &info->dlpi_phdr[idx];
        char *base = (char*)info->dlpi_addr + phdr->p_vaddr;

        if (base <= data->addr && data->addr < base + phdr->p_memsz) {
            break;
        }
    }

    if (idx == info->dlpi_phnum) {
        return 0;
    }

    for (idx = 0; idx < info->dlpi_phnum; ++idx) {
        const Elf_Phdr *phdr = &info->dlpi_phdr[idx];

        if (phdr->p_type == PT_DYNAMIC) {
            data->lmap.l_addr = info->dlpi_addr;
            data->lmap.l_ld = (Elf_Dyn*)(info->dlpi_addr + phdr->p_vaddr);
            return 1;
        }
    }

    return 0;
}
#endif

#if defined __HAIKU__
static int fill_link_map_haiku(struct dl_phdr_info *info, struct link_map *lmap)
{
    Elf_Half idx;

    for (idx = 0; idx < info->dlpi_phnum; ++idx) {
        const Elf_Phdr *phdr = &info->dlpi_phdr[idx];
        if (phdr->p_type == PT_DYNAMIC) {
            lmap->l_addr = (uintptr_t)info->dlpi_addr;
            lmap->l_ld = (Elf_Dyn*)((uintptr_t)info->dlpi_addr + phdr->p_vaddr);
            return 1;
        }
    }

    return 0;
}

static int dl_iterate_cb_haiku(struct dl_phdr_info *info, size_t size, void *cb_data)
{
    struct dl_iterate_data *data = (struct dl_iterate_data*)cb_data;
    Elf_Half idx;
    struct link_map lmap;

    (void)size;

    if (!fill_link_map_haiku(info, &lmap))
        return 0;

    for (idx = 0; idx < info->dlpi_phnum; ++idx) {
        const Elf_Phdr *phdr = &info->dlpi_phdr[idx];
        char *base = (char*)(lmap.l_addr + phdr->p_vaddr);
        if (base <= data->addr && data->addr < base + phdr->p_memsz) {
            data->lmap = lmap;
            return 1;
        }
    }

    return 0;
}

struct dl_iterate_handle_data_haiku {
    void *target_handle;
    struct link_map lmap;
};

static int dl_iterate_handle_cb_haiku(struct dl_phdr_info *info, size_t size, void *cb_data)
{
    struct dl_iterate_handle_data_haiku *data = (struct dl_iterate_handle_data_haiku*)cb_data;
    void *test_handle;

    (void)size;

    if (info->dlpi_name == NULL || info->dlpi_name[0] == '\0')
        return 0;

    test_handle = dlopen(info->dlpi_name, RTLD_LAZY | RTLD_NOLOAD);
    if (test_handle == NULL)
        return 0;

    if (test_handle != data->target_handle) {
        dlclose(test_handle);
        return 0;
    }
    dlclose(test_handle);

    return fill_link_map_haiku(info, &data->lmap);
}
#endif

#if defined __FreeBSD__ || defined __NetBSD__ || defined __OpenBSD__
static int dl_iterate_cb_bsd(struct dl_phdr_info *info, size_t size, void *cb_data)
{
    struct dl_iterate_data *data = (struct dl_iterate_data*)cb_data;
    Elf_Half idx = 0;
#if defined __FreeBSD__ && __FreeBSD__ >= 13
    size_t real_base = info->dlpi_addr;
#endif
    Elf_Dyn *dynamic = NULL;

    (void)size;

    for (idx = 0; idx < info->dlpi_phnum; ++idx) {
        const Elf_Phdr *phdr = &info->dlpi_phdr[idx];
        char* base = (char*)info->dlpi_addr + phdr->p_vaddr;

        if (base <= data->addr && data->addr < base + phdr->p_memsz) {
            break;
        }
    }

    if (idx == info->dlpi_phnum) {
        return 0;
    }

    for (idx = 0; idx < info->dlpi_phnum; ++idx) {
        const Elf_Phdr *phdr = &info->dlpi_phdr[idx];

#if defined __FreeBSD__ && __FreeBSD__ >= 13
        if (phdr->p_type == PT_LOAD && phdr->p_offset == 0) {
            real_base = info->dlpi_addr + phdr->p_vaddr;
        }
#endif

        if (phdr->p_type == PT_DYNAMIC) {
            dynamic = (Elf_Dyn*)(info->dlpi_addr + phdr->p_vaddr);
        }
    }

    if (dynamic != NULL) {

#if defined __FreeBSD__ && __FreeBSD__ >= 13
        data->lmap.l_addr = (caddr_t)info->dlpi_addr;
        data->lmap.l_base = (caddr_t)real_base;
#else
        data->lmap.l_addr = (caddr_t)info->dlpi_addr;
#endif

        data->lmap.l_ld = dynamic;
        return 1;
    }

    return 0;
}
#endif

#if (defined __FreeBSD__ && __FreeBSD__ < 13) || defined __NetBSD__ || defined __OpenBSD__
static int dl_iterate_exe_cb_bsd(struct dl_phdr_info *info, size_t size, void *cb_data)
{
    struct dl_iterate_data *data = (struct dl_iterate_data*)cb_data;
    Elf_Half idx;
    size_t real_base = 0;
    Elf_Dyn *dynamic = NULL;

    (void)size;

    for (idx = 0; idx < info->dlpi_phnum; ++idx) {
        const Elf_Phdr *phdr = &info->dlpi_phdr[idx];

        if (phdr->p_type == PT_LOAD && phdr->p_offset == 0) {
            real_base = info->dlpi_addr + phdr->p_vaddr;
        }

        if (phdr->p_type == PT_DYNAMIC) {
            dynamic = (Elf_Dyn*)(info->dlpi_addr + phdr->p_vaddr);
        }
    }

    if (dynamic != NULL) {
        data->lmap.l_addr = (caddr_t)real_base;
        data->lmap.l_ld = dynamic;
        return 1;
    }

    return 0;
}
#endif

#if defined __ANDROID__
/* Callback to find the main executable on Android.
* Uses /proc/self/exe to get the executable path, then matches it
* against dl_iterate_phdr entries. This is the approach used by
* Google Sanitizers (ASan) and is portable across different libc
* implementations (glibc, bionic, musl).
*/
struct dl_iterate_exe_data {
    struct link_map lmap;
    char exe_path[PATH_MAX];
    size_t exe_path_len;
    int found;
};

static int dl_iterate_exe_check(const char *name, struct dl_iterate_exe_data *data)
{
    if (name == NULL || name[0] == '\0') {
        return 1;
    }

    if (strncmp(name, data->exe_path, data->exe_path_len) == 0) {
        return 1;
    }

    return 0;
}

static int dl_iterate_exe_cb(struct dl_phdr_info *info, size_t size, void *cb_data)
{
    struct dl_iterate_exe_data *data = (struct dl_iterate_exe_data*)cb_data;
    Elf_Half idx;

    if (!dl_iterate_exe_check(info->dlpi_name, data)) {
        return 0;
    }

    /* Found the main executable, extract its link_map info */
    for (idx = 0; idx < info->dlpi_phnum; ++idx) {
        const Elf_Phdr *phdr = &info->dlpi_phdr[idx];
        if (phdr->p_type == PT_DYNAMIC) {
            data->lmap.l_addr = info->dlpi_addr;
            data->lmap.l_ld = (Elf_Dyn*)(info->dlpi_addr + phdr->p_vaddr);
            data->found = 1;
            return 1;
        }
    }

    return 0;
}

struct dl_iterate_handle_data {
    void *target_handle;
    void *base_addr;
};

static int dl_iterate_handle_cb(struct dl_phdr_info *info, size_t size, void *data)
{
    struct dl_iterate_handle_data *handle_data = (struct dl_iterate_handle_data *)data;
    void *handle;

    if (info->dlpi_name == NULL || info->dlpi_name[0] == '\0') {
        return 0;
    }

    handle = dlopen(info->dlpi_name, RTLD_NOLOAD);

    if (handle == NULL) {
        return 0;
    }

    if (handle == handle_data->target_handle) {
        handle_data->base_addr = (void *)info->dlpi_addr;
        dlclose(handle);
        return 1;
    }

    dlclose(handle);
    return 0;
}
#endif

int plthook_open(plthook_t **plthook_out, const char *filename)
{
    *plthook_out = NULL;
    if (filename == NULL) {
        return plthook_open_executable(plthook_out);
    } else {
        return plthook_open_shared_library(plthook_out, filename);
    }
}

int plthook_open_by_handle(plthook_t **plthook_out, void *hndl)
{
#if defined __ANDROID__
    struct dl_iterate_handle_data handle_data = {0};

    if (hndl == NULL) {
        set_errmsg("NULL handle");
        return PLTHOOK_FILE_NOT_FOUND;
    }

    handle_data.target_handle = hndl;
    handle_data.base_addr = NULL;

    dl_iterate_phdr(dl_iterate_handle_cb, &handle_data);

    if (handle_data.base_addr == NULL) {
        set_errmsg("Could not find base address for handle.");
        return PLTHOOK_INTERNAL_ERROR;
    }

    return plthook_open_by_address(plthook_out, handle_data.base_addr);
#elif defined __HAIKU__
    struct dl_iterate_handle_data_haiku handle_data = {0};
    void *executable_handle;

    if (hndl == NULL) {
        set_errmsg("NULL handle");
        return PLTHOOK_FILE_NOT_FOUND;
    }

    executable_handle = dlopen(NULL, RTLD_LAZY);
    if (executable_handle != NULL) {
        if (hndl == executable_handle) {
            dlclose(executable_handle);
            return plthook_open_executable(plthook_out);
        }
        dlclose(executable_handle);
    }

    handle_data.target_handle = hndl;
    dl_iterate_phdr(dl_iterate_handle_cb_haiku, &handle_data);
    if (handle_data.lmap.l_ld == NULL) {
        set_errmsg("Could not find library for the specified handle.");
        return PLTHOOK_INTERNAL_ERROR;
    }
    return plthook_open_real(plthook_out, &handle_data.lmap);
#elif defined __UCLIBC__ || defined __OpenBSD__
    static const char *symbols[] = {
        "__INIT_ARRAY__",
        "_end",
        "_start"
    };
    size_t i;

    if (hndl == NULL) {
        set_errmsg("NULL handle");
        return PLTHOOK_FILE_NOT_FOUND;
    }
    for (i = 0; i < sizeof(symbols)/sizeof(symbols[0]); i++) {
        char *addr = dlsym(hndl, symbols[i]);
        if (addr != NULL) {
            return plthook_open_by_address(plthook_out, addr - 1);
        }
    }
    set_errmsg("Could not find an address in the specified handle.");
    return PLTHOOK_INTERNAL_ERROR;
#else
    struct link_map *lmap = NULL;

    if (hndl == NULL) {
        set_errmsg("NULL handle");
        return PLTHOOK_FILE_NOT_FOUND;
    }
    if (dlinfo(hndl, RTLD_DI_LINKMAP, &lmap) != 0) {
        set_errmsg("dlinfo error");
        return PLTHOOK_FILE_NOT_FOUND;
    }
    return plthook_open_real(plthook_out, lmap);
#endif
}

int plthook_open_by_address(plthook_t **plthook_out, void *address)
{
#if defined __ANDROID__ || defined __UCLIBC__
    struct dl_iterate_data data = {0,};
    data.addr = address;

    dl_iterate_phdr(dl_iterate_cb_android, &data);

    if (data.lmap.l_ld == NULL) {
        set_errmsg("Could not find memory region containing address %p", address);
        return PLTHOOK_INTERNAL_ERROR;
    }

    return plthook_open_real(plthook_out, &data.lmap);
#elif defined __HAIKU__
    struct dl_iterate_data data = {0,};
    data.addr = address;
    dl_iterate_phdr(dl_iterate_cb_haiku, &data);
    if (data.lmap.l_ld == NULL) {
        set_errmsg("Could not find memory region containing address %p", address);
        return PLTHOOK_INTERNAL_ERROR;
    }
    return plthook_open_real(plthook_out, &data.lmap);
#elif defined __FreeBSD__ || defined __NetBSD__ || defined __OpenBSD__
    struct dl_iterate_data data = {0,};
    data.addr = address;

    dl_iterate_phdr(dl_iterate_cb_bsd, &data);

    if (data.lmap.l_ld == NULL) {
        set_errmsg("Could not find memory region containing address %p", address);
        return PLTHOOK_INTERNAL_ERROR;
    }

    return plthook_open_real(plthook_out, &data.lmap);
#else
    Dl_info info;
    union {
        struct link_map *lmap;
        void *ptr;
    } addr = { NULL };

    *plthook_out = NULL;

    if (dladdr1(address, &info, (void**)(&addr.ptr), RTLD_DL_LINKMAP) == 0) {
        set_errmsg("dladdr error");
        return PLTHOOK_FILE_NOT_FOUND;
    }

    return plthook_open_real(plthook_out, addr.lmap);
#endif
}

static int plthook_open_executable(plthook_t **plthook_out)
{
#if defined __ANDROID__
    /* On Android, dlsym cannot find symbols like __INIT_ARRAY__, _end, _start
    * in the main executable. Use /proc/self/exe to get the executable path,
    * then find it via dl_iterate_phdr. */
    struct dl_iterate_exe_data data = {0};
    ssize_t len = readlink("/proc/self/exe", data.exe_path, PATH_MAX - 1);
    if (len <= 0) {
        set_errmsg("Could not open executable: %s", strerror(errno));
        return PLTHOOK_INTERNAL_ERROR;
    }
    data.exe_path[len] = '\0';
    data.exe_path_len = (size_t)len;
    dl_iterate_phdr(dl_iterate_exe_cb, &data);
    if (!data.found) {
        set_errmsg("Could not find executable map of %s", data.exe_path);
        return PLTHOOK_INTERNAL_ERROR;
    }
    return plthook_open_real(plthook_out, &data.lmap);
#elif defined __UCLIBC__
    return plthook_open_shared_library(plthook_out, NULL);
#elif defined __linux__
    return plthook_open_real(plthook_out, _r_debug.r_map);
#elif defined __sun
    const char *auxv_file = "/proc/self/auxv";
#define NUM_AUXV_CNT 10
    FILE *fp = fopen(auxv_file, "r");
    auxv_t auxv;
    struct r_debug *r_debug = NULL;

    if (fp == NULL) {
        set_errmsg("Could not open %s: %s", auxv_file,
                   strerror(errno));
        return PLTHOOK_INTERNAL_ERROR;
    }
    while (fread(&auxv, sizeof(auxv_t), 1, fp) == 1) {
        if (auxv.a_type == AT_SUN_LDDATA) {
            r_debug = (struct r_debug *)auxv.a_un.a_ptr;
            break;
        }
    }
    fclose(fp);
    if (r_debug == NULL) {
        set_errmsg("Could not find r_debug");
        return PLTHOOK_INTERNAL_ERROR;
    }
    return plthook_open_real(plthook_out, r_debug->r_map);
#elif defined __HAIKU__
    struct dl_iterate_data data = {0,};
    image_info info;
    int32 cookie = 0;
    int found = 0;

    /* Anchor on the app image's base address rather than an address in
     * plthook's own code, which may live in a shared library. */
    while (get_next_image_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
        if (info.type == B_APP_IMAGE) {
            found = 1;
            break;
        }
    }
    if (!found) {
        set_errmsg("Could not find the application image");
        return PLTHOOK_INTERNAL_ERROR;
    }
    data.addr = (char *)info.text;
    dl_iterate_phdr(dl_iterate_cb_haiku, &data);
    if (data.lmap.l_ld == NULL) {
        set_errmsg("Could not find executable via dl_iterate_phdr");
        return PLTHOOK_INTERNAL_ERROR;
    }
    return plthook_open_real(plthook_out, &data.lmap);
#elif defined __FreeBSD__ || defined __NetBSD__ || defined __OpenBSD__
    return plthook_open_shared_library(plthook_out, NULL);
#endif
}

static int plthook_open_shared_library(plthook_t **plthook_out, const char *filename)
{
    void *hndl = dlopen(filename, RTLD_LAZY | RTLD_NOLOAD);
#if defined __ANDROID__ || defined __UCLIBC__ || defined __OpenBSD__ || defined __HAIKU__
    int rv;
#else
    struct link_map *lmap = NULL;
#endif

    if (hndl == NULL) {
        set_errmsg("dlopen error: %s", dlerror());
        return PLTHOOK_FILE_NOT_FOUND;
    }
#if defined __ANDROID__ || defined __UCLIBC__ || defined __OpenBSD__ || defined __HAIKU__
    rv = plthook_open_by_handle(plthook_out, hndl);
    dlclose(hndl);
    return rv;
#else
    if (dlinfo(hndl, RTLD_DI_LINKMAP, &lmap) != 0) {
        set_errmsg("dlinfo error");
        dlclose(hndl);
        return PLTHOOK_FILE_NOT_FOUND;
    }
    dlclose(hndl);
    return plthook_open_real(plthook_out, lmap);
#endif
}

static const Elf_Dyn *find_dyn_by_tag(const Elf_Dyn *dyn, dyn_tag_t tag)
{
    while (dyn->d_tag != DT_NULL) {
        if (dyn->d_tag == tag) {
            return dyn;
        }
        dyn++;
    }
    return NULL;
}

#ifdef __linux__
struct mem_prot_iter {
    FILE *fp;
};

static int mem_prot_begin(mem_prot_iter_t *iter)
{
    iter->fp = fopen("/proc/self/maps", "r");
    if (iter->fp == NULL) {
        set_errmsg("failed to open /proc/self/maps");
        return -1;
    }
    return 0;
}

static int mem_prot_next(mem_prot_iter_t *iter, mem_prot_t *mem_prot)
{
    char buf[PATH_MAX];
    char perms[5];
    int bol = 1; /* beginnng of line */

    while (fgets(buf, PATH_MAX, iter->fp) != NULL) {
        unsigned long start, end;
        int eol = (strchr(buf, '\n') != NULL); /* end of line */
        if (bol) {
            /* The fgets reads from the beginning of a line. */
            if (!eol) {
                /* The next fgets reads from the middle of the same line. */
                bol = 0;
            }
        } else {
            /* The fgets reads from the middle of a line. */
            if (eol) {
                /* The next fgets reads from the beginning of a line. */
                bol = 1;
            }
            continue;
        }

        if (sscanf(buf, "%lx-%lx %4s", &start, &end, perms) != 3) {
            continue;
        }
        mem_prot->start = start;
        mem_prot->end = end;
        mem_prot->prot = 0;
        if (perms[0] == 'r') {
            mem_prot->prot |= PROT_READ;
        }
        if (perms[1] == 'w') {
            mem_prot->prot |= PROT_WRITE;
        }
        if (perms[2] == 'x') {
            mem_prot->prot |= PROT_EXEC;
        }
        return 0;
    }
    return -1;
}

static void mem_prot_end(mem_prot_iter_t *iter)
{
    if (iter->fp != NULL) {
        fclose(iter->fp);
    }
}
#elif defined __FreeBSD__ || defined __NetBSD__
struct mem_prot_iter {
    struct kinfo_vmentry *kve;
#if defined __NetBSD__
    size_t idx;
    size_t num;
#else
    int idx;
    int num;
#endif
};

static int mem_prot_begin(mem_prot_iter_t *iter)
{
    iter->kve = kinfo_getvmmap(getpid(), &iter->num);
    if (iter->kve == NULL) {
         set_errmsg("failed to call kinfo_getvmmap()\n");
         return -1;
    }
    iter->idx = 0;
    return 0;
}

static int mem_prot_next(mem_prot_iter_t *iter, mem_prot_t *mem_prot)
{
    if (iter->idx >= iter->num) {
        return -1;
    }
    struct kinfo_vmentry *kve = &iter->kve[iter->idx++];
    mem_prot->start = kve->kve_start;
    mem_prot->end = kve->kve_end;
    mem_prot->prot = 0;
    if (kve->kve_protection & KVME_PROT_READ) {
        mem_prot->prot |= PROT_READ;
    }
    if (kve->kve_protection & KVME_PROT_WRITE) {
        mem_prot->prot |= PROT_WRITE;
    }
    if (kve->kve_protection & KVME_PROT_EXEC) {
        mem_prot->prot |= PROT_EXEC;
    }
    return 0;
}

static void mem_prot_end(mem_prot_iter_t *iter)
{
    if (iter->kve != NULL) {
        free(iter->kve);
    }
}

#elif defined __OpenBSD__

/* TODO: OpenBSD support
   * mem_prot iteration via sysctl(KERN_PROC_VMMAP) works correctly.
   * However, OpenBSD 7.3+ introduces mimmutable() which permanently locks
   * GOT pages as read-only. mprotect() returns EPERM even with -z norelro.
   * kbind() is a kernel-only syscall locked to ld.so — not usable from userland.
   * PT_OPENBSD_MUTABLE cannot be retroactively applied to existing GOT pages.
   * No known userland workaround exists for OpenBSD 7.3+.
   */

struct mem_prot_iter {
    int mib[3];
    struct kinfo_vmentry entry;
    unsigned long previous_end;
};

static int mem_prot_begin(mem_prot_iter_t *iter)
{
    iter->mib[0] = CTL_KERN;
    iter->mib[1] = KERN_PROC_VMMAP;
    iter->mib[2] = getpid();
    memset(&iter->entry, 0, sizeof(iter->entry));
    iter->previous_end = 0;
    iter->entry.kve_start = 0;
    return 0;
}

static int mem_prot_next(mem_prot_iter_t *iter, mem_prot_t *mem_prot)
{
    size_t len = sizeof(iter->entry);
    /* fprintf(stderr, "DEBUG sysctl input: kve_start=%lu\n", (unsigned long)iter->entry.kve_start); */
    if (sysctl(iter->mib, 3, &iter->entry, &len, NULL, 0) == -1) {
        set_errmsg("failed to call sysctl(KERN_PROC_VMMAP): %s", strerror(errno));
        return -1;
    }
    /* fprintf(stderr, "DEBUG sysctl output: len=%lu kve_start=%lu kve_end=%lu kve_protection=%lu\n",
            (unsigned long)len,
            (unsigned long)iter->entry.kve_start,
            (unsigned long)iter->entry.kve_end,
            (unsigned long)iter->entry.kve_protection); */
    if (len == 0) {
        return -1;
    }
    if (iter->entry.kve_end == iter->previous_end) {
        return -1;
    }
    mem_prot->start = iter->entry.kve_start;
    mem_prot->end = iter->entry.kve_end;
    mem_prot->prot = 0;
    if (iter->entry.kve_protection & KVE_PROT_READ) {
        mem_prot->prot |= PROT_READ;
    }
    if (iter->entry.kve_protection & KVE_PROT_WRITE) {
        mem_prot->prot |= PROT_WRITE;
    }
    if (iter->entry.kve_protection & KVE_PROT_EXEC) {
        mem_prot->prot |= PROT_EXEC;
    }
    iter->previous_end = iter->entry.kve_end;
    iter->entry.kve_start += 1;
    return 0;
}

static void mem_prot_end(mem_prot_iter_t *iter)
{
    (void)iter;
}

#elif defined __sun
struct mem_prot_iter {
    FILE *fp;
    prmap_t maps[20];
    size_t idx;
    size_t num;
};

static int mem_prot_begin(mem_prot_iter_t *iter)
{
    iter->fp = fopen("/proc/self/map", "r");
    if (iter->fp == NULL) {
        set_errmsg("failed to open /proc/self/map");
        return -1;
    }
    iter->idx = iter->num = 0;
    return 0;
}

static int mem_prot_next(mem_prot_iter_t *iter, mem_prot_t *mem_prot)
{
    prmap_t *map;

    if (iter->idx == iter->num) {
        iter->num = fread(iter->maps, sizeof(iter->maps[0]), sizeof(iter->maps) / sizeof(iter->maps[0]), iter->fp);
        if (iter->num == 0) {
            return -1;
        }
        iter->idx = 0;
    }
    map = &iter->maps[iter->idx++];
    mem_prot->start = map->pr_vaddr;
    mem_prot->end = map->pr_vaddr + map->pr_size;
    mem_prot->prot = 0;
    if (map->pr_mflags & MA_READ) {
        mem_prot->prot |= PROT_READ;
    }
    if (map->pr_mflags & MA_WRITE) {
        mem_prot->prot |= PROT_WRITE;
    }
    if (map->pr_mflags & MA_EXEC) {
        mem_prot->prot |= PROT_EXEC;
    }
    return 0;
}

static void mem_prot_end(mem_prot_iter_t *iter)
{
    if (iter->fp != NULL) {
        fclose(iter->fp);
    }
}
#elif defined __HAIKU__
struct mem_prot_iter {
    ssize_t cookie;
};

static int mem_prot_begin(mem_prot_iter_t *iter)
{
    iter->cookie = 0;
    return 0;
}

static int mem_prot_next(mem_prot_iter_t *iter, mem_prot_t *mem_prot)
{
    area_info info;
    if (get_next_area_info(B_CURRENT_TEAM, &iter->cookie, &info) != B_OK)
        return -1;
    mem_prot->start = (size_t)info.address;
    mem_prot->end = (size_t)info.address + info.size;
    mem_prot->prot = 0;
    if (info.protection & B_READ_AREA)
        mem_prot->prot |= PROT_READ;
    if (info.protection & B_WRITE_AREA)
        mem_prot->prot |= PROT_WRITE;
    if (info.protection & B_EXECUTE_AREA)
        mem_prot->prot |= PROT_EXEC;
    return 0;
}

static void mem_prot_end(mem_prot_iter_t *iter)
{
    (void)iter;
}
#else
#error Unsupported platform
#endif

static int plthook_open_real(plthook_t **plthook_out, struct link_map *lmap)
{
    plthook_t plthook = {0};
    const Elf_Dyn *dyn;
    uintptr_t dyn_addr_base = 0;

    if (page_size == 0) {
        page_size = (size_t)sysconf(_SC_PAGESIZE);
    }

#if defined __linux__
    plthook.plt_addr_base = (uintptr_t)lmap->l_addr;
#if defined __riscv
    /* the loader does not relocate the dynamic section, whose addresses are
       relative to l_addr, which is 0 in an executable that is not PIE (do
       not read the ELF header at l_addr: it is not there in every object,
       e.g. the vDSO of QEMU) */
    dyn_addr_base = (uintptr_t)lmap->l_addr;
#endif
#if defined __ANDROID__ || defined __UCLIBC__
    dyn_addr_base = (uintptr_t)lmap->l_addr;
#endif
#elif defined __FreeBSD__ || defined __NetBSD__ || defined __OpenBSD__ || defined __sun
#if defined __NetBSD__
    struct dl_iterate_data exe_data;
    const Elf_Ehdr *ehdr;
    memset(&exe_data, 0, sizeof(exe_data));
    if (lmap->l_addr == 0) {
        dl_iterate_phdr(dl_iterate_exe_cb_bsd, &exe_data);
        ehdr = (const Elf_Ehdr*)exe_data.lmap.l_addr;
    } else {
        ehdr = (const Elf_Ehdr*)lmap->l_addr;
    }
#elif defined __FreeBSD__
#if __FreeBSD__ < 13
    struct dl_iterate_data exe_data;
    const Elf_Ehdr *ehdr;
    memset(&exe_data, 0, sizeof(exe_data));
    if (lmap->l_addr == 0) {
        dl_iterate_phdr(dl_iterate_exe_cb_bsd, &exe_data);
        ehdr = (const Elf_Ehdr*)exe_data.lmap.l_addr;
    } else {
        ehdr = (const Elf_Ehdr*)lmap->l_addr;
    }
#else
    const Elf_Ehdr *ehdr = (const Elf_Ehdr*)lmap->l_base;
#endif
#elif defined __OpenBSD__
    struct dl_iterate_data exe_data;
    const Elf_Ehdr *ehdr = NULL;
    memset(&exe_data, 0, sizeof(exe_data));
    if (lmap->l_addr == 0) {
        dl_iterate_phdr(dl_iterate_exe_cb_bsd, &exe_data);
        if (exe_data.lmap.l_ld == NULL) {
            set_errmsg("Could not locate main executable via dl_iterate_phdr");
            return PLTHOOK_INTERNAL_ERROR;
        }
        /* On OpenBSD, dlpi_addr is already the base */
        ehdr = (const Elf_Ehdr *)exe_data.lmap.l_addr;
    } else {
        ehdr = (const Elf_Ehdr *)lmap->l_addr;
    }
    if (ehdr == NULL) {
        set_errmsg("Invalid ELF header address");
        return PLTHOOK_INTERNAL_ERROR;
    }
#else
    const Elf_Ehdr *ehdr = (const Elf_Ehdr*)lmap->l_addr;
#endif
    int rv_ = check_elf_header(ehdr);
    if (rv_ != 0) {
        return rv_;
    }
    if (ehdr->e_type == ET_DYN) {
        dyn_addr_base = (uintptr_t)lmap->l_addr;
        plthook.plt_addr_base = (uintptr_t)lmap->l_addr;
    }
#elif defined __HAIKU__
    const Elf_Ehdr *ehdr = (const Elf_Ehdr*)lmap->l_addr;
    int rv_ = check_elf_header(ehdr);
    if (rv_ != 0) {
        return rv_;
    }
    if (ehdr->e_type == ET_DYN) {
        dyn_addr_base = (uintptr_t)lmap->l_addr;
        plthook.plt_addr_base = (uintptr_t)lmap->l_addr;
    }
#else
#error unsupported OS
#endif

    /* Get .dynsym section */
    dyn = find_dyn_by_tag(lmap->l_ld, DT_SYMTAB);
    if (dyn == NULL) {
        set_errmsg("failed to find DT_SYMTAB");
        return PLTHOOK_INTERNAL_ERROR;
    }
    plthook.dynsym = (const Elf_Sym*)(dyn_addr_base + (uintptr_t)dyn->d_un.d_ptr);

    /* Check sizeof(Elf_Sym) */
    dyn = find_dyn_by_tag(lmap->l_ld, DT_SYMENT);
    if (dyn == NULL) {
        set_errmsg("failed to find DT_SYMTAB");
        return PLTHOOK_INTERNAL_ERROR;
    }
    if (dyn->d_un.d_val != sizeof(Elf_Sym)) {
        set_errmsg("DT_SYMENT size %" ELF_XWORD_FMT " != %" SIZE_T_FMT, dyn->d_un.d_val, sizeof(Elf_Sym));
        return PLTHOOK_INTERNAL_ERROR;
    }

    /* Get .dynstr section */
    dyn = find_dyn_by_tag(lmap->l_ld, DT_STRTAB);
    if (dyn == NULL) {
        set_errmsg("failed to find DT_STRTAB");
        return PLTHOOK_INTERNAL_ERROR;
    }
    plthook.dynstr = (const char *)(dyn_addr_base + (uintptr_t)dyn->d_un.d_ptr);

    /* Get .dynstr size */
    dyn = find_dyn_by_tag(lmap->l_ld, DT_STRSZ);
    if (dyn == NULL) {
        set_errmsg("failed to find DT_STRSZ");
        return PLTHOOK_INTERNAL_ERROR;
    }
    plthook.dynstr_size = dyn->d_un.d_val;
    /* Get .rela.plt or .rel.plt section */
    dyn = find_dyn_by_tag(lmap->l_ld, DT_JMPREL);
    if (dyn != NULL) {
        plthook.rela_plt = (const Elf_Plt_Rel *)(dyn_addr_base + (uintptr_t)dyn->d_un.d_ptr);
        dyn = find_dyn_by_tag(lmap->l_ld, DT_PLTRELSZ);
        if (dyn == NULL) {
            set_errmsg("failed to find DT_PLTRELSZ");
            return PLTHOOK_INTERNAL_ERROR;
        }
        plthook.rela_plt_cnt = dyn->d_un.d_val / sizeof(Elf_Plt_Rel);
    }
#ifdef R_GLOBAL_DATA
    /* Get .rela.dyn or .rel.dyn section */
    dyn = find_dyn_by_tag(lmap->l_ld, PLT_DT_REL);
    if (dyn != NULL) {
        size_t total_size, elem_size;

        plthook.rela_dyn = (const Elf_Plt_Rel *)(dyn_addr_base + (uintptr_t)dyn->d_un.d_ptr);
        dyn = find_dyn_by_tag(lmap->l_ld, PLT_DT_RELSZ);
        if (dyn == NULL) {
            set_errmsg("failed to find PLT_DT_RELSZ");
            return PLTHOOK_INTERNAL_ERROR;
        }
        total_size = dyn->d_un.d_val;

        dyn = find_dyn_by_tag(lmap->l_ld, PLT_DT_RELENT);
        if (dyn == NULL) {
            set_errmsg("failed to find PLT_DT_RELENT");
            return PLTHOOK_INTERNAL_ERROR;
        }
        elem_size = dyn->d_un.d_val;
        plthook.rela_dyn_cnt = total_size / elem_size;
    }
#endif

#ifdef R_GLOBAL_DATA
    if (plthook.rela_plt == NULL && plthook.rela_dyn == NULL) {
        set_errmsg("failed to find either of DT_JMPREL and DT_REL");
        return PLTHOOK_INTERNAL_ERROR;
    }
#else
    if (plthook.rela_plt == NULL) {
        set_errmsg("failed to find DT_JMPREL");
        return PLTHOOK_INTERNAL_ERROR;
    }
#endif
    if (plthook_set_mem_prot(&plthook)) {
        return PLTHOOK_INTERNAL_ERROR;
    }

    *plthook_out = malloc(sizeof(plthook_t));
    if (*plthook_out == NULL) {
        set_errmsg("failed to allocate memory: %" SIZE_T_FMT " bytes", sizeof(plthook_t));
        return PLTHOOK_OUT_OF_MEMORY;
    }
    **plthook_out = plthook;
    return 0;
}

static int plthook_set_mem_prot(plthook_t *plthook)
{
    unsigned int pos = 0;
    const char *name;
    void **addr;
    size_t start = (size_t)-1;
    size_t end = 0;
    mem_prot_iter_t iter;
    mem_prot_t mem_prot;
    int idx = 0;

    while (plthook_enum(plthook, &pos, &name, &addr) == 0) {
        if (start > (size_t)addr) {
            start = (size_t)addr;
        }
        if (end < (size_t)addr) {
            end = (size_t)addr;
        }
    }
    end++;

#ifdef PLTHOOK_MEM_PROT_SNAPSHOT
    if (mem_prot_snapshot_find(plthook, start, end) == 0) {
        return 0;
    }
#endif
    if (mem_prot_begin(&iter) != 0) {
        return PLTHOOK_INTERNAL_ERROR;
    }
    while (mem_prot_next(&iter, &mem_prot) == 0 && idx < NUM_MEM_PROT) {
        if (mem_prot.prot != 0 && mem_prot.start < end && start < mem_prot.end) {
            plthook->mem_prot[idx++] = mem_prot;
        }
    }
    mem_prot_end(&iter);
    return 0;
}

#ifdef PLTHOOK_MEM_PROT_SNAPSHOT
/*
 * Reading every memory region of the process on each open makes opening N
 * objects quadratic. Instead, the regions are read once into a snapshot,
 * sorted by address, which each open searches for the regions of its slots.
 *
 * The protection of the slots changes when the loader maps, relocates or
 * unmaps objects, which is what dlpi_adds and dlpi_subs count, so the snapshot
 * is read again when they change, and when it has no region for the slots of
 * an object (e.g. one mapped without dlopen). A change made with mprotect
 * between two opens, without a dlopen or dlclose in between, is not seen.
 *
 * Like the error message, the snapshot is global: opening objects from
 * several threads at the same time is not supported.
 */
typedef struct {
    mem_prot_t *regions;
    size_t num;
    size_t capacity;
    unsigned long long adds;
    unsigned long long subs;
    int valid;
} mem_prot_snapshot_t;

static mem_prot_snapshot_t mem_prot_snapshot;

static int dl_iterate_counters_cb(struct dl_phdr_info *info, size_t size, void *data)
{
    unsigned long long *counters = (unsigned long long *)data;
    if (size < offsetof(struct dl_phdr_info, dlpi_subs) + sizeof(info->dlpi_subs)) {
        return -1; /* the loader does not provide them */
    }
    counters[0] = info->dlpi_adds;
    counters[1] = info->dlpi_subs;
    return 1; /* the counters are the same in every entry */
}

static int mem_prot_compare(const void *a, const void *b)
{
    const mem_prot_t *x = (const mem_prot_t *)a;
    const mem_prot_t *y = (const mem_prot_t *)b;
    return (x->start > y->start) - (x->start < y->start);
}

static int mem_prot_snapshot_read(void)
{
    mem_prot_snapshot_t *snap = &mem_prot_snapshot;
    mem_prot_iter_t iter;
    mem_prot_t mem_prot;
    int sorted = 1;

    snap->valid = 0;
    snap->num = 0;
    if (mem_prot_begin(&iter) != 0) {
        return -1;
    }
    while (mem_prot_next(&iter, &mem_prot) == 0) {
        if (mem_prot.prot == 0) {
            continue;
        }
        if (snap->num == snap->capacity) {
            size_t capacity = snap->capacity ? snap->capacity * 2 : 256;
            mem_prot_t *regions = (mem_prot_t *)realloc(snap->regions, sizeof(mem_prot_t) * capacity);
            if (regions == NULL) {
                mem_prot_end(&iter);
                return -1;
            }
            snap->regions = regions;
            snap->capacity = capacity;
        }
        if (snap->num > 0 && snap->regions[snap->num - 1].start > mem_prot.start) {
            sorted = 0;
        }
        snap->regions[snap->num++] = mem_prot;
    }
    mem_prot_end(&iter);
    if (!sorted) {
        qsort(snap->regions, snap->num, sizeof(mem_prot_t), mem_prot_compare);
    }
    snap->valid = 1;
    return 0;
}

/* Returns 0 when the regions of [start, end) are set from the snapshot, or -1
 * when the snapshot cannot be used and the regions must be read directly. */
static int mem_prot_snapshot_find(plthook_t *plthook, size_t start, size_t end)
{
    mem_prot_snapshot_t *snap = &mem_prot_snapshot;
    unsigned long long counters[2];
    int read = 0;

    if (dl_iterate_phdr(dl_iterate_counters_cb, counters) != 1) {
        return -1;
    }
    if (!snap->valid || snap->adds != counters[0] || snap->subs != counters[1]) {
        if (mem_prot_snapshot_read() != 0) {
            return -1;
        }
        snap->adds = counters[0];
        snap->subs = counters[1];
        read = 1;
    }
    for (;;) {
        size_t lo = 0;
        size_t hi = snap->num;
        size_t i;
        int idx = 0;

        /* the first region that ends after start */
        while (lo < hi) {
            size_t mid = lo + (hi - lo) / 2;
            if (snap->regions[mid].end <= start) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        for (i = lo; i < snap->num && snap->regions[i].start < end && idx < NUM_MEM_PROT; i++) {
            plthook->mem_prot[idx++] = snap->regions[i];
        }
        if (idx > 0 || read) {
            return 0;
        }
        /* no region for the slots: the snapshot is older than the object */
        if (mem_prot_snapshot_read() != 0) {
            return -1;
        }
        read = 1;
    }
}
#endif

static int plthook_get_mem_prot(plthook_t *plthook, void *addr)
{
    mem_prot_t *ptr = plthook->mem_prot;
    mem_prot_t *end = ptr + NUM_MEM_PROT;

    while (ptr < end && ptr->prot != 0) {
        if (ptr->start <= (size_t)addr && (size_t)addr < ptr->end) {
            return ptr->prot;
        }
        ++ptr;
    }
    return 0;
}

#if defined __FreeBSD__ || defined __NetBSD__ || defined __OpenBSD__ || defined __HAIKU__ || defined __sun
static int check_elf_header(const Elf_Ehdr *ehdr)
{
    static const unsigned short s = 1;
    /* Check endianness at runtime. */
    unsigned char elfdata = (*(const char*)&s) ? ELFDATA2LSB : ELFDATA2MSB;

    if (ehdr == NULL) {
        set_errmsg("invalid elf header address: NULL");
        return PLTHOOK_INTERNAL_ERROR;
    }

    if (memcmp(ehdr->e_ident, ELFMAG, SELFMAG) != 0) {
        set_errmsg("invalid file signature: 0x%02x,0x%02x,0x%02x,0x%02x",
                   ehdr->e_ident[0], ehdr->e_ident[1], ehdr->e_ident[2], ehdr->e_ident[3]);
        return PLTHOOK_INVALID_FILE_FORMAT;
    }
    if (ehdr->e_ident[EI_CLASS] != ELF_CLASS) {
        set_errmsg("invalid elf class: 0x%02x", ehdr->e_ident[EI_CLASS]);
        return PLTHOOK_INVALID_FILE_FORMAT;
    }
    if (ehdr->e_ident[EI_DATA] != elfdata) {
        set_errmsg("invalid elf data: 0x%02x", ehdr->e_ident[EI_DATA]);
        return PLTHOOK_INVALID_FILE_FORMAT;
    }
    if (ehdr->e_ident[EI_VERSION] != EV_CURRENT) {
        set_errmsg("invalid elf version: 0x%02x", ehdr->e_ident[EI_VERSION]);
        return PLTHOOK_INVALID_FILE_FORMAT;
    }
    if (ehdr->e_type != ET_EXEC && ehdr->e_type != ET_DYN) {
        set_errmsg("invalid file type: 0x%04x", ehdr->e_type);
        return PLTHOOK_INVALID_FILE_FORMAT;
    }
    if (ehdr->e_version != EV_CURRENT) {
        set_errmsg("invalid object file version: %" ELF_WORD_FMT, ehdr->e_version);
        return PLTHOOK_INVALID_FILE_FORMAT;
    }
    if (ehdr->e_ehsize != sizeof(Elf_Ehdr)) {
        set_errmsg("invalid elf header size: %u", ehdr->e_ehsize);
        return PLTHOOK_INVALID_FILE_FORMAT;
    }
    if (ehdr->e_phentsize != sizeof(Elf_Phdr)) {
        set_errmsg("invalid program header table entry size: %u", ehdr->e_phentsize);
        return PLTHOOK_INVALID_FILE_FORMAT;
    }
    return 0;
}
#endif

static int check_rel(const plthook_t *plthook, const Elf_Plt_Rel *plt, Elf_Xword r_type, const char **name_out, void ***addr_out)
{
    if (ELF_R_TYPE(plt->r_info) == r_type) {
        size_t idx = ELF_R_SYM(plt->r_info);
        idx = plthook->dynsym[idx].st_name;
        if (idx + 1 > plthook->dynstr_size) {
            set_errmsg("too big section header string table index: %" SIZE_T_FMT, idx);
            return PLTHOOK_INVALID_FILE_FORMAT;
        }
        *name_out = plthook->dynstr + idx;
        *addr_out = (void**)(plthook->plt_addr_base + (uintptr_t)plt->r_offset);
        DEBUG_MSG("%s (%p)\n", *name_out, (void *)(*addr_out));
        return 0;
    }
    return -1;
}

int plthook_enum(plthook_t *plthook, unsigned int *pos, const char **name_out, void ***addr_out)
{
    return plthook_enum_with_prot(plthook, pos, name_out, addr_out, NULL);
}

int plthook_enum_with_prot(plthook_t *plthook, unsigned int *pos, const char **name_out, void ***addr_out, int *prot)
{
    while (*pos < plthook->rela_plt_cnt) {
        const Elf_Plt_Rel *plt = plthook->rela_plt + *pos;
        int rv = check_rel(plthook, plt, R_JUMP_SLOT, name_out, addr_out);
        (*pos)++;
        if (rv >= 0) {
            if (rv == 0 && prot != NULL) {
                *prot = plthook_get_mem_prot(plthook, *addr_out);
            }
            return rv;
        }
    }
#ifdef R_GLOBAL_DATA
    while (*pos < plthook->rela_plt_cnt + plthook->rela_dyn_cnt) {
        const Elf_Plt_Rel *plt = plthook->rela_dyn + (*pos - plthook->rela_plt_cnt);
        int rv = check_rel(plthook, plt, R_GLOBAL_DATA, name_out, addr_out);
        (*pos)++;
        if (rv >= 0) {
            if (rv == 0 && prot != NULL) {
                *prot = plthook_get_mem_prot(plthook, *addr_out);
            }
            return rv;
        }
    }
#endif
    *name_out = NULL;
    *addr_out = NULL;
    return EOF;
}

int plthook_replace(plthook_t *plthook, const char *funcname, void *funcaddr, void **oldfunc)
{
    size_t funcnamelen = strlen(funcname);
    unsigned int pos = 0;
    const char *name;
    void **addr;
    int rv;

    if (plthook == NULL) {
        set_errmsg("invalid argument: The first argument is null.");
        return PLTHOOK_INVALID_ARGUMENT;
    }
    while ((rv = plthook_enum(plthook, &pos, &name, &addr)) == 0) {
        if (strncmp(name, funcname, funcnamelen) == 0) {
            if (name[funcnamelen] == '\0' || name[funcnamelen] == '@') {
                int prot = plthook_get_mem_prot(plthook, addr);
                if (prot == 0) {
                    set_errmsg("Could not get the process memory permission at %p",
                             ALIGN_ADDR(addr));
                    return PLTHOOK_INTERNAL_ERROR;
                }
                if (!(prot & PROT_WRITE)) {
                    if (mprotect(ALIGN_ADDR(addr), page_size, PROT_READ | PROT_WRITE) != 0) {
                        set_errmsg("Could not change the process memory permission at %p: %s",
                                   ALIGN_ADDR(addr), strerror(errno));
                        return PLTHOOK_INTERNAL_ERROR;
                    }
                }
                if (oldfunc) {
                    void *prev = dlsym(RTLD_DEFAULT, funcname);
                    *oldfunc = (prev != NULL) ? prev : *addr;
                }
                *addr = funcaddr;
                if (!(prot & PROT_WRITE)) {
                    mprotect(ALIGN_ADDR(addr), page_size, prot);
                }
                return 0;
            }
        }
    }
    if (rv == EOF) {
        set_errmsg("no such function: %s", funcname);
        rv = PLTHOOK_FUNCTION_NOT_FOUND;
    }
    return rv;
}

void plthook_close(plthook_t *plthook)
{
    if (plthook != NULL) {
        free(plthook);
    }
}

const char *plthook_error(void)
{
    return errmsg;
}

static void set_errmsg(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(errmsg, sizeof(errmsg) - 1, fmt, ap);
    va_end(ap);
}
