/* HWPORTC3.C -- Port C3 bit control, card async session events, PRT1 start/reload, task block wait.
 * Window 4e, logical 731E-7580; 8 C function(s).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
TCR	.equ	010h
#endasm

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
#include "PCHANST.H"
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
#include "HW.H"
#include "KERNEL.H"
#include "PCHAN.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "Z180.H"


#include <STRING.H>


#include "CPUZ180.H"
#include "CMDTAB.H"
#include "HWPORTC3.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "PCHBMAIN.H"
/* prototypes from BUFRING.H, EVTLOG.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */





















/* ---- functions this module calls ---- */
extern void __ei_keep(void);
extern void desc_pool_release(uint8_t cls, uint32_t *p);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, void *d);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void io_port_store_byte();
extern void pchan_b_close_link(void);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void task_clear_flags_lo4_all();
extern void task_set_flags_alt2();
extern void task_set_flags_alt(uint16_t a, uint16_t b, uint16_t c);

/* ---- functions defined in this module ---- */
uint16_t card_async_sess_event_hdlr(uint16_t unused);
void portc3_clear_bit3(void);
void portc3_set_bit3(void);
void portc3_release_signal_task(void);
void portc3_release_seq(void);
void card_async_task27_notify(void);
void prt1_start_reload(void);
void prt1_stop(void);

uint16_t card_async_sess_event_hdlr(uint16_t unused)
{
    if (ui_screen_id == 1) {
        if (event_grp0.b.ctl_events & 1) {
            prt1_start_reload();
            if (call_dial_flags_aab9 & 4)
                dtmf_sess_active_flag = 0;
            irq_disable();
            card_c3_shadow |= 4;
            io_port_store_byte(0xc3, card_c3_shadow);
            crit_exit_keep_ix();
            card_async_event_flag = 1;
            portc3_clear_bit3();
            task_set_flags_alt2(0x27, 2, card_async_timeout_d);
            task_set_flags_alt2(0x27, 4, card_async_timeout_c);
        }
        if (event_grp0.b.ctl_events & 2) {
            portc3_set_bit3();
            task_set_flags_alt2(0x27, 3, card_async_timeout_e);
        }
        if (event_grp0.b.ctl_events & 4) {
            portc3_clear_bit3();
            task_set_flags_alt2(0x27, 2, card_async_timeout_d);
        }
        if (event_grp0.b.ctl_events & 8)
            portc3_release_signal_task();
    }
    return 0;
}

void portc3_clear_bit3(void)
{
    irq_disable();
    card_c3_shadow &= (uint8_t)~0x08;
    io_port_store_byte(0xc3, card_c3_shadow);
    __ei_keep();
}

void portc3_set_bit3(void)
{
    irq_disable();
    card_c3_shadow |= 0x08;
    io_port_store_byte(0xc3, card_c3_shadow);
    __ei_keep();
}

void portc3_release_signal_task(void)
{
    if (card_async_timeout_c > 0) {
        if (craft_session_active == 0 && ui_screen_id == 1) {
            if (aab7_mode == 0)
                dtmf_sess_active_flag = 0;
            else
                dtmf_sess_active_flag = 1;
            task_flags_mask_sig_wrap(0x17);
        }
        portc3_release_seq();
    }
}

void portc3_release_seq(void)
{
    task_clear_flags_lo4_all(0x27);
    portc3_set_bit3();
    prt1_stop();
    irq_disable();
    card_c3_shadow &= (uint8_t)~0x04;
    io_port_store_byte(0xc3, card_c3_shadow);
    __ei_keep();
}

void card_async_task27_notify(void)
{
    uint8_t a;
    if (card_async_timeout_c > 0) {
        a = lrec_cur_id_if_source_is_1();
        if (line_cfg_b1_get(a) != 0 || call_credit_snapshot.l > 0 || (call_dial_flags_aab9 & 8)) {
            if (call_input_wait_flag == 1)
                task_set_flags_alt(0x27, 1, card_task27_arg_b);
            else
                task_set_flags_alt(0x27, 1, card_task27_arg_a);
            if (call_dial_flags_aab9 & 4)
                task_block(0x17);
        }
    }
}

void prt1_start_reload(void)
{
    uint16_t r;
    uint16_t t;
    t = 7;
    t = t * 200;
    r = (uint16_t)(0x96000L / (long)t);
    out0(0x14, (uint8_t)r);
    out0(0x15, (uint8_t)(r >> 8));
    out0(0x16, (uint8_t)(r + 1));
    out0(0x17, (uint8_t)((r + 1) >> 8));
    out0(0x10, in0(0x10) | 0x22);
}

void prt1_stop(void)
{
    IO_AND(TCR, 0x1d);
}
