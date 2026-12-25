/* RATMSG.C -- Rate-message display task: start/stop/advance, char feed, plus message buffer init.
 * Window 15, logical 650C-6FCA; 9 C function(s).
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
#include "DT6.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "AUXDEV.H"
/* prototypes from CALSHOW.H, KIPC.H, LRCSTATE.H, RATMSG.H, UIDISP.H, VFDDRV.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void vfd_clear_line(uint8_t row);
extern void vfd_ctrl_cmd(uint8_t code, uint8_t arg);
extern void vfd_put_char(uint8_t ch);




#define RM_ENT(i) (rate_msg_entries + (uint16_t)(i) * 24 + 4)


#define DG(x) (((uint8_t *)0xe6)[x])


#define ENTP (rate_msg_entries + (uint16_t)rate_msg_entry_index * 24)

/* ---- functions this module calls ---- */
extern void *_memset();
extern void  call_stat_via_tariff_lkup();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t  rtc_epoch_to_datetime();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t  slot_find_first_active();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags();
extern void task_clear_flags4_locked(uint16_t task, uint16_t bits);
extern void task_set_flags();
extern void ui_state_set();
extern void vfd_set_cursor(uint8_t);

/* ---- functions defined in this module ---- */
uint8_t *rate_msg_next_index(void);
void rate_msg_advance_task_1f(void);
void rate_msg_start(uint8_t flag);
void rate_msg_stop(void);
void feed_20_chars(void);
int rate_msg_display_handler_large(uint8_t unused_arg);
void feed_next_char_ptr9097(uint8_t flag);
void rate_msg_format_amount_line(void);
void msgq_init_buf_set_cursor(uint8_t col);

uint8_t *rate_msg_next_index(void)
{
    uint8_t i, b = 0, lim = 0x14;
    if (rate_msg_option_flags & 6) {
        if (call_state == 0)
            lim = 0x0a;
        else
            b = 0x0a;
    }
    if ((i = rate_msg_entry_index + 1) >= lim || *RM_ENT(i) == 0)
        return RM_ENT(b);
    return RM_ENT(i);
}

void rate_msg_advance_task_1f(void)
{
    uint8_t b = 0, lim = 0x14;
    task_clear_flags(0x1f, 4);
    if (rate_msg_option_flags & 6) {
        if (call_state == 0)
            lim = 0x0a;
        else
            b = 0x0a;
    }
    rate_msg_char_count = 0;
    if (++rate_msg_entry_index >= lim || *RM_ENT(rate_msg_entry_index) == 0) {
        if (craft_session_active == 0 && (rate_msg_option_flags & 8) && (ui_cardslot_flags.b.lo & 1) && rate_msg_busy_flag == 0 && !ui_dial_flag0_test()) {
            rate_msg_format_amount_line();
        } else {
            rate_msg_busy_flag = 0;
            rate_msg_entry_index = b;
        }
    }
    if (rate_msg_busy_flag == 0) {
        if ((rate_msg_display_state = (*(rate_msg_entries + (uint16_t)rate_msg_entry_index * 24 + 1 + 1)) & 0x0f) == 5)
            rate_msg_display_state = 3;
        rate_msg_line_start_ptr = rate_msg_read_ptr = RM_ENT(rate_msg_entry_index);
        task_signal(0x1f, 8);
    }
}

void rate_msg_start(uint8_t flag)
{
    if ((!call_state && rate_msg_start_cond_a8d2) || (call_state && rate_msg_start_cond_a9c2)) {
        rate_msg_active_flag = 1;
        vfd_ctrl_cmd(0x15, 0);
        if (flag)
            vfd_clear_line(1);
        vfd_set_cursor(0x27);
        if (!(rate_msg_option_flags & 6) || call_state)
            rate_msg_entry_index = 0x14;
        else
            rate_msg_entry_index = 0x0a;
        rate_msg_cur_char = 0x20;
        rate_msg_display_state = 0x11;
        task_set_flags(0x1f, 3, 100);
    }
}

void rate_msg_stop(void)
{
    if (rate_msg_active_flag == 0)
        return;
    rate_msg_active_flag = 0;
    task_clear_flags4_locked(0x1f, 8);
    task_clear_flags(0x1f, 3);
    task_clear_flags(0x1f, 4);
}

/* feed_20_chars: a feed routine between rate routines -- the ROM places it here (link order kept) */

void feed_20_chars(void)
{
    uint8_t i;
    vfd_column = 0x14;
    for (i = 0; i < 0x14; i++) {
        if (*rate_msg_read_ptr)
            rate_msg_cur_char = *rate_msg_read_ptr;
        feed_next_char_ptr9097(0);
    }
}

/* rate_msg_display_handler_large: a rate routine between feed routines -- the ROM places it here (link order kept) */

