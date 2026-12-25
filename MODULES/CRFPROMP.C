/* CRFPROMP.C -- Craft prompt-and-set-entry helper; craft make-answer-call operation. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 0f, logical 7328-74A7; 2 C function(s).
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
#include "HW.H"
#include "UI.H"
#include "CRFMENU.H"
#include "CRFPROMP.H"
#include "HWBOOT.H"
#include "TMRSLOT.H"
#include "VFDDRV.H"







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
extern void  dtmf_sess_event_flags_hdlr();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t craft_op_make_answer_call(uint8_t op, uint8_t key, uint8_t *out);
void craft_prompt_and_set_entry_mode(uint16_t a, uint8_t b, uint8_t c);

uint8_t craft_op_make_answer_call(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t ret = 0;
    switch (op) {
    case 0:
        maint_state_regs_setup(1);
        ncc_dla_state_flags.b.craft_call_mode_flags |= 0x41;
        stat_flags_update_by_op(0, 0);
        context_push(0x15, 0x20, 0);
        if (craft_op_answer_flags.b.lo & 0x80)
            dtmf_sess_event_flags_hdlr(4);
        if (!craft_session_active)
            timer_slot_start(0x11, 0x100, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, tbl_2f8f, 0, 0);
        break;
    case 3:
        if (key == 1)
            task11_reinit_status(0);
        break;
    case 6:
        task11_clear_lo4_flags(0x100);
        break;
    case 1:
        if (key == 0x62) {
            timer_cancel(0x11, TREQ_ABSOLUTE, TREQ_ANY_CLASS);
        } else if (key == 0x60) {
            ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbe;
            context_push(0x15, 0x40, 0);
            if (craft_op_answer_flags.b.lo & 0x80)
                dtmf_sess_event_flags_hdlr(4);
            ret = 1;
        } else if (key == 0x38) {
            if (!craft_session_active) {
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbe;
                context_push(0x15, 0x40, 0);
                if (craft_op_answer_flags.b.lo & 0x80)
                    dtmf_sess_event_flags_hdlr(4);
            } else {
                *out = 1;
            }
        }
        break;
    }
    return ret;
}

void craft_prompt_and_set_entry_mode(uint16_t a, uint8_t b, uint8_t c)
{
    call_state_post(a);
    vfd_set_cursor(c);
    vfd_put_int_base(b, 0x0a, 2);
}
