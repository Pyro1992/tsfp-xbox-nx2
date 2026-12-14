/*
 * switch2_guest_mem.c -- guest memory at fixed addresses on the Switch 2.
 *
 * The Switch 1 build places each committed guest range at base + VA with a
 * code-memory object (svcCreateCodeMemory + svcControlCodeMemory MapOwner,
 * win32_compat.c, NX_PHYSICAL). Under kaiHEN a homebrew NRO runs with the
 * host game's syscall policy, which has no code-memory or process-memory
 * syscalls: calling them would end the process.
 *
 * kaiHEN's RO service has those syscalls and offers them through ldr:ro:
 * kaihenMapJitImage maps a span of our own heap pages at an address we pick
 * (svcMapProcessCodeMemory) and sets each range's permission, Perm_Rw
 * included (svcSetProcessMemoryPermission) -- what nn::ro does for an NRO's
 * .data. That is the same thing NX_PHYSICAL did: the heap block becomes
 * inaccessible at its own address and lives on at the guest address. No
 * aliasing either, so the RAM mirrors and the tiled view stay off exactly as
 * on Switch 1 (the tiled aperture is folded in software, RECOMP_FOLD_TILED).
 *
 * The destination must be free address space in the ASLR region; the 4 GB
 * guest window win32_compat.c reserves with virtmemFindAslr is that.
 * RO keeps up to 4096 live JIT mappings for all its clients; the layout uses
 * a few dozen.
 *
 * This file includes <switch.h> through kaihen.h, which win32_compat.c
 * cannot (the libnx names collide with the Win32 vocabulary), so it only
 * exports plain C.
 */
#if defined(__SWITCH__) && defined(__SWITCH2__)

#include <switch.h>
#include <kaihen.h>
#include <stdint.h>
#include <stdio.h>

int s2mem_available(void)
{
    static int ok = -1;
    Service ro;

    if (ok < 0) {
        Result rc = kaihenGetRoSession(&ro);
        ok = R_SUCCEEDED(rc);
        fprintf(stderr, "  [NX2] kaiHEN ldr:ro session %s (0x%X)\n",
                ok ? "found: guest memory through RO images" : "missing", rc);
    }
    return ok;
}

uint32_t s2mem_map(uintptr_t dst, void *src, size_t len)
{
    KaihenJitImageRange r = { 0 };

    r.offset = 0;
    r.size = len;
    r.permission = Perm_Rw;
    /* The pages change owner, not contents: clean them so the RW view sees
     * what the heap block held (the caller zeroes it afterwards anyway). */
    armDCacheFlush(src, len);
    return (uint32_t)kaihenMapJitImage((void *)dst, src, len, &r, 1);
}

uint32_t s2mem_unmap(uintptr_t dst, void *src, size_t len)
{
    return (uint32_t)kaihenUnmapJitImage((void *)dst, src, len);
}

#endif
