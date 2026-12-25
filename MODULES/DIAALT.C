/* DIAALT.C -- Alternate dial, dial restart, digit display start/loop.
 * Window 3c, logical 6C40-7130; 7 C function(s).
 */
#include "TYPES.H"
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
#include "DT6.H"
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
#include "PERIPH.H"
#include "CDR.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "UI.H"





#include "CPUZ180.H"
#include "AUXDEV.H"
#include "CALCDRPF.H"
#include "CALDIAL.H"
#include "CDRSUM.H"
#include "DIAALT.H"
#include "DIGBPACK.H"
#include "DIGBUF.H"
#include "KIPC.H"
#include "LINCTL.H"
#include "PERTXQ.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "UISLOT.H"






#define W5_U8(a)   (*(volatile uint8_t *)(a))






#undef SUB






























/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void periph_txq_put_char_alt2(uint8_t code);
extern uint8_t periph_txq_put_char(uint8_t ch);

/* ---- functions defined in this module ---- */
uint8_t call_alt_dial(void);
void call_dial_restart_reset(void);
void alt_dial_end_clr_task_flags(void);
uint8_t call_digits_display_start(void);
uint8_t call_digits_display_loop(uint8_t *digits);
void alt_dial_begin_arm_timer(void);
void alt_dial_finish_to_state_0d(void);

uint8_t call_alt_dial(void)
{
    uint8_t n = 0;

    if (call_state == 7 && (dial_valid_flag_9476 == 0 || dial_valid_flag_9476 == 1))
        return 0;

    switch (dial_valid_flag_9476) {
    case 0:
        return 0;

    case 1:                                             /* start: announce, then arm the wait timer */
        periph_txq_put_char_alt2(0x2d);
        call_dial_restart_reset();
        if (call_flags_a & 4)
            task_set_flags(9, 1, call_task9_timeout_d);
        else if (dial_class_flags_942c & 8)
            task_set_flags(9, 1, call_alt_dial_ticks_b);
        else
            task_set_flags(9, 1, call_alt_dial_ticks_a);
        dial_valid_flag_9476 = 3;
        break;

    case 2:
        break;

    case 3:                                             /* waiting for digits (c00b bit1) */
        if ((event_grp23.w & 0x8080) != 0 || (event_grp0.b.ctl_events & 1) != 0) {
            alt_dial_end_clr_task_flags();
            if (dial_pack_state_9582 == 2 && (dial_class_flags_942c & 0x10))
                task_set_flags(9, 2, call_task9_timeout_c);
            else
                task_set_flags(9, 2, call_task9_timeout_b);
        }
        if (!(event_grp0.b.ctl_events & 2))
            break;
        if (cdr_num_done_enter_state_b() != 0)
            break;
        /* asm 6d2b: dial_valid_flag_9476 == 9 here is impossible in state 3 (dead test) but the ROM
         * keeps it: break when (state==9 && (ui_dial_flags & 0x2000) && dial_pack_state_9582 == 0). */
        if (dial_valid_flag_9476 == 9 && (ui_dial_flags & 0x2000) && dial_pack_state_9582 == 0)
            break;

        if (call_flags_a & 4) {
            memcpy((uint8_t *)&call_msg_digit_buf, dial_class_entry_copy, 0x34);
            if (ui_dial_flag0_test()) {
                call_dial_stage_flags |= 4;
                while (((uint8_t *)&call_msg_digit_buf)[n] != 0)
                    n++;
                task_set_flags(9, 3, (uint8_t)((n + 1) * 7) * 2);   /* MLT HL: (n+1)*7, then *2 */
            }
            call_digits_display_loop((uint8_t *)&call_msg_digit_buf);
            dial_valid_flag_9476 = 5;
            call_state = 0x0b;
        } else if (call_digits_display_start() != 0) {
            call_enter_alt_dial_digits();
        } else {
            alt_dial_begin_arm_timer();
            dial_valid_flag_9476 = 6;
        }
        break;

    case 5:                                             /* digit collect (call_flags_a bit2 mode) */
        if (call_flags_a & 4) {
            if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
                alt_dial_end_clr_task_flags();
                if (call_digits_display_start() != 0) {
                    call_enter_alt_dial_digits();
                } else {
                    alt_dial_begin_arm_timer();
                    dial_valid_flag_9476 = 6;
                }
            }
            if (event_grp0.b.ctl_events & 4) {
                call_dial_restart_reset();
                task_set_flags(9, 2, call_task9_default_timeout);
            }
        }
        break;

    case 4:
        break;

    case 6:                                             /* outpulse wait */
        if (event_grp23.w & 1) {
            task_signal(0x10, 1);
            alt_dial_finish_to_state_0d();
        } else {
            if (event_grp23.w & 0x4000) {
                if (call_digits_display_start() != 0) {
                    call_enter_alt_dial_digits();
                } else {
                    swipe_rx_set_enable();
                    swipe_reset_restart_dma();
                }
            }
            if (event_grp0.b.ctl_events & 1)
                alt_dial_finish_to_state_0d();
        }
        break;

    case 7:                                             /* hang-up: c00c bit2 */
        if (event_grp0.b.line_call_status_flags & 4) {
            task_clear_byte6(9, 4);
            speech_prompt_state_reset();
            task_signal(0x0d, 1);
            task_signal(0x10, 0x400);
            dial_valid_flag_9476 = 0;
            call_tone(3);
        }
        break;

    case 8:                                             /* repeat dial: timer then the stored digits */
        if (event_grp0.b.ctl_events & 4) {
            call_dial_restart_reset();
            task_set_flags(9, 2, (uint16_t)((uint16_t)alt_digit_timer_ticks * 10u));
        }
        if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
            alt_dial_end_clr_task_flags();
            digit_quad_copy_by_mode(alt_digit_buf, call_alt_digit_src);
            call_alt_digit_flag = 0;
            call_digits_display_loop(alt_digit_buf);
            dial_valid_flag_9476 = 9;
            if (ui_dial_flag0_test())
                call_dial_stage_flags |= 8;
        }
        break;

    case 9:
        if (event_grp0.b.ctl_events & 4)
            alt_dial_finish_to_state_0d();
        break;

    default:
        error_report(0x853);
        task_signal(9, 0x800);
        break;
    }
    return 1;
}

