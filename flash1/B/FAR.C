/* FAR.C -- from src/flash1/dl_b/dl_far.c */
#pragma SEG(CONST,CODE)
/* Z180 port numbers for the in0/out0 intrinsics (they emit the port NAME) */
#asm
BBR	.equ	039h
#endasm
/* dl_far.c -- "Download Appl 0.95" image B, logical 06bd-087b: byte-exact C (SC180 1.60d).
 * Far-block helpers: a block is addressed by (BBR bank, logical pointer); the routine saves BBR, maps the bank,
 * works on the block, restores BBR. A block that lies in the flash window (pointer below dl_ram_lo_bound with a
 * bank below 10, or kind 14) is first staged into RAM by the RAM-resident copy routine (dl_ram_copy_from_bank).
 */
#include <string.h>
#include "DLB.H"

/* returns 0; the argument is not read (frame present in the image) */
unsigned char dl_null_stub(unsigned int unused)
{
    return 0;
}

/* CRC-16 (poly 1021h, table dl_crc16_tab) of len bytes of a far block */
unsigned int dl_crc16_far(unsigned char bank, unsigned char *ptr, unsigned int len, unsigned char kind)
{
    unsigned int i;
    unsigned int crc;
    unsigned char saved_bbr;
    unsigned char *p;

    saved_bbr = in0(BBR);
    if (((unsigned long)ptr < dl_ram_lo_bound && bank < 10) || kind == 14) {
        dl_ram_copy_from_bank(bank, ptr, dl_block_buf, len, kind);
        p = dl_block_buf;
        di();
    } else {
        di();
        p = ptr;
        out0(BBR, bank);
    }
    crc = 0;
    for (i = 0; i < len; i++)
        crc = dl_crc16_tab[(unsigned char)((crc >> 8) ^ p[i])] ^ (crc << 8);
    out0(BBR, saved_bbr);
    ei();
    return crc;
}

/* 1 when len bytes of the far block are all FFh (erased) */
unsigned char dl_far_is_erased(unsigned char bank, unsigned char *ptr, unsigned int len)
{
    unsigned int i;
    unsigned char saved_bbr;
    unsigned char *p;
    unsigned char erased;

    di();
    saved_bbr = in0(BBR);
    out0(BBR, bank);
    erased = 1;
    p = ptr;
    for (i = 0; i < len; i++) {
        if (*p++ != 0xff) {
            erased = 0;
            break;
        }
    }
    out0(BBR, saved_bbr);
    ei();
    return erased;
}

/* copy len bytes of a far block to dst (RAM) */
void dl_far_memcpy(unsigned char bank, unsigned char *src, unsigned int len, unsigned char *dst)
{
    unsigned char saved_bbr;

    di();
    saved_bbr = in0(BBR);
    out0(BBR, bank);
    memcpy(dst, src, len);
    out0(BBR, saved_bbr);
    ei();
}
