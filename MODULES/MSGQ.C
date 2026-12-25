/* MSGQ.C -- Message priority check, dial-digit formatting, route select and message queue put.
 * Window 15, logical 6FCB-7304; 4 C function(s).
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
#include "CALL.H"
#include "MSGQ.H"
#include "RATMSG.H"
#include "VFDDRV.H"









/* ---- functions this module calls ---- */
extern void display_put_packed_nibbles(uint8_t *p);
extern void  error_report();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t msg_prio_compat_check(uint8_t a, uint8_t b);
void dial_digits_format_merge(uint8_t *s);
void route_dig_merge_flags(uint8_t *arg1, uint8_t arg2);
void msgq_reset_put_dial_digits(uint8_t *p);

uint8_t msg_prio_compat_check(uint8_t a, uint8_t b)
{
    if (b == a || a == 0x14 || (b != 0x0b && b != 0x0c && a == 0x11))
        return 1;
    else if (b == 0x0a) {
        if (a == 0x10 || a == 0x13)
            return 1;
    } else if (b == 0x01) {
        if (a == 0x10)
            return 1;
    } else if (b != 0x0b && b != 0x0c) {
        if (a == 0x12 || a == 0x13)
            return 1;
    }
    return 0;
}

void dial_digits_format_merge(uint8_t *s)
{
    uint8_t b, c;
    do {
        if (!(dial_digits_merge_flags & 0x0c) &&
            msg_prio_compat_check((b = ram_90e8->tab[dial_digits_merge_tab_index]) & 0x1f, *s & 0x1f)) {
            *dial_digits_merge_out_ptr = (*s & 0x0f) | (b & 0xe0);
            if (dial_digits_merge_tab_index == 0 && (dial_digits_merge_flags & 1) && !(ram_90e8->fl & 2))
                *dial_digits_merge_out_ptr |= 0x40;
            if (ram_90e8->tab[++dial_digits_merge_tab_index] == 0) {
                if (ram_90e8->fl & 4) {
                    dial_digits_merge_flags |= 4;
                } else {
                    dial_digits_merge_flags &= 0x80;
                    dial_digits_merge_flags |= ram_90e8->fl;
                }
                if (ram_90e8->nxt != 0) {
                    if ((c = ram_90e8->nxt) >= 0x8c) {
                        error_report(0x853);
                        while (*s)
                            *dial_digits_merge_out_ptr++ = *s++ & 0x1f;
                        dial_digits_merge_flags |= 8;
                        return;
                    }
                    ram_90e8 = (mnode_t *)((route_entry_pool.raw + 180) + c);
                    dial_digits_merge_tab_index = 0;
                } else {
                    if (!(dial_digits_merge_flags & 4))
                        dial_digits_merge_flags |= 8;
                }
            }
            dial_digits_merge_out_ptr++;
        } else {
            if (ram_90e8->a == 0) {
                while (*s)
                    *dial_digits_merge_out_ptr++ = *s++ & 0x1f;
                dial_digits_merge_flags |= 8;
                return;
            }
            if ((c = ram_90e8->a) >= 0x8c) {
                error_report(0x853);
                while (*s)
                    *dial_digits_merge_out_ptr++ = *s++ & 0x1f;
                dial_digits_merge_flags |= 8;
                return;
            }
            ram_90e8 = (mnode_t *)((route_entry_pool.raw + 180) + c);
            if (dial_digits_merge_tab_index > 0) {
                dial_digits_merge_out_ptr -= dial_digits_merge_tab_index;
                s -= dial_digits_merge_tab_index;
                dial_digits_merge_tab_index = 0;
                dial_digits_merge_flags |= 0x80;
            }
            dial_digits_merge_flags &= 0xfb;
            dial_digits_format_merge(s);
            return;
        }
    } while (*++s);
}

void route_dig_merge_flags(uint8_t *arg1, uint8_t arg2)
{
    uint8_t *p;
    p = dial_digits_merge_out_ptr;
    if (arg2 & 2) {
        vfd_set_cursor(0);
        dial_digits_format_merge(arg1);
    } else {
        *dial_digits_merge_out_ptr = *arg1;
        dial_digits_format_merge(dial_digits_merge_out_ptr);
    }
    if (arg2 & 1) {
        if (dial_digits_merge_flags & 0x80) {
            dial_digits_merge_flags &= 0x7f;
            vfd_set_cursor(msgq_cursor_col);
            p = msgq_buf;
        }
        display_put_packed_nibbles(p);
    }
}

void msgq_reset_put_dial_digits(uint8_t *p)
{
    msgq_init_buf_set_cursor(0);
    dial_digits_format_merge(p);
}
