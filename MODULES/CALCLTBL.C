/* CALCLTBL.C -- Call class table scan/lookup, term checks, timing fetch, state-11 enter, event-code by 9xxx.
 * Window 2d, logical 68F6-6B93; 8 C function(s).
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
#include "CALCLTBL.H"
#include "KIPC.H"
#include "RATTARIF.H"
#include "SWPCTL.H"





/* ---- functions this module calls ---- */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void periph_phase_request_push(uint8_t a);
extern void periph_txq_put_char_alt2(uint8_t code);
extern uint8_t periph_txq_put_char_alt(uint8_t ch);

/* ---- functions defined in this module ---- */
void call_wait_in_substate_23(void);
uint8_t call_timing_fetch(void);
uint8_t term_check_b(void);
uint8_t term_check_a(void);
uint8_t call_class_table_scan(uint16_t code);
uint16_t call_class_table_lookup(uint8_t code);
void call_state_enter_11(void);
void call_evcodes_29_2a_28_arg(uint8_t a);

void call_wait_in_substate_23(void)
{
    if (call_sub_state != 0x23)
        return;
    while (call_msg_pending_w == 0 && !(ui_prompt_mode_flags & 0x0110))
        tariff_table_fsm_step(0x87);
}

uint8_t call_timing_fetch(void)
{
    uint8_t buf[14];
    if ((ui_prompt_mode_flags & 2) || !(call_event_flags & 0x80)) {
        ui_template_value_u32 = 0;
        call_timing_msg_w = 0xffff;
        if (!(ui_prompt_mode_flags & 0x10)) {
            memcpy(buf, call_timing_block, 14);
            tariff_table_fsm_step(7);
            ui_template_value_u32 = call_timing_word_b;
            call_timing_msg_w = call_timing_word_a;
            memcpy(call_timing_block, buf, 14);
        }
        return 1;
    }
    return 0;
}

uint8_t term_check_b(void)
{
    periph_phase_request_push(7);
    return 1;
}

uint8_t term_check_a(void)
{
    swipe_disable();
    return 1;
}

uint8_t call_class_table_scan(uint16_t code)
{
    uint8_t r = 0xff;
    uint8_t i;
    uint16_t x;
    uint16_t w;
    dial_class_flags_942c = 0;
    for (i = 0; i < 0x21; i++) {
        ((uint8_t *)&w)[0] = rec33_table.rows[i][1];
        ((uint8_t *)&w)[1] = rec33_table.rows[i][2];
        x = w;
        if (x == code) {
            r = rec33_table.rows[i][0];
            dial_class_flags_942c = rec33_table.rows[i][0x1c];
            call_mode_arg_942b = i;
            break;
        }
    }
    return r;
}

uint16_t call_class_table_lookup(uint8_t code)
{
    uint16_t result = 0;
    int      i;
    uint16_t w;

    dial_class_flags_942c = 0;
    if (code == 0xff)
        return result;
    for (i = 0; i < 0x21; i++) {
        if (code == rec33_table.rows[i][0]) {
            ((uint8_t *)&w)[0] = rec33_table.rows[i][1];
            ((uint8_t *)&w)[1] = rec33_table.rows[i][2];
            result = w;
            dial_class_flags_942c = rec33_table.rows[i][0x1c];
            call_mode_arg_942b = (uint8_t)i;
            break;
        }
    }
    return result;
}

void call_state_enter_11(void)
{
    call_state = 0x11;
    task_clear_flags_lo4_all(9);
    periph_txq_put_char_alt(0x2d);
    dla_handoff_flags &= 0xfe;
}

void call_evcodes_29_2a_28_arg(uint8_t a)
{
    if (a == 1) {
        if (dla_handoff_status == 4) {
            periph_txq_put_char_alt2(0x29);
            periph_txq_put_char_alt2(0x2a);
            periph_txq_put_char_alt2(0x28);
        }
    } else {
        if (dla_handoff_status == 4) {
            periph_txq_put_char_alt2(0x29);
            periph_txq_put_char_alt2(0x2b);
            periph_txq_put_char_alt2(0x28);
        }
    }
}
