/* CNHOOK.C -- Coin hook return.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "ALMLOG.H"
#include "CALACT.H"
#include "CALALLOC.H"
#include "CALDIAL.H"
#include "CALEVENT.H"
#include "CALMODCH.H"
#include "CALSTATE.H"
#include "CALSTEP.H"
#include "CALTYPE.H"
#include "CNHOOK.H"
#include "KIPC.H"
#include "PERTXQ.H"

/* ---- functions this module calls ---- */
extern void call_phase_update_by_event(uint8_t *a, const uint8_t *b, uint8_t n);

/* ---- functions defined in this module ---- */
void coin_hook_return(void);

void coin_hook_return(void)
{
    if ((call_class_a.type & 0x0f) == 0x0b) {
        call_enter_state_3_or_11();                                     /* 3c7c */
        return;
    }
    call_phase_update_by_event(&call_class_a.type, &call_class_a.status, 3);        /* 3bfe(943d, 943b, 3) */
    if ((call_flags_a & 8) && call_alloc_wrapper())      /* 3c22 = bank_27:76d0 */
        return;

    if (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) && call_coin_route_pending != 0) {
        if (!(rec33_table.rows[coin_class_idx][0x1b] & 1))
            return;
        if (!(call_class_a.flags & 1) && step_tab[call_msg_digit_buf.call_route_step_idx].kind == 1) {
            call_step_advance_save();                       /* 5000 */
            call_step_table_run_P2a(0x0210, dial_digit_buf);   /* 503b(0x210, 94ba) */
            return;
        }
        if (call_dial_confirm_check())
            call_dial_confirm_enter();
        else
            call_setup_type_cls_resolve();                                 /* 3c40 */
        return;
    }

    /* 6311 */
    if (call_msg_digit_buf.call_route_step_idx == 1 && !(call_class_a.flags & 1) && dial_class_enable_flag != 0 &&
        !((dial_class_flags_942c & 0x20) && call_rate_not2_or_flag_chk())) {
        call_step_advance_save();
        call_step_table_run_P2a(0x0210, dial_digit_buf);
        return;
    }
    /* 634b */
    if (!(dial_pack_flags_9586 & 8) && call_coin_route_pending == 0 &&
        (call_class_a.type & 0x0f) != 8 && dial_class_variant != 2) {
        call_dial_complete_route();                                     /* 3c46 */
        return;
    }
    /* 636f */
    if (!(dial_pack_flags_9586 & 8) && call_coin_route_pending == 0 &&
        ((call_mode_flags_9464 & 2) || dial_class_variant == 2) && (dial_option_flags_aab6 & 1)) {
        call_setup_compare(0x20);                               /* 3cac -> bank_27:646d */
        periph_txq_put_char(0x2d);
        if (!(call_mode_flags_9464 & 0x10) && !(call_mode_flags_9464 & 2))
            call_save_dial_buf_by_type(1);                                /* 3c3a */
        if (((call_class_a.type & 0x0f) != 8 && (call_mode_flags_9464 & 0x10)) || (call_class_a.type & 0x0f) == 8) {
            call_mode_clear_bit2_revert();
            call_state_step(2);                          /* 3d30 -> bank_27:57c5 */
            dial_valid_flag_9476 = 1;
        } else
            call_enter_state_3_or_11();
        return;
    }
    /* 63c4 */
    call_flags_a |= 2;
    if (!(call_flags_a & 8) && dial_class_variant == 0 && (dial_option_flags_aab6 & 0x20) &&
        (call_class_a.type & 0x0f) != 7 &&
        ((!(dial_pack_flags_9586 & 0x20) && !(ram_u8_9459 & 0x10)) || (call_hold_pending_flag & 2))) {
        call_save_dial_buf_by_type(0);
        call_class_a.type &= 0x0f;
        if (call_cond_line_flg_bit3_set()) call_class_a.type |= 0x40;  /* 3c94 */
        else call_class_a.type |= 0x50;
    }
    /* 6413 */
    if (!call_cfg_flag_by_coinbox() && !(call_flags_a & 8) && dial_class_variant == 0 &&
        (int16_t)cdr_list_ring.f.stored.u < (int16_t)cdr_list_ring.f.capacity.u) {
        if (call_hold_pending_flag & 1)
            return;
        if (call_dial_flags_aab9 & 0x40)
            task_signal(TASK_CALL_UI_EVENTS, 0x0400);
        else
            call_state_step(1);
        return;
    }
    if (call_dial_flags_aab9 & 0x40)
        call_mode_set_bit2_dispatch();                      /* 2.11 coin_apply (79ab) unconditional */
    call_setup_compare(0x40);                                   /* 3cac(0x40) */
}
