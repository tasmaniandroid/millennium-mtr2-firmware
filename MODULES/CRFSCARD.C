/* CRFSCARD.C -- Craft smartcard check: state, poll step, result and failure reporting; craft smartcard result signal. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 0f, logical 74A8-77D4; 8 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void event_log_post_alt2();
extern void craft_op_cleanup_task_11();
extern void craft_op_task11_flag_set();
extern uint16_t card_power_probe_clear_c2();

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
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CRAFT.H"
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "CRDATR.H"
#include "CRFCHK.H"
#include "CRFCMD.H"
#include "CRFMENU.H"
#include "CRFSCARD.H"






struct rs_rec {
    uint8_t flags;
    uint16_t m1;
    uint16_t m3;
    uint16_t m5;
    uint16_t m7;
    uint16_t m9;
    uint8_t (*fn)(void);
};



#include <STRING.H>

/* ---- functions this module calls ---- */

extern void context_push();
extern void event_log_post_alt(uint16_t a, uint16_t b, uint16_t c, uint16_t d);
extern void task_or_byte6();
extern void task_signal_grp(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void craft_smartcard_result_sig(uint16_t code);
uint8_t craft_op_728_check_smartcard(uint8_t op, uint8_t arg, uint8_t *out);
uint8_t craft_smartcard_start_check(void);
uint8_t craft_smartcard_state_log(void);
uint8_t craft_smartcard_state_validate(uint8_t arg);
uint8_t craft_smartcard_poll_step(uint8_t flags);
void craft_smartcard_fail_report(uint16_t code);
void craft_smartcard_result_sig_b(uint16_t code);

void craft_smartcard_result_sig(uint16_t code)
{
    uint16_t v;

    switch (code) {             /* ROM: load code, jr to dispatch-at-end = SC180 switch codegen */
    case CRAFT_SC_RES_PASS:
        v = 0x0100;
        break;
    default:
        event_log_post_alt2(0x13, 2, 0, 0);
        /* FALL THROUGH: FAIL skips the log and shares the v=0x200 store (ROM 74d8) */
    case CRAFT_SC_RES_FAIL:
        v = 0x0200;
        break;
    }
    task_signal_grp(CRAFT_TASK_ID, v);
}

uint8_t craft_op_728_check_smartcard(uint8_t op, uint8_t arg, uint8_t *out)
{
    uint8_t r;
    switch (op) {
    case 0: r = craft_smartcard_start_check(); break;
    case 2: r = craft_smartcard_state_log(); break;
    case 1: r = craft_smartcard_state_validate(arg); *out = 1; break;
    case 3: r = craft_smartcard_poll_step(arg); break;
    default: event_log_post_alt2(0x13, 3, 0, 0); r = 1; break;
    }
    return r;
}

uint8_t craft_smartcard_start_check(void)
{
    uint8_t ret = 0;
    craft_op_task11_flag_set(0x13e, 1, 0);
    ncc_dla_state_flags.b.craft_call_mode_flags |= 4;
    task_or_byte6(0x11, 0x40);
    context_push(0x16, 0x80, 0);
    craft_op_answer_flags.b.craft_op_status_flags |= 1;
    return ret;
}

uint8_t craft_smartcard_state_log(void)
{
    uint8_t ret = 0;
    switch (craft_op_step) {
    case 1: craft_op_task11_flag_set(0x13f, 2, 0); break;
    case 2: craft_op_task11_flag_set(0x13e, 1, 0); break;
    case 3:
    case 4: break;
    }
    return ret;
}

uint8_t craft_smartcard_state_validate(uint8_t arg)
{
    uint8_t ret = 0;
    switch (craft_op_step) {
    default: event_log_post_alt2(0x13, 1, 0, 0); break;
    case 4: if (arg == 0x36) ret = 1; break;
    case 1:
    case 2:
    case 3: break;
    }
    return ret;
}

uint8_t craft_smartcard_poll_step(uint8_t flags)
{
    uint16_t r;
    if ((flags & 0x40) && swipe_rx_status_code == 2 && (craft_op_step == 1 || craft_op_step == 2)) {
        r = card_power_probe_clear_c2();
        if (r == 0xa100) {
            call_state_post(0x115);
            craft_op_step = 3;
        } else {
            craft_smartcard_fail_report(r);
            craft_op_step = 4;
        }
    } else if (craft_op_step == 3 && (flags & 1)) {
        craft_smartcard_fail_report(0xa013);
        craft_op_step = 4;
    } else if (craft_op_step == 3 && (flags & 2)) {
        craft_smartcard_fail_report(0xa014);
        craft_op_step = 4;
    }
    return 0;
}

void craft_smartcard_fail_report(uint16_t code)
{
    uint16_t v;
    switch (code) {
    case 0xA013: v = 0x140; break;
    default: event_log_post_alt2(0x13, 2, 0, 0);
    case 0xA014: v = 0x141; break;
    }
    call_state_post(v);
    craft_op_cleanup_task_11();
}

void craft_smartcard_result_sig_b(uint16_t code)
{
    uint16_t v;
    switch (code) {
    case 0xA013:
        v = 0x0100;
        break;
    default:
        event_log_post_alt(0x13, 2, 0, 0);
    case 0xA014:
        v = 0x0200;
        break;
    }
    task_signal_grp(0x11, v);
}
