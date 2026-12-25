/* sle4442.h — SLE4442 protected-memory smart-card driver (public API + bus bindings).
 *
 * The SLE4442 is a 2-wire SYNCHRONOUS card on the same contacts the firmware's SLE4406 driver
 * already bit-bangs (card/sle4406.c). This is a NEW feature — the SLE4442 was never in the original
 * firmware — so the transport below is written from the public Infineon SLE4442 spec, in the
 * reconstruction's card-driver house style, not carved from any ROM.
 *
 * Status: FIRST ATTEMPT. Transport + PSC flow implemented from spec. One hardware binding to confirm
 * against the firmware's SLE4406 *write* path (bank_6c endpoint handler): how the reader DRIVES the
 * bidirectional I/O line to the card (see CARD_IO_DRIVE_* / card_io_drive below). Everything else
 * reuses the SLE4406 clock/read primitives verbatim.
 */
#ifndef MOD_SLE4442_H
#define MOD_SLE4442_H

#include <stdint.h>

/* ── Bus bindings (shared with the SLE4406 path; from the reconstruction's z180.h) ──────────────
 *   DO/I/O (card data, bidirectional)  port 0xC0 bit1   CARD_DATA / CARD_DO_BIT
 *   SK  (clock)                        port 0xC1 bit3   CARD_CLK  (via card_c1_shadow @ b9f3)
 *   RST (reset)                        port 0xC2 bit3   CARD_RST
 * ─────────────────────────────────────────────────────────────────────────────────────────────── */
#define CARD_DATA     0xC0
#define CARD_DO_BIT   0x02        /* I/O read bit on 0xC0 bit1 (in0)                               */
#define CARD_CLK      0xC1
#define CARD_SK_BIT   0x08        /* clock bit on 0xC1 bit3                                         */
#define CARD_RST      0xC2
#define CARD_RST_BIT  0x08        /* reset bit on 0xC2 bit3  (CONFIRM against card_reset)           */

/* --- I/O DRIVE binding: PINNED (2026-12-03) ---
 * The card I/O line is bidirectional on 0xC0 bit1: the card drives it for its output (read via
 * in0(0xC0) & CARD_DO_BIT), and the reader drives it through the 0xC0 OUTPUT shadow card_c0_shadow
 * @ b9f4. Confirmed from the firmware: it inits the card output `card_c0_shadow = 0x07; out0(0xC0,
 * 0x07)` (bank_06:337) — i.e. the card owns 0xC0 bits 0-2 — and the SLE4406 write/counter-step ops
 * (bank_6c D5/D6) drive the card line through that shadow. To read, leave bit1 high (released) so
 * the card can pull it low for a 0; to send, drive bit1 to the data value. */
#ifndef CARD_IO_DRIVE_PORT
#define CARD_IO_DRIVE_PORT   0xC0
#define CARD_IO_DRIVE_BIT    0x02        /* bit1 — the bidirectional card I/O line (= CARD_DO_BIT) */
#endif

/* ── Status codes ── */
#define SLE_OK          0
#define SLE_NO_CARD     1        /* reset produced no/!valid ATR                                   */
#define SLE_PSC_FAIL    2        /* PSC compare mismatch (writes stay locked)                      */
#define SLE_PROTECTED   3        /* target byte is write-protected                                 */
#define SLE_VERIFY_FAIL 4        /* post-write read-back mismatch                                  */
#define SLE_BAD_PARAM   5
#define SLE_INSUFFICIENT 6       /* prepaid: balance < requested debit (caller falls back to coin) */

/* ── Public API ──────────────────────────────────────────────────────────────────────────────── */

/* Reset the card and capture its 32-bit ATR into atr4[0..3]. Returns SLE_OK / SLE_NO_CARD. */
uint8_t sle4442_reset(uint8_t atr4[4]);

/* Read `len` bytes of MAIN MEMORY starting at `addr` (0..255) into `buf`. No PSC needed. */
uint8_t sle4442_read_main(uint8_t addr, uint8_t *buf, uint16_t len);

/* Read the 4-byte SECURITY MEMORY (byte0 = error counter; the PSC bytes read back as 0xFF). */
uint8_t sle4442_read_security(uint8_t sec4[4]);

/* Present the 3-byte PSC to authorise writes. Returns SLE_OK on match (error counter reset to 0x07),
 * SLE_PSC_FAIL on mismatch. Consumes one error-counter attempt around the compare, per spec. */
uint8_t sle4442_verify_psc(const uint8_t psc3[3]);

/* Write one byte of MAIN MEMORY at `addr` (requires a prior successful sle4442_verify_psc and an
 * unprotected address). Verifies by read-back. Returns SLE_OK / SLE_PROTECTED / SLE_VERIFY_FAIL. */
uint8_t sle4442_update_main(uint8_t addr, uint8_t data);

#endif /* MOD_SLE4442_H */
