/* HWPORTC3.C -- Port C3 bit control, card async session events, PRT1 start/reload, task block wait.
 * 10 C function(s).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
TCR	.equ	010h
#endasm

#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "PCHANST.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "PCHAN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "Z180.H"

#include "CPUZ180.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXSTAGE.H"
#include "CMDTAB.H"
#include "DSCPOOL.H"
#include "HWPORTC3.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "PCHBMAIN.H"
/* prototypes from EVLOGPST.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */

struct sm_rec {                     /* *sm_cba5 */
    uint8_t  reply_task;    /* +0 */
    uint16_t reply_mask;    /* +1 */
    uint8_t  unk_03[3];
    uint8_t  mode;          /* +6 */
    uint8_t  unk_07;
    uint8_t  asci_cfg;      /* +8 */
    struct sm_cfg *prof;    /* +9 */
    uint16_t pause_ticks;   /* +0xb */
    uint8_t  seq_0d[3];     /* +0d  [1],[2] -> 926a/926b */
    uint8_t  tx_10[3];      /* +10  [1],[2] -> 9262/9263 */
};

/* ---- functions this module calls ---- */
extern void __ei_keep(void);
extern void desc_pool_release(uint8_t cls, uint32_t *p);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, void *d);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void pchan_b_close_link(void);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void task_clear_flags_lo4_all();
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);

/* ---- functions defined in this module ---- */
uint16_t card_async_sess_event_hdlr(uint16_t unused);
void portc3_clear_bit3(uint16_t ticks);
void portc3_set_bit3(uint16_t ticks);
void portc3_release_signal_task(void);
void portc3_release_seq(void);
void card_async_task27_notify(void);
void prt1_start_reload(uint16_t mult);
void prt1_stop(void);
void card_async_sess_stop(void);
void card_async_sess_start(uint16_t t_low, uint16_t t_total, uint16_t rate);

uint16_t card_async_sess_event_hdlr(uint16_t unused)
{
    if (ui_dial_flag0_test() && call_phase == 3) {
        if (event_grp23.w & 1)
            card_async_sess_start(3, 0x15, 10);
        if (event_grp0.b.ctl_events & 2)
            portc3_set_bit3(4);
        if (event_grp0.b.ctl_events & 4)
            portc3_clear_bit3(3);
        if (event_grp0.b.ctl_events & 8)
            portc3_release_signal_task();
    } else if (ui_screen_id == 1) {
        if (event_grp0.b.ctl_events & 1)
            card_async_sess_start(card_async_timeout_d, card_async_timeout_c, 7);
        if (event_grp0.b.ctl_events & 2)
            portc3_set_bit3(card_async_timeout_e);
        if (event_grp0.b.ctl_events & 4)
            portc3_clear_bit3(card_async_timeout_d);
        if (event_grp0.b.ctl_events & 8)
            portc3_release_signal_task();
    }
    return 0;
}

void portc3_clear_bit3(uint16_t ticks)
{
    irq_disable();
    card_c3_shadow &= (uint8_t)~0x08;
    out0(0xc3, card_c3_shadow);
    __ei_keep();
    task_set_flags(TASK_CARD_ASYNC_SESS, 2, ticks);
}

void portc3_set_bit3(uint16_t ticks)
{
    irq_disable();
    card_c3_shadow |= 0x08;
    out0(0xc3, card_c3_shadow);
    __ei_keep();
    if (ticks != 0)
        task_set_flags(TASK_CARD_ASYNC_SESS, 3, ticks);
}

void portc3_release_signal_task(void)
{
    if (card_async_timeout_c > 0) {
        if (craft_session_active == 0 && ui_screen_id == 1) {
            if (aab7_mode == 0)
                dtmf_sess_active_flag = 0;
            else
                dtmf_sess_active_flag = 1;
            task_flags_mask_sig_wrap(TASK_DTMF_EVENT);
        }
        portc3_release_seq();
    }
}

void portc3_release_seq(void)
{
    task_clear_flags_lo4_all(TASK_CARD_ASYNC_SESS);
    portc3_set_bit3(0);
    prt1_stop();
    irq_disable();
    card_c3_shadow &= (uint8_t)~0x04;
    out0(0xc3, card_c3_shadow);
    __ei_keep();
}

void card_async_task27_notify(void)
{
    uint8_t a;
    if (card_async_timeout_c > 0) {
        a = lrec_cur_id_if_source_is_1();
        if (line_cfg_b1_get(a) != 0 || call_credit_snapshot.l > 0 || (call_dial_flags_aab9 & 8)) {
            if (call_input_wait_flag == 1)
                task_set_flags(TASK_CARD_ASYNC_SESS, 1, card_task27_arg_b);
            else
                task_set_flags(TASK_CARD_ASYNC_SESS, 1, card_task27_arg_a);
            if (call_dial_flags_aab9 & 4)
                task_block(TASK_DTMF_EVENT);
        }
    }
}

void prt1_start_reload(uint16_t mult)
{
    uint16_t r;
    mult = mult * 200;
    r = (uint16_t)(0x96000L / (long)mult);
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

void card_async_sess_stop(void)
{
    task_clear_flags_lo4_all(TASK_CARD_ASYNC_SESS);
    portc3_release_signal_task();
}

void card_async_sess_start(uint16_t t_low, uint16_t t_total, uint16_t rate)
{
    prt1_start_reload(rate);
    if (call_dial_flags_aab9 & 4)
        dtmf_sess_active_flag = 0;
    irq_disable();
    card_c3_shadow |= 4;
    out0(0xc3, card_c3_shadow);
    __ei_keep();
    portc3_clear_bit3(t_low);
    task_set_flags(TASK_CARD_ASYNC_SESS, 4, t_total);
    card_async_event_flag = 1;
}
