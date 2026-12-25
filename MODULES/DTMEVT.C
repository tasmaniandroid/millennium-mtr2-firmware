/* DTMEVT.C -- Status update plus DTMF session reset and event handler.
 * Window 30, logical 5696-5972; 4 C function(s).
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
#include "DIALTYPE.H"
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
#include "EEPROM.H"
#include "GLOBALS.H"
#include "PERIPH.H"


#include "CPUZ180.H"
#include "BUFRING.H"
#include "KTIME.H"
#include "PERTXQ.H"
/* prototypes from DTMEVT.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags_lo4_all(uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */

#undef Y

#undef M







/* ---- functions this module calls ---- */
extern void __ei_keep(void);
extern void task_evt_clear_locked(uint16_t a);

/* ---- functions defined in this module ---- */
void dtmf_event_flags_update(uint8_t arg);
void dtmf_sess_reset_state(uint8_t flags);
void dtmf_sess_event_flags_hdlr(uint8_t f);
uint16_t dtmf_event_handler(uint8_t unused);

void dtmf_event_flags_update(uint8_t arg)
{
    irq_disable();
    io_port_store_byte(0x40, (uint8_t)(port40_out_shadow &= 0xef));
    crit_exit_keep_ix();
    if (((dtmf_event_flags |= arg)) & 3)
        dtmf_sess_active_flag = 0;
    task_evt_clear_locked(0x17);
    task_clear_flags_lo4_all(0x17);
}

void dtmf_sess_reset_state(uint8_t flags)
{
    uint8_t mode;

    dtmf_event_line_poll_cnt = 0;
    dtmf_event_line_state = 0;
    if (flags & 1) mode = 1; else mode = aab7_mode;

    switch (mode) {
    case 0:
        dtmf_sess_active_flag = 0;
        irq_disable(); io_port_store_byte(0x40, port40_out_shadow &= 0xEF); __ei_keep();
        break;
    case 1:
    case 3:
        dtmf_sess_active_flag = 1;
        if (!(flags & 2)) {
            irq_disable(); io_port_store_byte(0x40, port40_out_shadow |= 0x10); __ei_keep();
        }
        break;
    case 2:
        dtmf_sess_active_flag = 1;
        irq_disable(); io_port_store_byte(0x40, port40_out_shadow &= 0xEF); __ei_keep();
        break;
    default:
        error_report(0x53);
        error_report(0x3034);
        dtmf_sess_active_flag = 0;
        irq_disable(); io_port_store_byte(0x40, port40_out_shadow &= 0xEF); __ei_keep();
        break;
    }
}

void dtmf_sess_event_flags_hdlr(uint8_t f)
{
    uint8_t acc;

    if (f & 2) {
        if (!(dtmf_event_flags & 5)) {
            dtmf_sess_reset_state(0);
            if (f & 8) task_set_flags(0x17, 1, 100);
            else       task_signal(0x17, 0x80);
        } else {
            dtmf_event_flags &= 0xFD;
        }
    }
    if (f & 1)       acc = 0;
    else if (f & 4)  acc = 1;
    else             return;

    if (f & 8) { task_set_flags(0x17, 1, 100); acc |= 2; }
    else       task_signal(0x17, 0x80);
    dtmf_sess_reset_state(acc);
}

uint16_t dtmf_event_handler(uint8_t unused)
{
    if (event_grp0.b.ctl_events & 1) {
        dtmf_event_line_poll_cnt = 0; dtmf_event_line_state = 0; dtmf_event_code = 0; dtmf_event_flags = 0;
        task_set_flags(0x17, 2, 0x14);
    }
    if (event_grp0.b.ctl_events & 2)
        dtmf_sess_reset_state(0);

    if (event_grp23.w & 0x80) {
        dtmf_event_flags = 0;
        if (dtmf_event_code == 1 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
            task_signal(9, 0x100);
    }
    switch (dtmf_event_code) {
    case 0:
        if (event_grp23.w & 0x10) {
            if (!(dtmf_event_flags & 7) && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
                task_signal(9, 0x100);
            dtmf_event_code = 1;
        }
        break;
    case 1:
        if (event_grp23.w & 0x40) {
            if (!(dtmf_event_flags & 7) && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
                task_signal(9, 0x200);
            dtmf_event_code = 0;
        }
        break;
    default:
        dtmf_event_line_poll_cnt = 0; dtmf_event_line_state = 0; dtmf_event_code = 0;
        error_report(0x53);
        error_report(0x2030);
        break;
    }
    return 0;
}
