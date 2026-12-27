/* CALCHALW.C -- Call charge-allowed state and charge tick.
 * 2 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "APDUFN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

struct sm_rec {                     /* *sm_cba5 */
    uint8_t  reply_task;    /* +0 */
    uint16_t reply_mask;    /* +1 */
    uint8_t  unk_03[3];
    uint8_t  mode;          /* +6 */
    uint8_t  unk_07;
    uint8_t  asci_cfg;      /* +8 */
    struct sm_cfg *prof;    /* +9 */
    uint16_t pause_ticks;   /* +0xb */
    uint8_t  seq_0d[3];     /* +0d  [1],[2] -> 926a/926b */
    uint8_t  tx_10[3];      /* +10  [1],[2] -> 9262/9263 */
};

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALCHALW.H"
#include "CDRREC.H"
#include "DIGPACK.H"
#include "KTIME.H"
#include "NCCSESS.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern uint8_t sum8_buf(uint8_t *p, uint16_t n);
extern uint8_t timer_slot_start(uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, uint32_t *);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t call_state_charge_allowed_check(void);
uint8_t call_charge_tmr_key_fsm(uint8_t key);

uint8_t call_state_charge_allowed_check(void)
{
    uint8_t hi;
    if ((call_class_a.type & 0x0f) == 9 || (call_class_a.type & 0x0f) == 8 || (call_flags_a & 4) || (call_flags_9466 & 0x40)) {
        hi = call_class_a.type & 0xf0;
        if ((call_flags_a & 1) || hi == 0x40 || hi == 0x50 || hi == 0x20 || hi == 0)
            return 1;
        if (ui_prompt_mode_flags & 0x10) return 1;
        return 0;
    }
    return 0;
}

uint8_t call_charge_tmr_key_fsm(uint8_t key)
{
    if (call_state == 0x64 && (call_mode_flags_aabe & 4) && call_state_charge_allowed_check()) {   /* 2.11: 0x0d */
    switch (call_charge_timer_state) {
    case 0:
        if (key == 0x0c) {
            call_charge_timer_state = 1;
            call_charge_tick = tick_get();
        }
        break;
    case 1:
    case 3:
        if (key == 0x5e) {
            call_charge_tick = (tick_elapsed(call_charge_tick) + 5) / 10;
            if (call_charge_tick >= call_charge_tick_limit) {
                cdr_close_record_commit(0);
                call_charge_seq_counter = seq_counter_next_nonzero();
                call_charge_accum_b = call_charge_accum_a = 0;
                cdr_flags_98c8 = cdr_pending_flag_991f = 0;
                memset(dial_digits.raw, 0xee, 10);
                dial_digits.raw[0] = 0xce;
                cdr_call_record_build(0);
                call_charge_timer_state = 2;
            } else {
                if (call_charge_timer_state == 3)
                    call_charge_timer_state = 2;
                else
                    call_charge_timer_state = 0;
            }
        }
        break;
    case 2:
        switch (key) {
        case 10:
            key = 0;
        case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
            key = key << 4;
            nibble_append_bounded(cdr_call_record_buf.f.cdr_record_type_nibble_field, 0x10, &key, 1, 0x0e);
            cdr_call_record_buf.raw[0] = sum8_buf(cdr_call_record_buf.f.cdr_record_header_byte, 0x3a);
            break;
        case 12:
            call_charge_timer_state = 3;
            call_charge_tick = tick_get();
            break;
        }
        break;
    }
    return 1;
    }
    return 0;
}
