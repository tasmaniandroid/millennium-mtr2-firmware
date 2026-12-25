/* SLEHOOK.C -- where the SLE4442 mod joins the card session (mods-2.11 feature; built only with MODS=SLE4442).
 *
 * Three hooks, each with a fall-through to the original routine when no SLE4442 answers:
 *   read-region  the prepaid reader's region read (both reader modules) is served from the SLE4442's main
 *                memory, whose first 13 bytes are the card record the native reader would have returned,
 *                so recognition (CRDBCD.C -> CRDTYPE.C) runs unchanged on it
 *   value        the units balance at main[16..17] instead of the five counter stages
 *   debit        the balance is reduced on the card (PSC-gated write) instead of planning stage burns
 * Open on this branch: the session's later counter-stage operations (CRDBITS.C card_counter_op) still run
 * against the slot after a debit; with an SLE4442 they must become no-ops once the emulator trace shows
 * which status the session expects from them.
 */
#ifdef MODS_SLE4442   /* the whole module: without the switch this file compiles to nothing */
#include "TYPES.H"
#include "CARD.H"
#include "CRDBCD.H"
#include "SLE4442.H"
#include "SLEHOOK.H"

/* programmable security code presented before a write; the factory value, to be set per deployment
   (three defines, not a table: the module then owns no data segment) */
#define SLE_PSC_0  0xff
#define SLE_PSC_1  0xff
#define SLE_PSC_2  0xff

uint8_t sle_card_read_region(uint16_t addr, uint8_t count, uint8_t *buf)
{
    if (sle4442_reset(sle_card_atr) != SLE_OK) {
        sle_card_active = 0;
        return 0;                                 /* not an SLE4442: the native read follows */
    }
    sle_card_active = 1;
    if (addr > 255) return 0;
    sle4442_read_main((uint8_t)addr, buf, count);
    return 1;
}

static uint16_t sle_balance_read(void)
{
    uint8_t b[2];
    sle4442_read_main(SLE_BALANCE_ADDR, b, 2);
    return (uint16_t)(b[0] | ((uint16_t)b[1] << 8));
}

int32_t sle_card_value(const uint8_t *ctx)
{
    if (!sle_card_active)
        return card_value_decode_times(ctx);
    return (int32_t)sle_balance_read();
}

void sle_card_debit(const uint8_t *ctx, long units)
{
    uint16_t bal;
    uint8_t psc[3];
    if (!sle_card_active) {
        card_sec_verify_cmp_large(ctx, units);
        return;
    }
    psc[0] = SLE_PSC_0; psc[1] = SLE_PSC_1; psc[2] = SLE_PSC_2;
    if (sle4442_verify_psc(psc) != SLE_OK)
        return;                                   /* writes locked: the balance stands */
    bal = sle_balance_read();
    if (units >= (long)bal) bal = 0;
    else                    bal = (uint16_t)(bal - (uint16_t)units);
    sle4442_update_main(SLE_BALANCE_ADDR,     (uint8_t)(bal & 0xff));
    sle4442_update_main(SLE_BALANCE_ADDR + 1, (uint8_t)(bal >> 8));
}
#endif /* MODS_SLE4442 */
