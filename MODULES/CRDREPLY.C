/* CRDREPLY.C -- Card reply clear/build, line release, cursor reset, power prepare, seek. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 6f, logical 67FB-6982; 6 C function(s).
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



#include <STRING.H>







#include "CPUZ180.H"
#include "CRDCMD.H"
#include "CRDREPLY.H"
#include "KIPC.H"
#include "KUTIL.H"
#include "SLE4406.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")



#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))




/* ---- functions this module calls ---- */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, uint8_t d);
extern uint16_t  periph_msg_transmit();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void card_op_reply_clear_post(uint16_t sw);
void card_slot_reply_build(const uint8_t *msg, uint16_t sw);
void card_line_release(void);
void card_cursor_reset(void);
void card_power_prepare(void);
void card_seek(uint16_t target);

void card_op_reply_clear_post(uint16_t sw)
{
    if (card_op_reply_buf)
        *(uint16_t *)(card_op_reply_buf + 3) = 0;
    card_reply_status(sw);
}

void card_slot_reply_build(const uint8_t *msg, uint16_t sw)
{
    if (card_op_reply_buf) {
        REPLY_COPY_B1(msg);
        ((struct rrbuf *)card_op_reply_buf)->b1 = ((const struct rrmsg *)msg)->b0;
        ((struct rrbuf *)card_op_reply_buf)->b2 = 1;
        ((struct rrbuf *)card_op_reply_buf)->len = ((const struct rrmsg *)msg)->len;
        memcpy(card_op_reply_buf + 5, msg + 4, *(uint16_t *)(msg + 1 + 1));
        if ((sw & 0xff00) != 0xff00) {
            *(uint16_t *)(card_op_reply_buf + 5 + *(uint16_t *)(msg + 1 + 1)) = swap_byte_pair(sw);
            *(uint16_t *)(card_op_reply_buf + 1 + 1 + 1) += 2;
        }
        periph_msg_transmit(&card_op_reply_buf);
    } else {
        event_log_post(2, 0, 0, 0);
    }
    card_op_pending = 0;
    task_clear_flags(0x22, 1);
}

void card_line_release(void)
{
    card_reset();
    card_c2_clear_bit2();
    SetSle4406ClockLow();
    out0(0xC2, card_power_status_flags &= 0xfe);
}

void card_cursor_reset(void)
{
    card_line_reset();
    card_bit_pos = 0;
}

void card_power_prepare(void)
{
    if ((card_power_status_flags & 8) == 0) {
        ResetSle4406Card();
        delay_loop(0x64);
        card_bit_pos = 0xffff;
    }
}

void card_seek(uint16_t target)
{
    if (target < card_bit_pos)
        card_cursor_reset();
    while (card_bit_pos < target) {
        di();
        card_clock_bit();                                        /* ram:0ce6 */
        ei();
        card_bit_pos++;
    }
}
