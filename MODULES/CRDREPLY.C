/* CRDREPLY.C -- Card reply clear/build, line release, cursor reset, power prepare, seek. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 6 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "PERIPH.H"

#include "CPUZ180.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")

#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CRDCMD.H"
#include "CRDREPLY.H"
#include "KIPC.H"
#include "KUTIL.H"
#include "SLE4406.H"

#include <STRING.H>

/* prototypes from EVTLOG.H, PERMSG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint16_t periph_msg_transmit(void **msgp);

/* ---- functions this module calls ---- */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, uint8_t d);
extern uint16_t swap_byte_pair(uint16_t v);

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
    task_clear_flags(TASK_PERIPH_CMD_RESULT, 1);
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