int rate_msg_display_handler_large(uint8_t unused_arg)
{
    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
        goto done;
    if (!(rate_msg_active_flag || ui_dial_flag0_test()))
        goto X;
    if (rate_msg_active_flag)
        goto SW;
    if (!ui_dial_flag0_test())
        goto SW;
    if (!call_msg_digit_buf.rate_msg_mode_state)
        goto SW;
    if (craft_session_active)
        goto SW;
X:
    if ((event_grp23.w & 0x10) && (rate_msg_option_flags & 4))
        goto L67bc;
    if (!(event_grp23.w & 0x10))
        goto Y;

    if (!call_msg_digit_buf.rate_msg_mode_state)
        goto Y;
L67bc:
    if (!(call_flags_a & 0x40))
        goto S;
    if (!(call_flags_a & 0x40))
        goto L67e4;
    if (!(ui_prompt_elapsed.l < prompt_threshold_hi_a8b2))
        goto S;
L67e4:
    if (!(call_flags_a & 0x40))
        goto done;
    if (!(ui_prompt_elapsed.l < prompt_threshold_hi_a8b2))
        goto done;
    if (call_msg_digit_buf.rate_msg_mode_state != 1)
        goto done;
S:
    if (slot_find_first_active()) {
        if (call_period_timer_armed == 1) {
            ui_state_set(0x15);
            goto done;
        }
    }
    rate_msg_start(0);
    if (call_flags_a & 0x40)
        goto done;
    call_stat_via_tariff_lkup(1, 0);
    goto done;
Y:
    if (event_grp23.w & 0x20) {
        if (rate_msg_option_flags & 2) {
            call_stat_via_tariff_lkup(0, 0);
            rate_msg_start(0);
            goto done;
        }
    }
    if (!(event_grp23.w & 0x10))
        goto done;
    if (rate_msg_option_flags & 4)
        goto done;
    call_stat_via_tariff_lkup(0, 0);
    goto done;
SW:
    switch (rate_msg_display_state) {
    case 0:
        if (event_grp23.w & 8) {
            if (*(ENTP + 1 + 1) & 0x40)
                vfd_clear_line(1);
            if (*(uint16_t *)ENTP)
                feed_20_chars();
            task_set_flags(0x1f, 3, *(uint16_t *)ENTP);
        }
        if (event_grp0.b.ctl_events & 4)
            rate_msg_advance_task_1f();
        break;
    case 1:
        if (event_grp23.w & 8) {
            if (*(ENTP + 1 + 1) & 0x40)
                vfd_clear_line(1);
            feed_20_chars();
            task_set_flags(0x1f, 3, *(uint16_t *)ENTP);
            task_set_flags(0x1f, 4, 0x7d);
            rate_msg_display_state = 0x12;
        }
        if (event_grp0.b.ctl_events & 8) {
            rate_msg_read_ptr = rate_msg_line_start_ptr;
            feed_20_chars();
            task_set_flags(0x1f, 4, 0x7d);
            rate_msg_display_state = 0x12;
        }
        if (event_grp0.b.ctl_events & 4) {
            rate_msg_cur_char = 0x20;
            rate_msg_advance_task_1f();
        }
        break;
    case 0x12:
        if (event_grp0.b.ctl_events & 8) {
            vfd_clear_line(1);
            task_set_flags(0x1f, 4, 0x19);
            rate_msg_display_state = 1;
        }
        if (event_grp0.b.ctl_events & 4)
            rate_msg_display_state = 0x11;
        break;
    case 2:
        if (event_grp23.w & 8) {
            if (*(ENTP + 1 + 1) & 0x40)
                vfd_clear_line(1);
            feed_20_chars();
            task_set_flags(0x1f, 3, *(uint16_t *)ENTP);
            task_set_flags(0x1f, 4, 0x7d);
            rate_msg_display_state = 0x14;
        }
        if (event_grp0.b.ctl_events & 8) {
            rate_msg_read_ptr = rate_msg_line_start_ptr;
            feed_20_chars();
            task_set_flags(0x1f, 4, 0x7d);
            rate_msg_display_state = 0x14;
        }
        if (event_grp0.b.ctl_events & 4)
            rate_msg_advance_task_1f();
        rate_msg_cur_char = 0x20;
        break;
    case 0x14:
        if (event_grp0.b.ctl_events & 8) {
            vfd_clear_line(1);
            task_set_flags(0x1f, 4, 0x0f);
            rate_msg_display_state = 0x13;
        }
        if (event_grp0.b.ctl_events & 4)
            rate_msg_display_state = 0x11;
        break;
    case 0x13:
        if (event_grp0.b.ctl_events & 8) {
            rate_msg_read_ptr = rate_msg_next_index();
            feed_20_chars();
            task_set_flags(0x1f, 4, 0x7d);
            rate_msg_display_state = 0x15;
        }
        if (event_grp0.b.ctl_events & 4)
            rate_msg_display_state = 0x11;
        rate_msg_cur_char = 0x20;
        break;
    case 0x15:
        if (event_grp0.b.ctl_events & 8) {
            vfd_clear_line(1);
            task_set_flags(0x1f, 4, 0x0f);
            rate_msg_display_state = 2;
        }
        if (event_grp0.b.ctl_events & 4)
            rate_msg_display_state = 0x11;
        break;
    case 3:
        if (event_grp23.w & 8) {
            if (*(ENTP + 1 + 1) & 0x40) {
                vfd_clear_line(1);
                rate_msg_cur_char = 0x20;
            }
            vfd_column = 0x27;
            feed_next_char_ptr9097(1);
            if (rate_msg_task_arg_a8bc)
                task_set_flags(0x1f, 3, rate_msg_task_arg_a8bc);
            else
                task_set_flags(0x1f, 3, 0x0a);
            rate_msg_char_count = 0;
        } else {
            if (!(event_grp0.b.ctl_events & 4))
                break;
            if (++rate_msg_char_count < 0x14) {
                vfd_column = 0x27;
                feed_next_char_ptr9097(1);
                if (rate_msg_task_arg_a8bc)
                    task_set_flags(0x1f, 3, rate_msg_task_arg_a8bc);
                else
                    task_set_flags(0x1f, 3, 0x0a);
            } else {
                if ((rate_msg_display_state = *(ENTP + 1 + 1) & 0x0f) == 5 || call_msg_digit_buf.rate_msg_mode_state == 1) {
                    rate_msg_display_state = 4;
                    rate_msg_char_count = 0;
                } else {
                    rate_msg_display_state = 0x11;
                }
                task_set_flags(0x1f, 3, *(uint16_t *)ENTP);
            }
        }
        break;
    case 4:
        if (event_grp23.w & 8) {
            if (*(ENTP + 1 + 1) & 0x40)
                vfd_clear_line(1);
            feed_20_chars();
            task_set_flags(0x1f, 3, *(uint16_t *)ENTP);
        } else {
            if (!(event_grp0.b.ctl_events & 4))
                break;
            if (rate_msg_char_count++ < 0x14) {
                vfd_ctrl_cmd(0x15, 0);
                vfd_column = 0x27;
                vfd_set_cursor(vfd_column);
                vfd_put_char(rate_msg_cur_char);
                vfd_put_char(0x20);
                rate_msg_cur_char = 0x20;
                if (rate_msg_task_arg_a8bc)
                    task_set_flags(0x1f, 3, rate_msg_task_arg_a8bc);
                else
                    task_set_flags(0x1f, 3, 0x0a);
            } else {
                rate_msg_cur_char = 0x20;
                rate_msg_advance_task_1f();
            }
        }
        break;
    case 0x11:
        if (event_grp0.b.ctl_events & 0x0c)
            rate_msg_advance_task_1f();
        break;
    default:
        rate_msg_advance_task_1f();
        break;
    }
done:
    return 0;
}

