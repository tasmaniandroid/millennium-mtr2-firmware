/* HWLINPOL.C -- Line-signal polls on port P41 (bit7 and 0x2c).
 * Window 00, logical 67ED-68EB; 2 C function(s).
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
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "Z180.H"









#include "CPUZ180.H"
#include "RTCCAL.H"












/* ---- functions this module calls ---- */
uint8_t date_leap_year_offset(uint8_t year);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void task_signal(uint16_t task, uint16_t events);

/* ---- functions defined in this module ---- */
void line_signal_poll_p41_bit7(void);
void line_signal_poll_p41_2c(void);

void line_signal_poll_p41_bit7(void)
{
    if (dtmf_sess_active_flag == 0)
        return;
    if ((unsigned)inp(0x41) & 0x80) {
        if (dtmf_event_line_state == 0 || dtmf_event_line_state == 2) {
            if (++dtmf_event_line_poll_cnt < 0x0a)
                return;
            task_signal(0x17, 0x10);
            dtmf_event_line_poll_cnt = 0;
            dtmf_event_line_state = 1;
        } else {
            dtmf_event_line_poll_cnt = 0;
        }
    } else {
        if (dtmf_event_line_state == 1) {
            if (++dtmf_event_line_poll_cnt < 6)
                return;
            task_signal(0x17, 0x20);
            dtmf_event_line_poll_cnt = 0;
            line_poll_bit7_tick_cnt = 0;
            dtmf_event_line_state = 2;
        } else {
            if (dtmf_event_line_poll_cnt > 0)
                dtmf_event_line_poll_cnt--;
            if (dtmf_event_line_state == 2) {
                if (++line_poll_bit7_tick_cnt < 0xfa)
                    return;
                task_signal(0x17, 0x40);
                dtmf_event_line_poll_cnt = 0;
                dtmf_event_line_state = 0;
            }
        }
    }
}

void line_signal_poll_p41_2c(void)
{
    if (call_dial_restart_flag == 0)
        return;
    if ((inp(0x41) & 0x2c) == 0x2c) {
        if (line_poll_p41_2c_latch == 0) {
            task_signal(9, 0x80);
            line_poll_p41_2c_latch = 1;
        }
    } else {
        if (line_poll_p41_2c_latch == 1) {
            task_signal(9, 0x40);
            line_poll_p41_2c_latch = 0;
        }
    }
}
