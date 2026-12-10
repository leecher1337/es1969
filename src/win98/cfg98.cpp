/* cfg98.cpp - PCI configuration space access for ES1969.sys on Windows 98 SE.
 *
 * The driver reads and writes the Solo-1's configuration space (40h legacy audio control,
 * 50h configuration, 60h distributed DMA base) with IRP_MN_READ_CONFIG/IRP_MN_WRITE_CONFIG
 * sent to its PDO. NTKERN's PDOs for PCI.VXD devices do not carry these out, so DDMA stayed
 * off and playback never started. Here the configuration space is reached directly, with
 * configuration mechanism #1 (ports CF8h/CFCh), on the first ESS Solo-1 found on the bus,
 * whose bus mastering is turned on when it is found.
 */
#include <intrin.h>

typedef unsigned char UCHAR;
typedef unsigned long ULONG;
typedef long NTSTATUS;

static ULONG solo_addr;         /* 80000000h | bus << 16 | dev << 11 | fn << 8, 0 = not found */

static ULONG cfg_rd32(ULONG addr)
{
    __outdword(0xcf8, addr);
    return __indword(0xcfc);
}

static void find_solo(void)
{
    ULONG bus, dev, fn, id, nfn, hdr;

    for (bus = 0; bus < 256; bus++)
        for (dev = 0; dev < 32; dev++) {
            id = cfg_rd32(0x80000000u | bus << 16 | dev << 11);
            if ((id & 0xffff) == 0xffff)
                continue;
            hdr = cfg_rd32(0x80000000u | bus << 16 | dev << 11 | 0x0c);
            nfn = (hdr & 0x00800000u) ? 8 : 1;
            for (fn = 0; fn < nfn; fn++) {
                ULONG a = 0x80000000u | bus << 16 | dev << 11 | fn << 8;
                id = fn ? cfg_rd32(a) : id;
                if (id == 0x1969125du || id == 0x1938125du) {
                    ULONG cmd = cfg_rd32(a | 0x04) & 0xffff;
                    /* Bus master enable: Windows 98 leaves it as the BIOS did, and the Solo-1
                     * masters the bus for both its DMA engines (DDMA and Audio 2). */
                    if (!(cmd & 4)) {
                        __outdword(0xcf8, a | 0x04);
                        __outword(0xcfc, (unsigned short)(cmd | 4));
                    }
                    solo_addr = a;
                    return;
                }
            }
        }
}

NTSTATUS __stdcall AccessConfigSpace98(void *DeviceObject, UCHAR Read, void *Buffer,
                                       ULONG Offset, ULONG Length)
{
    UCHAR *p = (UCHAR *)Buffer;
    ULONG i, flags;

    (void)DeviceObject;
    if (!solo_addr)
        find_solo();
    if (!solo_addr || Offset + Length > 256)
        return 0xC0000001L;     /* STATUS_UNSUCCESSFUL */
    flags = (ULONG)__readeflags();
    _disable();
    for (i = 0; i < Length; i++) {
        ULONG off = Offset + i;
        __outdword(0xcf8, solo_addr | (off & 0xfc));
        if (Read)
            p[i] = __inbyte((unsigned short)(0xcfc + (off & 3)));
        else
            __outbyte((unsigned short)(0xcfc + (off & 3)), p[i]);
    }
    __outdword(0xcf8, 0);
    if (flags & 0x200)
        _enable();
    return 0;
}
