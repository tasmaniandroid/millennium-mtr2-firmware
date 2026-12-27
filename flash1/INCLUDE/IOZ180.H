/* io_z180.h -- Z180 on-chip I/O register access.
 *
 * The Z180 internal I/O registers (ports 0x00-0x3F: ASCI, PRT timers, DMA, MMU, INT) and several board
 * peripherals are reached by the Z180 **IN0/OUT0** (8-bit port) and **IN (C)/OUT (C)** (16-bit) instructions
 * -- they are NOT memory. Modelling them as `volatile uint8_t` variables (LD A,(nn)) both mis-behaves (it
 * pokes low common-0 RAM instead of the peripheral) and mis-matches the ROM bytes.
 *
 * SC180 ships the intrinsics in <Cpuz180.h>: in0/out0 (IN0/OUT0, 8-bit), inp/outp (IN/OUT (C), 16-bit).
 * `out0(p, in0(p) | bits)` emits `ed38 pp / f6 bb / ed39 pp` -- byte-exact vs the ROM's register RMW.
 * Under gcc (host syntax-check only; make check is -fsyntax-only) we shim them to volatile memory so the
 * source still type-checks. Port numbers come from z180.h (CNTLA0, STAT0, ...).
 */
#ifndef MM_IO_Z180_H
#define MM_IO_Z180_H

#include <STDINT.H>

#ifdef __GNUC__   /* host: approximate the I/O intrinsics as volatile memory (syntax check only) */
#  define in0(p)      (*(volatile uint8_t *)(uintptr_t)(0xff00u | (unsigned)(p)))
#  define out0(p, v)  (*(volatile uint8_t *)(uintptr_t)(0xff00u | (unsigned)(p)) = (uint8_t)(v))
#  define inp(p)      (*(volatile uint8_t *)(uintptr_t)(0xfe00u | (unsigned)(p)))
#  define outp(p, v)  (*(volatile uint8_t *)(uintptr_t)(0xfe00u | (unsigned)(p)) = (uint8_t)(v))
#else
#  include <Cpuz180.h>   /* SC180: real IN0/OUT0 (8-bit) + IN/OUT (C) (16-bit) intrinsics */
#endif

/* Readable read-modify-write helpers (SC180 emits IN0 / <op> / OUT0 -- byte-exact with the ROM). */
#define IO_SET(p, bits)  out0((p), (uint8_t)(in0(p) | (bits)))        /* reg |= bits  */
#define IO_CLR(p, bits)  out0((p), (uint8_t)(in0(p) & (uint8_t)~(bits)))  /* reg &= ~bits */
#define IO_AND(p, mask)  out0((p), (uint8_t)(in0(p) & (mask)))        /* reg &= mask  */

#endif /* MM_IO_Z180_H */
