/* sle4442_selftest.c — cave entry that exercises the SLE4442 driver against an inserted card and
 * writes results to fixed SRAM for the emulator integration test to read. TEST SCAFFOLDING, not
 * production: the real feature drives the driver from the prepaid call path (STORED_VALUE.md).
 *
 * Result block (free SRAM above the stack; the test reads these physical bytes):
 *   0xE000 RESULT  0x00 = all stages passed; 0x8x = failed at stage x
 *   0xE001 STAGE   last stage entered (1..5)
 *   0xE002 B0      main[0] read-back     (expect 0x42)
 *   0xE003 B1      main[1] read-back     (expect 0x99)
 *   0xE004 ATR0    first ATR byte
 *   0xE005 RB      update-main read-back (expect 0x55)
 */
#include "sle4442.h"
#include "sle4442_prepaid.h"

/* the firmware's resident value veneer (0x33E8 -> card_value_decode_times_c24b), repointed by the
 * build at the cave value trampoline; calling it must now return the SLE4442 balance. */
extern int32_t card_value_veneer(const void *ctx);
/* the firmware's resident debit veneer (0x3412 -> card_security_verify_compare_large), repointed by
 * the build at the cave debit trampoline; it debits the SLE4442 by apdu_u32_lo (0xCC7B) units. */
extern void card_debit_veneer(void *ctx, uint32_t units);

#define R_RESULT (*(uint8_t *)0xE000)
#define R_STAGE  (*(uint8_t *)0xE001)
#define R_B0     (*(uint8_t *)0xE002)
#define R_B1     (*(uint8_t *)0xE003)
#define R_ATR0   (*(uint8_t *)0xE004)
#define R_RB     (*(uint8_t *)0xE005)