/* feed_next_char_ptr9097: a feed routine between rate routines -- the ROM places it here (link order kept) */

void feed_next_char_ptr9097(uint8_t flag)
{
    vfd_ctrl_cmd(0x15, 0);
    vfd_set_cursor(vfd_column);
    if (flag && *rate_msg_read_ptr) {
        vfd_put_char(rate_msg_cur_char);
        rate_msg_cur_char = *rate_msg_read_ptr;
    }
    vfd_put_char(*rate_msg_read_ptr++);
}

void rate_msg_format_amount_line(void)
{
    uint8_t tm[6];
    uint8_t buf[20];
    uint8_t ch;
    rtc_epoch_to_datetime((uint32_t *)&dl_schedule_timer_arg, (struct dt6 *)tm);
    rate_msg_busy_flag = 1;
    buf[0] = 0x20;
    buf[1] = (tm[0] >= 100) ? '2' : '1';
    buf[2] = (tm[0] >= 100) ? '0' : '9';
    if (tm[0] >= 100)
        tm[0] -= 100;
    if (rate_msg_option_flags & 0x10) {
        if (tm[3] > 12)
            tm[3] -= 12;
        if (tm[3] == 0)
            tm[3] = 12;
    }
    if (tm[3] / 10 == 0)
        ch = ' ';
    else
        ch = DG(tm[3] / 10);
    buf[3] = DG(tm[0] / 10);
    buf[4] = DG(tm[0] % 10);
    buf[5] = '/';
    buf[6] = DG(tm[1] / 10);
    buf[7] = DG(tm[1] % 10);
    buf[8] = '/';
    buf[9] = DG(tm[2] / 10);
    buf[10] = DG(tm[2] % 10);
    buf[11] = ' ';
    buf[12] = ' ';
    buf[13] = ' ';
    buf[14] = ch;
    buf[15] = DG(tm[3] % 10);
    buf[16] = ':';
    buf[17] = DG(tm[4] / 10);
    buf[18] = DG(tm[4] % 10);
    buf[19] = ' ';
    rate_msg_display_state = 0;
    rate_msg_line_start_ptr = rate_msg_read_ptr = buf;
    vfd_clear_line(1);
    feed_20_chars();
    task_set_flags(0x1f, 3, 400);
}

void msgq_init_buf_set_cursor(uint8_t col)
{
    ram_90e8 = (struct mnode *)0xa667;
    dial_digits_merge_flags = 0;
    dial_digits_merge_tab_index  = 0;
    _memset(dial_digits_merge_out_ptr = msgq_buf, 0, MSGQ_LEN);
    /* fold the store into the call arg so col (in A) is reused, not reloaded from (ix+4) */
    vfd_set_cursor(msgq_cursor_col = col);
}