void call_dial_restart_reset(void)
{
    p40_set_bit0_clear_bit2();
    line_poll_p41_2c_latch = 0;
    call_dial_restart_flag = 1;
    periph_txq_put_char(0x2b);
    periph_txq_put_char(0x28);
}

/* alt_dial_end_clr_task_flags: a alt routine between call routines -- the ROM places it here (link order kept) */

void alt_dial_end_clr_task_flags(void)
{
    call_dial_restart_flag = 0;
    p40_clear_bit0_clear_bit2();
    task_clear_flags(9, 1);
    task_clear_flags(9, 2);
}

uint8_t call_digits_display_start(void)
{
    uint8_t r = 0;

    if (call_cond_line_flg_bit3_clr() || cdr_number_ready_flag_check()) {
        if (!(W5_U8(0x9463) & 8) || W5_U8(0x942e) != 0xff || W5_U8(0xa5a1) ||
            (W5_U8(0x943d) & 0x0f) != 8) {
            digit_buf_pack_if_ready();
            r = call_digits_display_loop(call_card_digits_out);
            W5_U8(0x9466) |= 0x10;
        }
    }
    return r;
}

uint8_t call_digits_display_loop(uint8_t *digits)
{
    uint8_t n = 0;

    if (ui_dial_flag0_test()) {
        task_signal(0x26, 0x10);
        n = 1;
    } else {
        periph_txq_put_char_alt2(0x2d);
        periph_txq_put_char_alt2(0x2a);
        periph_txq_put_char_alt2(0x27);
        periph_txq_put_char_alt2(0x3e);
        while (*digits) {
            periph_txq_put_byte_flag10(*digits++);
            n++;
        }
        n++;
        task_set_flags(9, 3, (uint8_t)(n * 7) * 2);
    }
    return n;
}

void alt_dial_begin_arm_timer(void)
{
    swipe_rx_set_enable();
    swipe_reset_restart_dma();
    periph_txq_put_char_alt2(0x2e);
    periph_txq_put_char_alt2(0x2b);
    periph_txq_put_char_alt2(0x26);
    task_signal(0x10, 0x5000);
    task_set_flags(9, 1, ui_call_screen_task_flags_c);
}

void alt_dial_finish_to_state_0d(void)
{
    periph_txq_put_char_alt2(0x2e);
    periph_txq_put_char_alt2(0x2b);
    periph_txq_put_char_alt2(0x26);
    periph_txq_put_char_alt2(0x44);
    call_flags_a &= 0xfb;
    dial_valid_flag_9476 = 0;
    call_state = 0x0d;
    task_clear_flags(9, 1);
    task_signal(0x10, 0x400);
    task_signal(0x1f, 0x10);
}
