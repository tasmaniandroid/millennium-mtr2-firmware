/* BLOCKS.C -- from src/flash1/dl_b/dl_blocks.c */
#pragma SEG(CONST,CODE)
/* Z180 port numbers for the in0/out0 intrinsics (they emit the port NAME) */
#asm
DCNTL	.equ	032h
DMODE	.equ	031h
DSTAT	.equ	030h
#endasm
/* dl_blocks.c -- FLASH1 image B ("Download Appl 0.95"): one banked object (chip 6357-6c6e): DMA0 copy, the zero block
 * and the block copy routines. */
/* dl_dma.c -- Z180 DMA channel 0 memory-to-memory copy used by the download application (physical 20-bit
 * addresses, 500-byte bursts, forward or backward so that overlapping ranges copy correctly).
 * Ports: 20-22 SAR0, 23-25 DAR0, 26-27 BCR0, 30 DSTAT, 31 DMODE, 32 DCNTL.
 */
#include <STDINT.H>
#include <CPUZ180.H>
#include "DLSESSIO.H"

/* ---------------------------------------------------------------- dl_dma0_stop (634c) */
void dl_dma0_stop(void)
{
    out0(0x30, 0);
}

/* ---------------------------------------------------------------- dl_dma0_start (6351) */
void dl_dma0_start(void)
{
    out0(0x30, 0x64);
}

/* ---------------------------------------------------------------- dl_dma0_copy (6357) */
void dl_dma0_copy(uint32_t dst, uint32_t src, uint32_t len, uint16_t mode)
{
    uint16_t chunk;
    uint8_t backward;

    backward = 0;
    if (len) {
        chunk = 500;
        di();
        out0(0x32, in0(0x32) | 0x44);
        ei();
        if (mode) {
            outp(0x31, 0x0a);
            di();
            out0(0x32, (in0(0x32) & 0xfb) | 0x44);
            ei();
        } else if (dst > src) {
            out0(0x30, in0(0x30) & 0xab);
            outp(0x31, 0x16);
            dst += len - 1;
            src += len - 1;
            backward = 1;
        } else
            outp(0x31, 2);
        while (len) {
            if (chunk > len)
                chunk = (uint16_t)len;
            di();
            out0(0x30, in0(0x30) & 0xab);
            ei();
            outp(0x20, src & 0xff);
            outp(0x21, (src & 0xff00) >> 8);
            outp(0x22, (src & 0xf0000L) >> 16);
            outp(0x23, dst & 0xff);
            outp(0x24, (dst & 0xff00) >> 8);
            outp(0x25, (dst & 0xf0000L) >> 16);
            outp(0x26, chunk & 0xff);
            outp(0x27, (chunk & 0xff00) >> 8);
            di();
            out0(0x30, (in0(0x30) & 0xab) | 0x44);
            ei();
            len -= chunk;
            if (mode)
                dst += chunk;
            else if (backward == 1) {
                dst -= chunk;
                src -= chunk;
            } else {
                dst += chunk;
                src += chunk;
            }
        }
        dl_dma0_stop();
    }
}

/* ---------------------------------------------------------------- dl_dma0_copy_mem (6696) */
void dl_dma0_copy_mem(uint32_t dst, uint32_t src, uint32_t len)
{
    dl_dma0_copy(dst, src, len, 0);
}

#asm
; dlb_zero_66d7.asm -- 256 zero bytes at image-B logical 66d7-67d6, between the DMA module and the
; flash-programming module shared with image A (0x00 fill in the chip, not the 0xff erase value).
_dl_zero_block_66d7::		; 66d7-67d6
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
#endasm

/* dlb_blockcopy.c -- download agent (FLASH1 image B): block moves between the RAM image at physical 0D0000h
 * and other physical memory, through DMA0 (dl_dma0_copy) or, for sources at or above 0D0000h, 4 KB at a time
 * through the reset-window read routine running in RAM (dl_ram_copy_from_bank) and the 4 KB block buffer.
 */
#include "CC89COMP.H"

#define BLOCK_SIZE      0x1000
#define RAM_IMAGE_BASE  0xd0000UL      /* physical base of the RAM image the agent assembles */
#define RAM_IMAGE_PAGE  0x0d           /* its 64 KB page number */

