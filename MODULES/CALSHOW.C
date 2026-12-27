/* CALSHOW.C -- Call status display select/show variants, lrec current id thunk.
 * 7 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

#include "AUXDEV.H"
#include "AUXSTAGE.H"
#include "CALSHOW.H"
#include "LRCSTATE.H"
#include "UIDISP.H"
#include "UISLOT.H"

/* ---- functions this module calls ---- */
extern void task_signal(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint8_t lrec_current_id_thunk(void);
void call_status_display_select(uint8_t a, uint8_t b);
void call_status_show_40_7(void);
void call_status_show_3_0d(void);
void call_status_show_2_a2_3_0d(void);
void call_credit_ui_select(uint8_t a, uint8_t b);
uint8_t call_active_substate0_test(void);

uint8_t lrec_current_id_thunk(void)
{
    return lrec_cur_id_if_source_is_1();
}

void call_status_display_select(uint8_t a, uint8_t b)
{
    lrec_cur_id_if_source_is_1();
    if (a) {
        if (b)
            ui_primary_slot_set(0x28, 7);
        else
            ui_state_set_ex(0x28, 7);
    } else {
        if (b)
            ui_primary_slot_set(0x12, 0);
        else
            ui_state_set(0x12);
    }
}

void call_status_show_40_7(void)
{
    ui_slots_reset_task13();
    lrec_cur_id_if_source_is_1();
    ui_state_set_ex(0x40, 7);
}

void call_status_show_3_0d(void) { lrec_cur_id_if_source_is_1(); ui_state_set_ex(3, 0x0d); }

void call_status_show_2_a2_3_0d(void) { lrec_cur_id_if_source_is_1(); ui_msg_request(2, 0xfc); ui_state_set_ex(3, 0x0d); }

void call_credit_ui_select(uint8_t a, uint8_t b)
{
    if (call_active_substate0_test())
        lrec_cur_id_if_source_is_1();
    if (a) {
        call_credit_snapshot.l = cardslot_time_ref_get();
        if ((card_type_tbl.rows[card_slot_idx][0x21] & 8) && call_credit_snapshot.l > 0)
            ui_state_set_ex(0x47, 0x11);
        else if (ui_dial_flag0_test())
            call_aux_stage_reset_5();
        else
            ui_state_set_ex(0x16, 0);
        if (b)
            task_signal(TASK_RATE_MSG, 0x10);
    }
}

uint8_t call_active_substate0_test(void)
{
    uint8_t r = 0;
    uint8_t m = 0;
    if (call_state == 0x64 || call_state == 0x0c || call_state == 8)
        m = 1;
    if (m == 1) {
        if (call_period_timer_armed == 0)
            r = 1;
    }
    return r;
}
