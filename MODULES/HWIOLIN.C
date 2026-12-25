/* HWIOLIN.C -- IO lines 86-8b control, mode state step, on/off by selector.
 * Window 75, logical 794C-7C98; 8 C function(s).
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




#include "CPUZ180.H"
#include "EVTFLAG.H"
#include "LRCSTATE.H"
#include "SATINC.H"









/* ---- functions this module calls ---- */
extern void event_log_post(uint8_t subsys, uint8_t code, uint8_t a, void *b);
void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void io_lines_86_8b_ctl_by_mode(uint8_t *p, uint8_t *q1, uint8_t *q2);
void io_line_mode_state_step(uint8_t *p, uint8_t *s, uint8_t *t);
void io_line_ctl_by_mode_variant(uint8_t *p, uint8_t *q);
void io_lines_86_8b_off(uint8_t x);
void io_line_off_by_sel_86_8b(uint8_t unused, uint8_t sel);
void io_line_on_by_sel_86_8b(uint8_t unused, uint8_t sel);
void io_line_a5_off(uint8_t x);
void io_line_a5_on(uint8_t x);

void io_lines_86_8b_ctl_by_mode(uint8_t *p, uint8_t *q1, uint8_t *q2)
{
    switch (p[1]) {
    case 0:
        *q1 = 0;
        *q2 = 1;
        io_lines_86_8b_off(p[0]);
        break;
    case 1:
        *q1 = 0;
        io_line_off_by_sel_86_8b(p[0], *q2);
        break;
    case 2:
        u8_inc_saturate(q1);
        if (*q1 >= p[3]) {
            io_line_on_by_sel_86_8b(p[0], *q2);
            io_line_mode_state_step(p, q2, q1);
        }
        break;
    default:
        event_log_post(0x16, 0x0f, 0, 0);
        break;
    }
}

void io_line_mode_state_step(uint8_t *p, uint8_t *s, uint8_t *t)
{
    switch (*s) {
    case 1:
        if (p[4] > 1) { *s = 2; *t = 0; }
        break;
    case 2:
        if (p[4] > 2) { *s = 3; *t = 0; }
        else if (p[2] & 1) { *s = 1; *t = 0; }
        break;
    case 3:
        if (p[4] > 3) { *s = 4; *t = 0; }
        else if (p[2] & 1) { *s = 1; *t = 0; }
        break;
    case 4:
    default:
        if (p[2] & 1) { *s = 1; *t = 0; }
        break;
    }
}

void io_line_ctl_by_mode_variant(uint8_t *p, uint8_t *q)
{
    switch (p[1]) {
    case 0:
    case 1:
        *q = 0;
        io_line_a5_off(*p);
        break;
    case 2:
        u8_inc_saturate(q);
        if (*q >= p[3])
            io_line_a5_on(*p);
        break;
    default:
        event_log_post(0x16, 1, 0, 0);
        break;
    }
}

void io_lines_86_8b_off(uint8_t x) { event_flag_update(0x86, 0, 0); event_flag_update(0x8b, 0, 0); }

void io_line_off_by_sel_86_8b(uint8_t unused, uint8_t sel)
{
    switch (sel) {
    case 1: event_flag_update(0x86, 0, 0); break;
    case 2: event_flag_update(0x8b, 0, 0); break;
    }
}

void io_line_on_by_sel_86_8b(uint8_t unused, uint8_t sel)
{
    switch (sel) {
    case 1: event_flag_update(0x86, 1, 0); break;
    case 2: event_flag_update(0x8b, 1, 0); break;
    }
}

void io_line_a5_off(uint8_t x) { event_flag_update(0xa5, 0, 0); }

void io_line_a5_on(uint8_t x) { event_flag_update(0xa5, 1, 0); }
