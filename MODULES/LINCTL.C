/* LINCTL.C -- Line control via port 40 bit set/clear, line relay sequences.
 * Window 1b, logical 5000-5741; 14 C function(s).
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
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "AUXDEV.H"
#include "KTIME.H"
#include "LINCTL.H"
#include "PERTXQ.H"
/* prototypes from KIPC.H, MDMREG.H, SIOCSIO.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void sig929d_clear_bits(uint16_t, uint16_t);   /* hand asm, ASM/SIOCSIO.ASI */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags_cur(uint8_t timer, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */





#define OUT (*(uint32_t *)out)




/* ---- functions this module calls ---- */
extern void __di();
extern void __ei_keep();
extern void evt_bcast_pending_set(uint16_t);
extern void modem_regs_init_full(void);
extern void sig929d_set_bits(uint16_t, uint16_t);

/* ---- functions defined in this module ---- */
void p40_set_bits_0_1_2(void);
void port40_clear_bits_0_2(void);
void p40_clear_bits_0_1_sync_p43(void);
void port40_set_bits_0_1(void);
void p40_set_bit0_clear_bit2(void);
void p40_clear_bit0_clear_bit2(void);
uint16_t line_relay_seq_9129_release(uint16_t unused);
uint16_t line_relay_seq_912a_engage(uint16_t unused);
void line_relay_seq_912a_bits_0_2(void);
uint16_t line_relay_seq_9128_release(uint16_t unused);
void line_relay_seq_clear_bits12(void);
void slot_arm(uint8_t a, uint8_t b, uint8_t c);
void slot_disarm(uint8_t idx);
uint8_t line_timeout_200tick_check(uint8_t flags);

/* slot_bit_tbl @ 1b:5000-5006: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t slot_bit_tbl[6] = { 0x01, 0x02, 0x04, 0x08, 0x10, 0x20 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void p40_set_bits_0_1_2(void)
{
    __di();
    modem_regs_init_full();
    /* OUT (0x40), shadow|=7 -- the |= result stays in A across the store (no reload) */
    outp(0x40, port40_out_shadow |= 0x07);
    __ei_keep();
}

/* port40_clear_bits_0_2: a port40 routine between p40 routines -- the ROM places it here (link order kept) */

void port40_clear_bits_0_2(void)
{
    __di();
    /* fold the mask into the OUT so the masked value (left in A) is reused -- the ROM does not
       reload shadow from 0x8002 between the store and the OUT. */
    outp(0x40, port40_out_shadow &= 0xfa);
    __ei_keep();
}

/* p40_clear_bits_0_1_sync_p43: a p40 routine between port40 routines -- the ROM places it here (link order kept) */

void p40_clear_bits_0_1_sync_p43(void)
{
    __di();
    outp(0x40, port40_out_shadow &= 0xfc);
    if (ui_dial_flag0_test())
        outp(0x43, ctrl43_out_shadow |= 0x80);
    __ei_keep();
}

/* port40_set_bits_0_1: a port40 routine between p40 routines -- the ROM places it here (link order kept) */

void port40_set_bits_0_1(void)
{
    __di();
    outp(0x40, port40_out_shadow |= 0x03);
    __ei_keep();
}

void p40_set_bit0_clear_bit2(void)
{
    irq_disable();
    port40_out_shadow |= 0x01;
    port40_out_shadow &= (uint8_t)~0x04;
    outp(0x40, port40_out_shadow);
    __ei_keep();
}

void p40_clear_bit0_clear_bit2(void)
{
    irq_disable();
    port40_out_shadow &= (uint8_t)~0x01;
    port40_out_shadow &= (uint8_t)~0x04;
    outp(0x40, port40_out_shadow);
    __ei_keep();
}