void sle4442_selftest(void)
{
    uint8_t atr[4], buf[4], rb;
    uint8_t psc[3];
    /* build the PSC in a stack local (immediates) — a `static const` would land in an initialised
     * DATA section the cave has no startup to copy from ROM into RAM. */
    psc[0] = 0x11; psc[1] = 0x22; psc[2] = 0x33;

    R_RESULT = 0xFF; R_STAGE = 0;

    /* Run the whole self-test with interrupts off: this cave is invoked from the config_load hook,
     * not a scheduled task, so an RTOS timer interrupt mid-transaction would preempt it and never
     * return (we saw it derail into the kernel idle loop @ ~0x06E3). The SD mod's sd_init does the
     * same via CRIT_ENTER. No `ei` on exit — cave_tail just spins after this (test ROM). */
    _asm("\tdi");

    R_STAGE = 1;
    if (sle4442_reset(atr) != SLE_OK) { R_RESULT = 0x81; return; }
    R_ATR0 = atr[0];

    R_STAGE = 2;
    sle4442_read_main(0, buf, 4);
    R_B0 = buf[0]; R_B1 = buf[1];

    R_STAGE = 3;
    if (sle4442_verify_psc(psc) != SLE_OK) { R_RESULT = 0x83; return; }

    R_STAGE = 4;
    if (sle4442_update_main(0x10, 0x55) != SLE_OK) { R_RESULT = 0x84; return; }

    R_STAGE = 5;
    sle4442_read_main(0x10, &rb, 1);
    R_RB = rb;
    if (rb != 0x55) { R_RESULT = 0x85; return; }

    /* ---- prepaid adapter: recognise -> value -> debit -> credit (units at main[4..5]) ---- */
    R_STAGE = 6;
    if (sle4442_prepaid_recognize(psc) != SLE_OK) { R_RESULT = 0x86; return; }
    R_STAGE = 7;
    *(uint8_t *)0xE006 = (uint8_t)sle4442_prepaid_value();      /* initial units (expect 100) */
    if (sle4442_prepaid_value() != 100) { R_RESULT = 0x87; return; }
    R_STAGE = 8;
    if (sle4442_prepaid_debit(30) != SLE_OK) { R_RESULT = 0x88; return; }
    *(uint8_t *)0xE007 = (uint8_t)sle4442_prepaid_value();      /* after debit (expect 70) */
    if (sle4442_prepaid_value() != 70) { R_RESULT = 0x89; return; }
    R_STAGE = 9;
    if (sle4442_prepaid_credit(50) != SLE_OK) { R_RESULT = 0x8A; return; }
    *(uint8_t *)0xE009 = (uint8_t)sle4442_prepaid_value();      /* after credit (expect 120) */
    if (sle4442_prepaid_value() != 120) { R_RESULT = 0x8B; return; }

    /* ---- VALUE TRAMPOLINE: the firmware's resident value veneer must now report the SLE4442 balance ---- */
    R_STAGE = 10;
    *(uint8_t *)0xE00A = (uint8_t)card_value_veneer((const void *)0);
    if (card_value_veneer((const void *)0) != 120) { R_RESULT = 0x8C; return; }

    /* ---- DEBIT TRAMPOLINE: the firmware's resident debit veneer must now debit the SLE4442 ---- */
    R_STAGE = 11;
    *(uint8_t *)0xCC7B = 25; *(uint8_t *)0xCC7C = 0;  /* apdu_u32_lo = 25 units to take off */
    card_debit_veneer((void *)0, 0UL);                /* -> SLE4442 debit 25 (120 -> 95) */
    *(uint8_t *)0xE00B = (uint8_t)sle4442_prepaid_value();
    if (sle4442_prepaid_value() != 95) { R_RESULT = 0x8D; return; }

    /* ---- STAGE 12: card-type RECOGNITION setup ----
     * Seed a GPM103 card record (0xE030, 13 bytes) + its 3-byte serial/PAN (0xE040) =
     * "what the mod synthesises from the SLE4442". cave_tail then calls the recognition
     * stub (RG, patcher-injected) which far-calls card_type_match_lookup(card,serial) in
     * bank_33 and stores the accept/reject byte at 0xE00C. Increment 1: prove the call +
     * __bank_call ABI (0xE00C != sentinel 0xEE and no derail). The Card-table entry @ae1f,
     * the DES key @ad3b, and the sub-check fields come in later increments. */
    R_STAGE = 12;
    {
        uint8_t *card = (uint8_t *)0xE030;   /* 13-byte GPM103 record = what the mod synthesises */
        uint8_t *ser  = (uint8_t *)0xE040;   /* 3-byte serial/PAN */
        uint8_t *ent  = (uint8_t *)0xAE1F;   /* Card-table entry 0 */
        uint8_t *key  = (uint8_t *)0xAD3B;   /* DES key slot 0 (0x5D table copy) */
        uint8_t i;
        uint16_t j;
        uint8_t sbuf[4];
        /* PRODUCTION READ SOURCING: read the 3-byte serial/PAN from the real SLE4442 (main[16..18],
         * the issuer-provisioned identity) instead of hard-coding it — this is what the production
         * read-trampoline does (the recognition identity comes from the card, not a seed). The reads
         * are PSC-free; the card was reset+verified in stages 1-11. */
        sle4442_read_main(20, sbuf, 3);
        /* Zero the whole Card table (32 * 0x24) so only our seeded entry 0 can match. */
        for (j = 0; j < 0x480; j++) *(uint8_t *)(0xAE1F + j) = 0;
        /* GPM103 card record */
        for (i = 0; i < 13; i++) card[i] = 0;
        card[1] = 0x00;                                  /* prefix byte (checked vs ae38) */
        card[3] = 0x00;                                  /* card-details: hi nib -> DES svc, lo nib -> nibble tbl */
        card[4] = sbuf[0]; card[5] = sbuf[1]; card[6] = sbuf[2];  /* serial READ FROM THE SLE4442 */
        /* card[7] = DES check byte -> planted by RG; card[8..12] = counter = 0 */
        ser[0] = sbuf[0]; ser[1] = sbuf[1]; ser[2] = sbuf[2];     /* PAN read from the card */
        /* Card-table entry 0 (0x24 bytes) */
        ent[0]=0x90; ent[1]=0x26; ent[2]=0x00;           /* pan_low  = 902600 */
        ent[3]=0x90; ent[4]=0x26; ent[5]=0x00;           /* pan_high = 902600 */
        ent[6]=0x0A;                                     /* standard_id = SMART_CARD */
        ent[7]=0x00;                                     /* control_inf: bit1 clear -> prefix no-match => accept */
        ent[0x0B]=0x00;                                  /* svc_code[0] = 0x00 (hi nib 0 matches card[3]; key idx 0) */
        ent[0x0C]=0x0F; ent[0x0D]=0x0F; ent[0x0E]=0x0F; ent[0x0F]=0x0F; ent[0x10]=0x0F; /* svc_code[1..5] skip */
        for (i = 0x11; i < 0x19; i++) ent[i] = 0x00;     /* nibble table @ae30 (tune after seeing result) */
        ent[0x19]=0x1F; ent[0x1A]=0x1F; ent[0x1B]=0x1F; ent[0x1C]=0x1F; ent[0x1D]=0x1F; /* prefix @ae38: no match */
        /* DES key slot 0 + mark the key schedule not-ready so scard_des_key_setup rebuilds it */
        for (i = 0; i < 8; i++) key[i] = (uint8_t)(i + 1);
        *(uint8_t *)0xC24C = 0x00;
        /* sentinels (RG overwrites): full recog, progress, DES, nibble, prefix */
        *(uint8_t *)0xE00C = 0xEE; *(uint8_t *)0xE00D = 0xDD; *(uint8_t *)0xE00E = 0xEE;
        *(uint8_t *)0xE00F = 0xEE; *(uint8_t *)0xE050 = 0xEE; *(uint8_t *)0xE051 = 0xEE;
        /* RB = the production read-trampoline hook (0x33F4 veneer -> cave): 0xE052 done-marker, 0xE053 accept */
        *(uint8_t *)0xE052 = 0xCC; *(uint8_t *)0xE053 = 0xCC;
    }

    R_RESULT = 0x00; /* all pass */
}
