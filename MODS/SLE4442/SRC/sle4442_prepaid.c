/* sle4442_prepaid.c — prepaid-card adapter: present a reloadable SLE4442 to the firmware's existing
 * prepaid value/debit path (STORED_VALUE.md). The firmware rates a call and then reads the card value
 * and debits units; these adapter entries are the targets the value/debit trampolines redirect to when
 * an SLE4442 is the active card, so the SLE4442 behaves like the original SLE4406 units card — but
 * rewritable, hence reloadable.
 *
 * Balance model: units as a u16 LE at main[4..5]; main[0..3] are card identity (magic/serial). The PSC
 * gates writes, verified once at recognise for the session.
 */
#include "sle4442.h"
#include "sle4442_prepaid.h"

/* Active-card flag in fixed SRAM so the (bank_6f) trampoline stubs can test it without a global/BSS. */
#define SLE_PRESENT (*(uint8_t *)SLE_PRESENT_ADDR)
#define BAL_OFF 4 /* units u16 LE at main[4..5] */

static uint16_t read_balance(void)
{
    uint8_t b[2];
    sle4442_read_main(BAL_OFF, b, 2);
    return (uint16_t)(b[0] | ((uint16_t)b[1] << 8));
}

/* Recognise + authorise an SLE4442 as the active prepaid card: reset/ATR, PSC verify (writes authorised
 * for the session). Sets the active-card flag on success. (The DES authenticity check — op 728, your
 * keys — slots in here before verify_psc once wired.) Returns SLE_OK / SLE_NO_CARD / SLE_PSC_FAIL. */
uint8_t sle4442_prepaid_recognize(const uint8_t psc3[3])
{
    uint8_t atr[4];
    SLE_PRESENT = 0;
    if (sle4442_reset(atr) != SLE_OK)       return SLE_NO_CARD;
    if (sle4442_verify_psc(psc3) != SLE_OK) return SLE_PSC_FAIL;
    SLE_PRESENT = 1;
    return SLE_OK;
}

/* Units available — the value-decode trampoline returns this for an SLE4442 (0 if none active).
 * int32_t to match card_value_decode_times_c24b (the firmware stores rec->value as u32). */
int32_t sle4442_prepaid_value(void)
{
    if (!SLE_PRESENT) return 0;
    return (int32_t)(uint32_t)read_balance();
}

/* Take `units` off the card — the debit trampoline calls this. Returns SLE_OK, SLE_INSUFFICIENT (caller
 * falls back to the stock coin/terminate path), or SLE_NO_CARD. */
uint8_t sle4442_prepaid_debit(uint16_t units)
{
    uint16_t bal;
    if (!SLE_PRESENT) return SLE_NO_CARD;
    bal = read_balance();
    if (bal < units) return SLE_INSUFFICIENT;
    bal = (uint16_t)(bal - units);
    sle4442_update_main(BAL_OFF,     (uint8_t)(bal & 0xFF));
    sle4442_update_main(BAL_OFF + 1, (uint8_t)(bal >> 8));
    return SLE_OK;
}

/* Add `units` to the card (coin top-off / reload). PSC must be verified (recognise). */
uint8_t sle4442_prepaid_credit(uint16_t units)
{
    uint16_t bal;
    if (!SLE_PRESENT) return SLE_NO_CARD;
    bal = (uint16_t)(read_balance() + units);
    sle4442_update_main(BAL_OFF,     (uint8_t)(bal & 0xFF));
    sle4442_update_main(BAL_OFF + 1, (uint8_t)(bal >> 8));
    return SLE_OK;
}
