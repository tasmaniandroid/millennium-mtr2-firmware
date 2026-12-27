/* RNGCHK.C -- CDR ring room check and ring flush-allowed check.
 * 7 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "LRCSTATE.H"
#include "RNGCHK.H"

/* ---- functions this module calls ---- */
extern void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t is_dial_mode_8(void);
uint8_t call_mode_flags_test_0c_eq4(void);
uint8_t call_flag_9463_bit0_test(void);
uint8_t call_mode_flags_bits4_5_any(void);
uint8_t check_a8b2_negative(void);
uint8_t cdr_ring_has_room_for_two(void);
uint8_t call_ring_flush_allow_chk(void);

uint8_t is_dial_mode_8(void)
{
    uint8_t r = 0;
    if ((call_route_hdr.call_state_9445 & 0x0f) == 8)
        r = 1;
    return r;
}

uint8_t call_mode_flags_test_0c_eq4(void)
{
    uint8_t r = 0;
    if ((call_state_mode_flags & 0x0c) == 4)
        r = 1;
    return r;
}

uint8_t call_flag_9463_bit0_test(void)
{
    if (call_flags_a & 1) return 1;
    return 0;
}

uint8_t call_mode_flags_bits4_5_any(void)
{
    uint8_t r = 0;
    if ((ui_prompt_mode_flags & 0x10) || (ui_prompt_mode_flags & 0x20))
        r = 1;
    return r;
}

uint8_t check_a8b2_negative(void)
{
    uint8_t r = 0;
    if (ui_prompt_elapsed.sl < (int32_t)prompt_threshold_hi_a8b2)
        r = 1;
    return r;
}

uint8_t cdr_ring_has_room_for_two(void)
{
    uint8_t r = 0;
    if ((int16_t)(cdr_list_ring.f.stored.u + 2) <= (int16_t)cdr_list_ring.f.capacity.u)
        r = 1;
    return r;
}

uint8_t call_ring_flush_allow_chk(void)
{
    uint8_t r = 0;
    if (call_state == 0x64) {                     /* 2.12: the 2.11 state 13 is 0x64 */
        if (!call_flag_9463_bit0_test())
            if (!call_mode_flags_bits4_5_any())
                if (!is_dial_mode_8())
                    r = 1;
    }
    return r;
}