uint16_t line_relay_seq_9129_release(uint16_t unused)
{
    if (event_grp23.w & 1) {
        line_relay_seq_state_9129 = 1;
        task_block(0x0e);
        sig929d_set_bits(0x0d, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_9129) {
    case 1:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            p40_clear_bits_0_1_sync_p43();
            dla_handoff_status = 4;
            line_relay_seq_state_9129 = 2;
        } else {
            error_report(0x2048);
            break;
        }
        port40_clear_bits_0_2();
        task_set_flags_cur(1, 2);
        line_relay_seq_state_9129 = 3;
        break;
    case 3:
        if (event_grp0.b.ctl_events & 1) {
            evt_bcast_pending_set(2);
            sig929d_clear_bits(0x0d, 0x20);
            task_flags_mask_sig_wrap(0x0e);
            line_relay_seq_state_9129 = 0;
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(0x0d, 0x20);
        task_flags_mask_sig_wrap(0x0e);
        line_relay_seq_state_9129 = 0;
        break;
    }
done:
    return 0;
}

uint16_t line_relay_seq_912a_engage(uint16_t unused)
{
    if (aux_dev_ready_test()) {
        if (call_state == 0x0d || call_state == 0x0b || call_state == 0x16 || call_state == 9) {
            if (craft_session_active == 1) {
                line_relay_seq_912a_bits_0_2();
                return 0;
            }
        }
    }
    if (event_grp23.w & 1) {
        line_relay_seq_state_912a = 1;
        sig929d_set_bits(0x0e, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_912a) {
    case 1:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            p40_set_bits_0_1_2();
            line_relay_seq_state_912a = 2;
        } else {
            error_report(0x2048);
            break;
        }
        port40_set_bits_0_1();
        line_relay_seq_state_912a = 3;
        port40_clear_bits_0_2();
        task_set_flags_cur(1, 2);
        line_relay_seq_state_912a = 4;
        break;
    case 4:
        if (event_grp0.b.ctl_events & 1) {
            dla_handoff_status = 0;
            line_timeout_200tick_check(0x80);
            evt_bcast_pending_set(2);
            sig929d_clear_bits(0x0e, 0x20);
            line_relay_seq_state_912a = 0;
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(0x0e, 0x20);
        line_relay_seq_state_912a = 0;
        break;
    }
done:
    return 0;
}

void line_relay_seq_912a_bits_0_2(void)
{
    if (event_grp23.w & 1) {
        line_relay_seq_state_912a = 0;
        task_block(0x0d);
        sig929d_set_bits(0x0e, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_912a) {
    case 0:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            __di();
            port40_out_shadow |= 5;
            outp(0x40, port40_out_shadow);
            crit_exit_keep_ix();
            task_set_flags_cur(1, 4);
            line_relay_seq_state_912a = 2;
        } else {
            error_report(0x2048);
        }
        break;
    case 1:
        if (event_grp0.b.ctl_events & 1) {
            evt_bcast_pending_set(2);
            task_flags_mask_sig_wrap(0x0d);
            sig929d_clear_bits(0x0e, 0x20);
            line_relay_seq_state_912a = 0;
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            __di();
            outp(0x40, port40_out_shadow |= 2);
            crit_exit_keep_ix();
            line_relay_seq_state_912a = 1;
            task_set_flags_cur(1, 4);
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(0x0e, 0x20);
        task_flags_mask_sig_wrap(0x0d);
        line_relay_seq_state_912a = 0;
        break;
    }
done:
    return;
}

uint16_t line_relay_seq_9128_release(uint16_t unused)
{
    if (aux_dev_ready_test()) {
        if (call_state == 0x0d || call_state == 0x0b || call_state == 0x16 || call_state == 9) {
            if (craft_session_active == 1) {
                line_relay_seq_clear_bits12();
                return 0;
            }
        }
    }
    if (aux_dev_ready_test()) {
        if (call_state == 0x16)
            call_msg_len_posted_latch = 1;
    }
    if (event_grp23.w & 1) {
        line_relay_seq_state_9128 = 1;
        task_block(0x0e);
        sig929d_set_bits(0x0f, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_9128) {
    case 1:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            p40_clear_bits_0_1_sync_p43();
            dla_handoff_status = 4;
            if (call_state == 0x10 && call_cfg_flag_aab8)
                task_set_flags_cur(1, 0x14);
            else
                task_set_flags_cur(1, 2);
            line_relay_seq_state_9128 = 2;
        } else {
            error_report(0x2048);
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            evt_bcast_pending_set(2);
            sig929d_clear_bits(0x0f, 0x20);
            task_flags_mask_sig_wrap(0x0e);
            line_relay_seq_state_9128 = 0;
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(0x0f, 0x20);
        task_flags_mask_sig_wrap(0x0e);
        line_relay_seq_state_9128 = 0;
        break;
    }
done:
    return 0;
}

void line_relay_seq_clear_bits12(void)
{
    if (event_grp23.w & 1) {
        line_relay_seq_state_9128 = 0;
        task_block(0x0e);
        sig929d_set_bits(0x0f, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_9128) {
    case 0:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            __di();
            outp(0x40, port40_out_shadow &= 0xfd);
            crit_exit_keep_ix();
            task_set_flags_cur(1, 2);
            dla_handoff_status = 4;
            line_relay_seq_state_9128 = 1;
        } else {
            error_report(0x2048);
        }
        break;
    case 1:
        if (event_grp0.b.ctl_events & 1) {
            __di();
            port40_out_shadow &= 0xfb;
            outp(0x40, port40_out_shadow);
            crit_exit_keep_ix();
            line_relay_seq_state_9128 = 2;
            task_set_flags_cur(1, 2);
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            evt_bcast_pending_set(2);
            sig929d_clear_bits(0x0f, 0x20);
            task_flags_mask_sig_wrap(0x0e);
            line_relay_seq_state_9128 = 0;
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(0x0f, 0x20);
        task_flags_mask_sig_wrap(0x0e);
        line_relay_seq_state_9128 = 0;
        break;
    }
done:
    return;
}

void slot_arm(uint8_t a, uint8_t b, uint8_t c)
{
    /* no locals: every slot_tab[a] / slot_cfg_b9b1[c] is re-indexed, as in the ROM */
    slot_tab[a].type = slot_tab[a].cfg5 = slot_cfg_b9b1[c][0];
    if (c == 4)
        slot_tab[a].flag = 1;    /* c == 4 is a special config [inferred meaning] */
    else
        slot_tab[a].flag = 0;
    slot_tab[a].arg = b;
    slot_tab[a].zero3 = 0;
    slot_tab[a].cfg6 = slot_cfg_b9b1[c][1];
    slot_tab[a].zero4 = 0;
    slot_tab[a].cfg7 = slot_cfg_b9b1[c][2];
    line_slot_arm_tick = task_event_handle_c00f;
    slot_armed_mask |= slot_bit_tbl[a];
    slot_any_armed_flag = 1;
}

void slot_disarm(uint8_t idx)
{
    if (idx == 0xff) {
        slot_armed_mask = 0;
        slot_any_armed_flag = 0;
    } else {
        /* fold the mask into the test so the masked value in A is reused, not reloaded from 0x923a */
        if ((slot_armed_mask &= (uint8_t)~slot_bit_tbl[idx]) == 0)
            slot_any_armed_flag = 0;
    }
}

uint8_t line_timeout_200tick_check(uint8_t flags)
{
    uint16_t el;
    if (flags & 0x80)
        line_timeout_tick_ref = tick_get();
    if (flags & 0x40) {
        if ((el = tick_elapsed(line_timeout_tick_ref)) >= 200)
            return 1;
        task_set_flags_cur(3, (uint16_t)(200 - el));   /* 0629(3, remaining) [role inferred] */
    }
    return 0;
}
