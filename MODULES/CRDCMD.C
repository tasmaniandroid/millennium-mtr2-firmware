/* CRDCMD.C -- Card command precheck, slot ready, context word, swipe sensors wrapper, reply status. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 6f, logical 6704-67FA; 6 C function(s).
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
#include "KIPC.H"
#include "SWPSTATE.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")



#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))




struct card_slot;

/* ---- functions this module calls ---- */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, uint8_t d);
extern uint16_t  periph_msg_transmit();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t card_flags_bit3_test(uint8_t *p);
uint8_t card_slot_ready(struct card_slot *slot);
uint8_t card_ctx_get_word_at_2(short param_2);
uint8_t card_cmd_precheck(struct card_slot *s);
uint8_t swipe_sensors_read_wrapper(void);
void card_reply_status(uint16_t sw);

uint8_t card_flags_bit3_test(uint8_t *p)
{
    return (p[1] & 0x08) ? 1 : 0;
}

uint8_t card_slot_ready(struct card_slot *slot)
{
    if (((const uint8_t *)slot)[1] & 0x10)
        return 1;
    return 0;
}

uint8_t card_ctx_get_word_at_2(short param_2)

{
  return *(uint8_t *)(param_2 + 2);
}

uint8_t card_cmd_precheck(struct card_slot *s)
{
    swipe_sensors_read();
    if (card_cmd_enable_flag != 0 && card_flags_bit3_test(s) == 0)
        return 1;
    return 0;
}

/* swipe_sensors_read_wrapper: a swipe routine between card routines -- the ROM places it here (link order kept) */

uint8_t swipe_sensors_read_wrapper(void)
{
    swipe_sensors_read();
    return card_cmd_enable_flag;
}

void card_reply_status(uint16_t sw)
{
    if (card_op_reply_buf) {
        *(uint16_t *)(card_op_reply_buf + 5 + *(uint16_t *)(card_op_reply_buf + 1 + 1 + 1)) = swap_byte_pair(sw);
        *(uint16_t *)(card_op_reply_buf + 1 + 1 + 1) += 2;
        periph_msg_transmit(&card_op_reply_buf);                 /* periph_msg_transmit via stub 397c */
    } else {
        event_log_post(2, 0, 0, 0);                              /* event_log_post via stub 46fc */
    }
    card_op_pending = 0;
    task_clear_flags(0x22, 1);
}
