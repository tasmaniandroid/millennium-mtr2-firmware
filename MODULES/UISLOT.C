/* UISLOT.C -- UI slot control, message request, peripheral UI event task, speech prompt state reset.
 * Window 24, logical 625F-6739; 6 C function(s).
 */
#include "TYPES.H"

/* far-call stub order: declared before the other headers (SC180 emits externs in reverse order of first declaration; this reproduces the ROM table -- do not reorder) */
void speech_phrase_strobe(void);
extern void call_evcodes_29_2a_28_arg(uint8_t a);
void msg_table_select_and_expand(uint16_t idx);
void p40_clear_bit3(void);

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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "AUXDEV.H"
#include "CALCLTBL.H"
#include "EVTFLAG.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"







#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))




/* ---- functions this module calls ---- */

extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void speech_prompt_state_reset(void);
void ui_slot_ctl(uint8_t flags, uint8_t id, uint16_t word);
void ui_msg_request(uint8_t m, uint16_t word);
void periph_task14_clear_notify(void);
void ui_slot_ctl_post_0x11(uint16_t word);
int periph_ui_event_handler_task14(uint16_t unused);

void speech_prompt_state_reset(void)
{
    ui_msg_state = 0;
    ui_msg_flags = 0;
    memset(&ui_msg_id, 0, 7);
    p40_clear_bit3();
    task_flags_reset_clr_slots(0x14);
    timer_cancel(0x14, 0x1000, 0xc000);
}

void ui_slot_ctl(uint8_t flags, uint8_t id, uint16_t word)
{
    struct p24_b *p;

    if (ui_dial_flag0_test() == 0) {
        if (flags & 1) {
            ui_slot_ctl_state_a.f.b &= 0xe7;
            slot_b_p24_b.f.b &= 0xe7;
            task_clear_flags(0x14, 4);
        } else {
            if (flags & 2)
                p = &slot_b_p24_b.f;
            else
                p = &ui_slot_ctl_state_a.f;
            p->b |= flags & 0x18;
            ui_msg_id = id;
            ui_msg_word_current = word;
            if (flags & 0x10) {
                if (((flags & 2) && (ui_slot_status_flags & 2)) || ((flags & 4) && (ui_slot_status_flags & 1)))
                    task_set_flags(0x14, 4, ui_slot_task_arg_a88d);
            }
            if (flags & 8)
                ui_msg_request(id, word);
        }
    }
}

void ui_msg_request(uint8_t m, uint16_t word)
{
    if ((m & 0x0f) != 0) {
        task_flags_reset_clr_slots(0x14);
        p40_clear_bit3();
        if ((m & 0x20) == 0) {
            ui_msg_word_current = ui_msg_word_pending = word;
        }
        msg_table_select_and_expand(word);
        if (m & 4)
            ui_msg_state = 1;
        else if (m & 8)
            ui_msg_state = 2;
        else
            ui_msg_state = 3;
        if (m & 0x10)
            ui_slot_ctl(1, 0, 0);
        ui_msg_flags = ui_msg_flags & 4;
        ui_msg_id = (ui_msg_flags |= (m & 0x7f));
        call_evcodes_29_2a_28_arg(1);
        if (m & 0x80) {
            sys_event_word_or_hl(1);
            context_push(0x14, 0, 0);
        } else {
            task_set_flags(0x14, 1, 10);
            ui_msg_table_select = word;
        }
    }
}

/* periph_task14_clear_notify: a periph routine between ui routines -- the ROM places it here (link order kept) */

void periph_task14_clear_notify(void)
{
    task_clear_flags_lo4(0x14, 0x0a);
    timer_cancel(0x14, 0x1000, 0xc000);
    ui_slot_ctl(1, 0, 0);
    if (ui_msg_state == 2) {
        ui_msg_state = 4;
    } else if ((ui_msg_flags & 1) && ui_msg_state != 1) {
        p40_clear_bit3();
        if (ui_msg_flags & 4) {
            msg_table_select_and_expand(0xa0);
            task_set_flags(0x14, 1, 10);
            ui_msg_state = 1;
        } else {
            call_evcodes_29_2a_28_arg(0);
            ui_msg_state = 0;
            task_clear_flags(0x14, 1);
        }
    }
    ui_msg_flags &= 0xee;
}

/* ui_slot_ctl_post_0x11: a ui routine between periph routines -- the ROM places it here (link order kept) */

void ui_slot_ctl_post_0x11(uint16_t word)
{
    ui_slot_ctl(0x14, 0x11, word);
}

int periph_ui_event_handler_task14(uint16_t unused)
{
    if ((event_grp0.b.ctl_events & 8) || (event_grp23.b.queue_events & 1))
        ui_msg_request(ui_msg_id, ui_msg_word_current);
    if (event_grp0.b.ctl_events & 2) {
        msg_table_select_and_expand(ui_msg_table_select = ui_msg_word_pending);
        task_set_flags(0x14, 1, 10);
        ui_msg_state = 3;
    }
    if (event_grp23.w & 0x800) {
        timer_cancel(0x14, 0x1000, 0xc000);
        if (periph_ui_task14_busy != 0) {
            periph_ui_task14_busy = 0;
            event_flag_update(10, 0, 0);
        }
    }
    if (event_grp23.w & 0x1000) {
        event_flag_update(10, 1, 0);
        periph_ui_task14_busy = 1;
    }
    switch (ui_msg_state) {
    case 0:
        break;
    case 1:
        if (event_grp0.b.ctl_events & 1)
            speech_phrase_strobe();
        if (event_grp23.w & 0x800) {
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            msg_table_select_and_expand(0xa2);
            speech_phrase_strobe();
        }
        if (event_grp23.w & 0x800) {
            msg_table_select_and_expand(ui_msg_table_select);
            task_set_flags(0x14, 1, 10);
            ui_msg_state = 3;
        }
        break;
    case 3:
        if ((event_grp0.w & 0x80) && (ui_msg_flags & 1))
            msg_table_select_and_expand(ui_msg_table_select);
        if (event_grp0.b.ctl_events & 1) {
            speech_phrase_strobe();
            timer_slot_start(0x14, 0x1000, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
            ui_msg_state = 4;
        }
        break;
    case 4:
        if ((event_grp0.w & 0x80) && (ui_msg_flags & 1)) {
            msg_table_select_and_expand(ui_msg_table_select);
            task_set_flags(0x14, 1, 10);
            ui_msg_state = 3;
            break;
        }
        if (event_grp23.w & 0x800) {
            evt_bcast_pending_set(8);
            if (ui_msg_flags & 4) {
                msg_table_select_and_expand(0xa0);
                task_set_flags(0x14, 1, 10);
                ui_msg_state = 1;
            } else {
                call_evcodes_29_2a_28_arg(0);
                ui_msg_state = 0;
            }
            if (ui_msg_flags & 0x10)
                task_set_flags(0x14, 2, ui_task14_arg_a88f);
            else
                ui_msg_flags &= 0xfe;
        }
        break;
    default:
        error_report(0x52);
        error_report(0x2030);
        speech_prompt_state_reset();
        break;
    }
    return 0;
}
