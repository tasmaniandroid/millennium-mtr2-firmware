/* sle4442_synth.c — PRODUCTION live-demo helpers for the SLE4442 mod.
 *
 * The firmware cannot natively read an SLE4442 (it bit-bangs the SLE4406 sync protocol). The mod
 * read-hook patches the resident per-byte reader ReadSle4406Byte (0x0d17) to a cave stub that serves
 * bytes from SYNTH_BUF instead. sle4442_build_synth() populates SYNTH_BUF from the real SLE4442 (read
 * via the mod driver) so the firmware's read is honest and consistent (so card_read_verify_region's
 * read-twice-and-compare passes). sle4442_rb_setup() prepares the recognition record from the card's
 * serial; the RB asm stub then mints the DES byte and calls card_type_match_lookup.
 *
 * Fixed RAM (common1, always mapped): 0xE008 SLE_PRESENT, 0xE06C..E serial stash, 0xE06F SYNTH_READY,
 * 0xE070.. SYNTH_BUF (32B). Recognition targets the firmware's own buffers: record @0x956e, serial
 * @0x881e, Card table @0xAE1F, DES keys @0xAD3B.
 */
#include "sle4442.h"

#define SLE_PRESENT (*(uint8_t *)0xE008)
#define SERIAL_ST   ((uint8_t *)0xE06C)
#define SYNTH_READY (*(uint8_t *)0xE06F)
#define SYNTH_BUF   ((uint8_t *)0xE070)

/* Read-hook payload: reset + read the SLE4442 main memory into SYNTH_BUF (what the firmware's read
 * will see), stash the 3-byte serial (main[20..22]) for RB, and flag the card present. Called once
 * (guarded by SYNTH_READY in the asm stub). */
void sle4442_build_synth(void)
{
    uint8_t atr[4];
    uint8_t i;
    for (i = 0; i < 32; i++) SYNTH_BUF[i] = 0;
    if (sle4442_reset(atr) == SLE_OK) {
        sle4442_read_main(0, SYNTH_BUF, 32);
        SERIAL_ST[0] = SYNTH_BUF[20];
        SERIAL_ST[1] = SYNTH_BUF[21];
        SERIAL_ST[2] = SYNTH_BUF[22];
        SLE_PRESENT = 1;
    }
}

/* RB setup: seed a permissive Card-table entry 0 + DES key for the card's serial (the NCC would
 * normally provision this; we guarantee a match for the demo), and build the recognition record
 * @0x956e + the serial buffer @0x881e from the stashed serial. The asm RB stub mints rec[7] (the DES
 * check byte, via the cave scard_des_encrypt veneer) and then calls card_type_match_lookup (0x3A42). */
void sle4442_rb_setup(void)
{
    uint8_t *ent = (uint8_t *)0xAE1F;
    uint8_t *key = (uint8_t *)0xAD3B;
    uint8_t *rec = (uint8_t *)0x956E;
    uint8_t *ser = (uint8_t *)0x881E;
    uint16_t j;
    uint8_t i;
    for (j = 0; j < 0x480; j++) *(uint8_t *)(0xAE1F + j) = 0;
    ent[0] = SERIAL_ST[0]; ent[1] = SERIAL_ST[1]; ent[2] = SERIAL_ST[2];   /* pan_low  */
    ent[3] = SERIAL_ST[0]; ent[4] = SERIAL_ST[1]; ent[5] = SERIAL_ST[2];   /* pan_high */
    ent[6] = 0x0A;                      /* standard_id = SMART_CARD */
    ent[7] = 0x00;                      /* control_inf: bit1 clear -> prefix no-match => accept */
    ent[0x0B] = 0x00;                   /* svc_code[0] = 0 (key idx 0) */
    ent[0x0C] = 0x0F; ent[0x0D] = 0x0F; ent[0x0E] = 0x0F; ent[0x0F] = 0x0F; ent[0x10] = 0x0F;
    for (i = 0x11; i < 0x19; i++) ent[i] = 0x00;          /* nibble table */
    ent[0x19] = 0x1F; ent[0x1A] = 0x1F; ent[0x1B] = 0x1F; ent[0x1C] = 0x1F; ent[0x1D] = 0x1F;
    for (i = 0; i < 8; i++) key[i] = (uint8_t)(i + 1);
    *(uint8_t *)0xC24C = 0x00;
    for (i = 0; i < 13; i++) rec[i] = 0;
    rec[4] = SERIAL_ST[0]; rec[5] = SERIAL_ST[1]; rec[6] = SERIAL_ST[2];
    ser[0] = SERIAL_ST[0]; ser[1] = SERIAL_ST[1]; ser[2] = SERIAL_ST[2];
}
