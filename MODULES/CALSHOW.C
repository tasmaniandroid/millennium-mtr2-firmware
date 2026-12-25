/* CALSHOW.C -- Call status display select/show variants, lrec current id thunk.
 * Window 33, logical 5E11-60D2; 10 C function(s).
 */
#include "TYPES.H"

#include "TIMERREQ.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "DIALTYPE.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "HW.H"
#include "UI.H"
#include "CFGBIT.H"
#include "CALTEST.H"
#include "HWPORTC3.H"
#include "CALSHOW.H"
#include "RATTARIF.H"
#include "UIDISP.H"
#include "UISLOT.H"
/* prototypes from KIPC.H, LRCSTATE.H, UIEVT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint32_t cardslot_time_ref_get(void);
extern uint8_t lrec_cur_id_if_source_is_1(void);
extern void ui_call_charge_disp_update(uint8_t key);







struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

/* ---- functions this module calls ---- */

extern void lrec_cur_id_if_source_is_1_alt(void);
extern uint8_t slot_find_first_active(void);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void task_signal(uint16_t a, uint16_t b);
extern void ui_idle_status_refresh(uint8_t a);

/* ---- functions defined in this module ---- */
void ui_tariff_rate_load_reset(void);
uint8_t lrec_current_id_thunk(void);
void call_status_display_select(uint8_t a, uint8_t b);
void call_status_show_40_7(void);
void call_status_show_3_0d(void);
void call_status_show_2_a2_3_0d(void);
void call_stat_via_tariff_lkup(uint8_t a, uint8_t b);
uint8_t call_active_substate0_test(void);
uint8_t coin_mode_check_call_flag_ok(void);
void coin_escrow_event_handler(uint8_t ev);

void ui_tariff_rate_load_reset(void)
{
    uint16_t x;
    if (tariff_rate_lookup(&x))
        call_credit_snapshot.l = (uint32_t)x;
    else
        call_credit_snapshot.l = cardslot_time_ref_get();
    ui_task_start_reset();
    portc3_release_signal_task();
    lrec_cur_id_if_source_is_1();
    ui_state_set_ex(0x42, 0x11);
    card_async_task27_notify();
    call_input_wait_flag = 0;
}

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

void call_status_show_3_0d(void) { lrec_cur_id_if_source_is_1_alt(); ui_state_set_ex(3, 0x0d); }

void call_status_show_2_a2_3_0d(void) { lrec_cur_id_if_source_is_1_alt(); ui_msg_request(2, 0xa2); ui_state_set_ex(3, 0x0d); }

void call_stat_via_tariff_lkup(uint8_t a, uint8_t b)
{
    uint16_t tmp;
    if (call_active_substate0_test())
        lrec_cur_id_if_source_is_1();
    if (a) {
        if (tariff_rate_lookup(&tmp))
            call_credit_snapshot.l = tmp;
        else
            call_credit_snapshot.l = cardslot_time_ref_get();
        if ((card_type_tbl.rows[card_slot_idx][0x21] & 8) && call_credit_snapshot.l > 0)
            ui_state_set_ex(0x47, 0x11);
        else
            ui_state_set_ex(0x16, 0);
        if (b)
            task_signal(0x1f, 0x10);
    }
}

uint8_t call_active_substate0_test(void)
{
    uint8_t r = 0;
    uint8_t m = 0;
    if (call_state == 0x0d || call_state == 0x0c || call_state == 8)
        m = 1;
    if (m == 1) {
        if (call_period_timer_armed == 0)
            r = 1;
    }
    return r;
}

uint8_t coin_mode_check_call_flag_ok(void)
{
    uint8_t r;
    if (call_phase == 3 || call_phase == 0x10) {
        if (call_flag_9463_bit0_test() || is_dial_mode_8() || call_mode_flags_bits4_5_any())
            r = 1;
        else
            r = 0;
    } else
        r = 1;
    return r;
}

void coin_escrow_event_handler(uint8_t ev)
{
    config_sel_msg_current = coin_escrow_cfg_bits & 1;
    if (ev & 1) {
        if (!slot_find_first_active() || is_dial_mode_8() || call_flag_9463_bit0_test() ||
            call_mode_flags_bits4_5_any() || !check_a8b2_negative()) {
            if (cfg_aac7_bits12_test())
                task_signal(0x1f, 0x10);
            else
                ui_idle_status_refresh(0);
        }
    }
    if (ev & 2) {
        if (call_flags_a & 0x40) {
            if (call_phase == 0x10) {
                call_display_toggle_flag = 0;
                if (check_a8b2_negative())
                    ui_call_charge_disp_update(0x41);
                else
                    ui_call_charge_disp_update(0x2a);
            } else if (call_phase == 3) {
                ui_state_set_ex(0x2a, 5);
                task_or_byte6(0x13, 1);
            }
        }
    }
}