extern uint32_t dl_phys_base;          /* physical base of the agent's logical RAM (far-address arithmetic) */
#pragma SEG(BSS,RAM_E000)                     /* e0da-f0d9: after the session cells of dl_session.c (agent RAM) */
uint8_t dl_block_buf[BLOCK_SIZE];
#pragma SEG(BSS,BSS)
extern void phys_to_bank_window(uint32_t phys, uint16_t *off, uint8_t *sel);
extern void dl_ram_copy_from_bank(uint16_t sel, uint16_t off, uint8_t *buf, uint16_t len, uint16_t page);

uint16_t dl_block_copy_in(uint16_t dst_off, uint32_t src, uint32_t len);
void dl_block_read_4k(uint32_t src);
uint16_t dl_ram_to_image(uint16_t dst_off, uint16_t src_log, uint32_t len);
void dl_image_to_ram(uint16_t src_off, uint16_t dst_log, uint32_t len);
void dl_image_to_far(uint16_t src_off, uint32_t dst, uint32_t len);

/* Copy len bytes from physical src to RAM image offset dst_off.  A source below the image page is one DMA;
 * otherwise each 4 KB block is read through the reset window into the block buffer and DMAed from there. */
uint16_t dl_block_copy_in(uint16_t dst_off, uint32_t src, uint32_t len)
{
    uint16_t off;
    uint8_t sel;
    uint8_t page;

    if (src < 0x10000UL || (uint8_t)(src >> 16) >= RAM_IMAGE_PAGE) {
        if ((src >> 16) == RAM_IMAGE_PAGE) {
            src -= RAM_IMAGE_BASE;
            page = RAM_IMAGE_PAGE;
        } else {
            page = (uint8_t)(src >> 16);
        }
        while (len != 0) {
            phys_to_bank_window(src, &off, &sel);
            if (len > BLOCK_SIZE) {
                dl_ram_copy_from_bank(sel, off, dl_block_buf, BLOCK_SIZE, page);
                dl_dma0_copy(RAM_IMAGE_BASE + dst_off, dl_phys_base + (uint16_t)dl_block_buf, BLOCK_SIZE, 0);
            } else {
                dl_ram_copy_from_bank(sel, off, dl_block_buf, (uint16_t)len, page);
                dl_dma0_copy(RAM_IMAGE_BASE + dst_off, dl_phys_base + (uint16_t)dl_block_buf, len, 0);
            }
            len -= BLOCK_SIZE;
            src += BLOCK_SIZE;
            dst_off += BLOCK_SIZE;
        }
    } else {
        dl_dma0_copy(RAM_IMAGE_BASE + dst_off, src, len, 0);
    }
    return 0;
}

/* One 4 KB block from physical src into the block buffer (window read for sources at or above the image page). */
void dl_block_read_4k(uint32_t src)
{
    uint16_t off;
    uint8_t sel;
    uint8_t page;

    if (src < 0x10000UL || (uint8_t)(src >> 16) >= RAM_IMAGE_PAGE) {
        if ((src >> 16) == RAM_IMAGE_PAGE) {
            src -= RAM_IMAGE_BASE;
            page = RAM_IMAGE_PAGE;
        } else {
            page = (uint8_t)(src >> 16);
        }
        phys_to_bank_window(src, &off, &sel);
        dl_ram_copy_from_bank(sel, off, dl_block_buf, BLOCK_SIZE, page);
    } else {
        dl_dma0_copy(dl_phys_base + (uint16_t)dl_block_buf, src, BLOCK_SIZE, 0);
    }
}

/* Logical RAM (src_log) -> RAM image offset dst_off. */
uint16_t dl_ram_to_image(uint16_t dst_off, uint16_t src_log, uint32_t len)
{
    dl_dma0_copy(RAM_IMAGE_BASE + dst_off, dl_phys_base + src_log, len, 0);
    return 0;
}

/* RAM image offset src_off -> logical RAM (dst_log). */
void dl_image_to_ram(uint16_t src_off, uint16_t dst_log, uint32_t len)
{
    uint32_t dst;

    dst = dl_phys_base;
    dst = dst_log + dst;
    dl_dma0_copy(dst, RAM_IMAGE_BASE + src_off, len, 0);
}

/* RAM image offset src_off -> physical dst. */
void dl_image_to_far(uint16_t src_off, uint32_t dst, uint32_t len)
{
    dl_dma0_copy(dst, RAM_IMAGE_BASE + src_off, len, 0);
}
