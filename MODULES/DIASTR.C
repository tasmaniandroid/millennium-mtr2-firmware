/* DIASTR.C -- Dial-string engine: start/abort/end states and state machine.
 * Window 51, logical 5000-5BA6; 16 C function(s).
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
#include "DIALTYPE.H"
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
#include "CALL.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "DIASTR.H"
#include "DIGPACK.H"
#include "DTMEVT.H"
#include "EVTFLAG.H"
#include "KIPC.H"
#include "KTIME.H"
#include "LINEND.H"
#include "SIONCC1.H"
#include "TMRSLOT.H"
/* prototypes from HEAPTONE.H, LINCTL.H, MDMREG.H, PERTXQ.H, SIODRV1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t line_timeout_200tick_check(uint8_t flags);
extern void modem_opt_write(void);   /* hand asm, ASM/MDMREG_3.ASI */
extern void modem_pulse_reg1(void);   /* hand asm, ASM/MDMREG.ASI */
extern void modem_set_receive(void);   /* hand asm, ASM/MDMREG_5.ASI */
extern void modem_set_transmit(void);   /* hand asm, ASM/MDMREG_7.ASI */
extern void modem_set_tx_var_b(void);   /* hand asm, ASM/MDMREG_8.ASI */
extern void modem_write_cr1_08_cr0_1b(void);   /* hand asm, ASM/MDMREG_6.ASI */
extern void modem_write_cr3_80(void);   /* hand asm, ASM/MDMRE_15.ASI */
extern void p40_set_bits_0_1_2(void);
extern void port40_clear_bits_0_2(void);
extern void slot_disarm(uint8_t idx);
extern void tone_seq_stop(void);   /* hand asm, RESIDENT/HEAPTONE.ASM */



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
extern void asci1_configure(uint16_t a);
extern uint8_t call_tone_state_b_set_flag();
extern void error_report(uint16_t code);
extern void *memset_alt(void *dst, uint8_t val, uint16_t len);
extern void modem_regs_init_full(void);
extern void modem_set_mode_5b(void);
extern void modem_set_tx_var_c(void);
extern void modem_write_cr1_08_cr0_5b(void);
extern void modem_write_cr3_00(void);
extern void modem_write_cr4_05(void);
extern void modem_write_cr4_0d(void);
extern void slot_arm(uint16_t a, uint16_t b, uint16_t c);
extern int  strlen();   /* K&R: this module's ROM code passes default-promoted arguments */
extern int strncat(char *d, const char *s, int n);

/* ---- functions defined in this module ---- */
uint8_t dialstr_start(dial_ctx_t *ctx, const uint8_t *number);
uint8_t dialstr_get_state(void);
void dialstr_clear_state(void);
uint8_t dialstr_abort_starting(void);
uint8_t dialstr_end_state3(void);
uint8_t dialstr_end_any(void);
uint16_t dialstr_state_machine(void);
uint8_t dialstr_answer_detect_check(void);
uint8_t dialstr_sm_chk(void);
void dialstr_select_variant(const uint8_t *number);
void dialstr_prefix_append_variant(const uint8_t *number);
void dialstr_prefix_load_simple(const uint8_t *number);
void dialstr_begin_rst_snap_ledger(const uint8_t *number);
void dtmf_sess_full_teardown(void);
void dtmf_sess_tdown_sig_nvram(void);
void dialstr_set_state(uint8_t v);

uint8_t dialstr_start(dial_ctx_t *ctx, const uint8_t *number)
{
    uint8_t ret = 0;

    if (dial_string_state == 0) {
        sm_cba5_dial_ctx.p = ctx;
        if ((dla_handoff_flags & 3) == 0 && call_state != 0x0F) {
            dialstr_begin_rst_snap_ledger(number);
            ret = 1;
        }
        dialstr_start_flag = 0;
    } else {
        error_report(0x49);
        error_report(0x2030);
        craft_op_msg_index = 0x0A;
    }
    return ret;
}

uint8_t dialstr_get_state(void) { return dial_string_state; }

void dialstr_clear_state(void) { dial_string_step = 0; dial_string_state = 0; }

uint8_t dialstr_abort_starting(void)
{
    if (dial_string_state == 1 || dial_string_state == 2) {
        task_flags_reset_clr_slots(0x28);
        timer_cancel(0x28, 0x10, 0xc000);
        dtmf_sess_full_teardown();
        dial_string_step = 0;
        dialstr_set_state(0);
        return 1;
    }
    return 0;
}

uint8_t dialstr_end_state3(void)
{
    if (dial_string_state == 3) {
        dtmf_sess_full_teardown();
        task_flags_reset_clr_slots(0x28);
        dialstr_clear_state();
        return 1;
    }
    return 0;
}

uint8_t dialstr_end_any(void)
{
    if (dial_string_state != 0) {
        task_flags_reset_clr_slots(0x28);
        timer_cancel(0x28, 0x10, 0xc000);
        dtmf_sess_full_teardown();
        dialstr_clear_state();
    }
    return 1;
}

uint16_t dialstr_state_machine(void)
{
    uint16_t t;

    if ((event_grp0.b.ctl_events & 2) != 0 && dial_string_step != 2) {
        if (dial_string_step == 7 || tick_elapsed(line_call_step_tick) > 500)
            craft_op_msg_index = 6;
        else
            craft_op_msg_index = 5;
        dtmf_sess_tdown_sig_nvram();
    } else {
        switch (dial_string_step) {
        case 0:
            if (dla_handoff_status != 0) {
                task_or_byte6(0x28, 2);
                break;
            }
            if ((event_grp23.w & 0x8000) != 0 || (event_grp0.b.ctl_events & 4) != 0 || (event_grp0.b.line_call_status_flags & 2) != 0) {
                task_clear_byte6(0x28, 2);
                if (line_timeout_200tick_check(0x40) == 0)
                    break;
                modem_pulse_reg1();
                p40_set_bits_0_1_2();
                dla_handoff_status = 1;
                task_set_flags_cur(1, sm_cba5_dial_ctx.sm_rec->prof->t_seize);
                slot_armed_mask = 0;
                dial_string_step = 1;
                break;
            }
            error_report(0x49);
            error_report(0x2030);
            craft_op_msg_index = 10;
            dtmf_sess_tdown_sig_nvram();
            break;
        case 1:
            if ((event_grp0.b.ctl_events & 1) != 0) {
                modem_regs_init_full();
                slot_arm(0, 2, 0);
                task_set_flags_cur(2, 600);
                dial_string_step = 2;
            }
            break;
        case 2:
            if ((event_grp23.w & 1) != 0) {
                task_set_flags_cur(1, sm_cba5_dial_ctx.sm_rec->prof->t_settle);
                break;
            }
            if ((event_grp0.b.ctl_events & 2) != 0 || (event_grp23.w & 2) != 0) {
                craft_op_msg_index = 1;
                dtmf_sess_tdown_sig_nvram();
                if (line_call_step_retry_limit != 0 && craft_session_active == 1) {
                    line_call_step_counter++;
                    if (line_call_step_counter >= line_call_step_retry_limit)
                        event_flag_update(0x22, 1, 0);
                }
                break;
            }
            if ((event_grp0.b.ctl_events & 1) != 0) {
                if (line_call_step_retry_limit != 0 && craft_session_active == 1)
                    line_call_step_counter = 0;
                call_tone_state_b_set_flag(dial_prefix_work_buf);
                task_or_byte6(0x28, 4);
                slot_disarm(0xff);
                dial_string_step = 3;
            }
            break;
        case 3:
            if ((event_grp0.b.line_call_status_flags & 4) != 0) {
                task_clear_byte6(0x28, 4);
                slot_arm(0, 2, 1);
                slot_arm(5, 0x10, 3);
                slot_tab[5].cfg6 = sm_cba5_dial_ctx.sm_rec->seq_0d[1];   /* slot_tab[5]: dial-string sequence bytes */
                slot_tab[5].cfg7 = sm_cba5_dial_ctx.sm_rec->seq_0d[2];   /* slot_tab[5]: dial-string sequence bytes */
                if (sm_cba5_dial_ctx.sm_rec->mode == 1)
                    slot_arm(1, 4, 2);
                task_set_flags_cur(2, sm_cba5_dial_ctx.sm_rec->pause_ticks);
                if ((sm_cba5_dial_ctx.sm_rec->prof->flags_22 & 4) != 0)
                    slot_arm(2, 0x28, 3);
                dialstr_set_state(2);
                dial_string_step = 5;
            }
            break;
        case 5:
            if ((event_grp23.w & 1) != 0) {
                if ((sm_cba5_dial_ctx.sm_rec->prof->flags_22 & 4) == 0 && dialstr_sm_chk() != 0)
                    break;
                if (dialstr_answer_detect_check() != 0) {
                    task_clear_flags(0x28, 2);
                    break;
                }
                if ((event_grp23.w & 0x100) != 0) {
                    task_set_flags_cur(1, sm_cba5_dial_ctx.sm_rec->prof->t_dial);
                    line_call_retry_count = 0;
                    dial_string_step = 6;
                }
            }
            break;
        case 6:
            if ((event_grp23.w & 1) != 0) {
                if (dialstr_sm_chk() != 0)
                    break;
                if (dialstr_answer_detect_check() != 0)
                    break;
            }
            if ((event_grp0.b.ctl_events & 1) != 0) {
                if (line_call_retry_count >= cfg_call_retry_limit) {
                    craft_op_msg_index = 2;
                    dtmf_sess_tdown_sig_nvram();
                    break;
                }
                if (sm_cba5_dial_ctx.sm_rec->mode == 1)
                    modem_opt_write();
                dial_string_step = 7;
            }
            if ((event_grp23.w & 0x100) != 0 && (event_grp23.w & 3) != 0)
                line_call_step_tick = tick_get();
            line_call_retry_count++;
            break;
        case 7:
            if ((event_grp23.w & 1) != 0) {
                if (dialstr_sm_chk() != 0)
                    break;
                if (dialstr_answer_detect_check() != 0)
                    break;
            }
            if ((event_grp23.w & 0x103) != 0)
                line_call_step_tick = tick_get();
            break;
        case 8:
            if ((event_grp0.b.ctl_events & 1) != 0) {
                if (sm_cba5_dial_ctx.sm_rec->mode != 4) {
                    modem_set_transmit();
                    modem_opt_write();
                    slot_disarm(0xff);
                    slot_arm(2, 0x28, 3);
                }
                dial_string_step = 10;
            }
            break;
        case 0x17:
            if ((event_grp0.b.ctl_events & 1) != 0) {
                modem_write_cr1_08_cr0_1b();
                slot_disarm(0xff);
                slot_arm(2, 0x28, 3);
                dial_string_step = 10;
            }
            break;
        case 9:
            error_report(0x49);
            error_report(0x2030);
            slot_disarm(0xff);
            slot_arm(2, 0x28, 3);
            dial_string_step = 10;
            break;
        case 10:
            if ((event_grp23.w & 1) != 0) {
                if (sm_cba5_dial_ctx.sm_rec->mode == 4) {
                    if ((event_grp23.w & 0x2000) == 0)
                        break;
                    slot_disarm(0xff);
                    slot_arm(3, 8, 4);
                    dial_string_step = 11;
                    task_set_flags_cur(1, 0x2d);
                    task_clear_flags(0x28, 2);
                    break;
                }
                if ((event_grp23.w & 0x400) == 0)
                    break;
                if (sm_cba5_dial_ctx.sm_rec->mode == 4)
                    break;
                slot_disarm(0xff);
                slot_arm(2, 8, 4);
                dial_string_step = 11;
                t = sm_cba5_dial_ctx.sm_rec->prof->t_connect;
                task_set_flags_cur(1, t);
                task_clear_flags(0x28, 2);
            }
            break;
        case 11:
            if (sm_cba5_dial_ctx.sm_rec->mode != 2 && (event_grp23.w & 2) != 0) {
                task_clear_flags(0x28, 1);
                craft_op_msg_index = 3;
                dtmf_sess_tdown_sig_nvram();
                break;
            }
            if ((event_grp0.b.ctl_events & 1) == 0)
                break;
            if (sm_cba5_dial_ctx.sm_rec->mode != 4) {
                task_signal(sm_cba5_dial_ctx.sm_rec->reply_task, sm_cba5_dial_ctx.sm_rec->reply_mask);
                modem_write_cr4_05();
                modem_write_cr1_08_cr0_1b();
                modem_write_cr0_1b_cr3_00();
                dial_string_step = 12;
                dialstr_set_state(3);
                asci1_configure(sm_cba5_dial_ctx.sm_rec->asci_cfg);
            } else {
                modem_set_tx_var_b();
                dial_string_step = 0x11;
                slot_arm(4, 0x40, 3);
                slot_tab[4].cfg6 = sm_cba5_dial_ctx.sm_rec->tx_10[1];   /* slot_tab[4]: dial-string tx bytes */
                slot_tab[4].cfg7 = sm_cba5_dial_ctx.sm_rec->tx_10[2];   /* slot_tab[4]: dial-string tx bytes */
                task_set_flags_cur(1, 0xb);
            }
            break;
        case 12:
            if (sm_cba5_dial_ctx.sm_rec->mode == 2)
                break;
            if ((event_grp23.w & 2) == 0)
                break;
            craft_op_msg_index = 3;
            asci1_b03_tx_abort = 1;
            dtmf_sess_tdown_sig_nvram();
            break;
        case 0x11:
            if ((event_grp23.w & 0x1000) != 0) {
                modem_set_tx_var_c();
                dial_string_step = 0x13;
                task_set_flags_cur(1, 500);
                break;
            }
            if ((event_grp0.b.ctl_events & 1) != 0) {
                modem_set_tx_var_c();
                dial_string_step = 0x12;
                task_set_flags_cur(1, 1000);
            }
            break;
        case 0x12:
            if ((event_grp23.w & 0x1000) != 0) {
                modem_set_tx_var_c();
                dial_string_step = 0x13;
                task_set_flags_cur(1, 1000);
            } else if ((event_grp0.b.ctl_events & 1) != 0) {
                asci1_b03_tx_abort = 1;
                dtmf_sess_tdown_sig_nvram();
            }
        case 0x13:
            if ((event_grp23.w & 2) != 0) {
                modem_write_cr4_05();
                task_set_flags_cur(1, 0x2d);
                dial_string_step = 0x14;
                break;
            }
            if ((event_grp0.b.ctl_events & 1) != 0) {
                asci1_b03_tx_abort = 1;
                dtmf_sess_tdown_sig_nvram();
            }
            break;
        case 0x14:
            if ((event_grp0.b.ctl_events & 1) != 0) {
                modem_write_cr4_0d();
                dial_string_step = 0x15;
                task_set_flags_cur(1, 0xf);
                slot_arm(3, 8, 4);
            }
            break;
        case 0x15:
            if ((event_grp0.b.ctl_events & 1) != 0) {
                modem_set_mode_5b();
                task_set_flags_cur(1, 0x14);
                dial_string_step = 0x16;
            }
            break;
        case 0x16:
            if ((event_grp0.b.ctl_events & 1) != 0) {
                modem_write_cr1_08_cr0_5b();
                dial_string_step = 12;
                slot_arm(3, 8, 4);
                task_signal(sm_cba5_dial_ctx.sm_rec->reply_task, sm_cba5_dial_ctx.sm_rec->reply_mask);
                dialstr_set_state(3);
                task_clear_flags(0x28, 1);
                modem_write_cr3_00();
                asci1_configure(sm_cba5_dial_ctx.sm_rec->asci_cfg);
            }
            break;
        default:
            error_report(0x49);
            error_report(0x2030);
            break;
        }
    }
    return 0;
}

uint8_t dialstr_answer_detect_check(void)
{
    if ((event_grp23.w & 0x400) != 0 && sm_cba5_dial_ctx.sm_rec->mode != 4) {
        slot_disarm(0xff);
        modem_opt_write();
        modem_write_cr1_08_cr0_1b();
        slot_arm(2, 8, 4);
        dial_string_step = 11;
        task_clear_flags(0x28, 2);
        task_set_flags_cur(1, sm_cba5_dial_ctx.sm_rec->prof->t_connect);
        return 1;
    }
    if ((event_grp23.w & 0x2000) != 0) {
        if (sm_cba5_dial_ctx.sm_rec->mode == 4) {
            dial_string_step = 11;
            task_set_flags_cur(1, 0x2d);
            task_clear_flags(0x28, 2);
            return 1;
        }
        slot_disarm(0);
        modem_opt_write();
        task_set_flags_cur(1, 0x2e);
        dial_string_step = 8;
        return 1;
    }
    return 0;
}

uint8_t dialstr_sm_chk(void)
{
    if ((event_grp23.w & 0x200) != 0) {
        slot_disarm(0);
        task_set_flags_cur(1, sm_cba5_dial_ctx.sm_rec->prof->unk_08);
        dial_string_step = 8;
        return 1;
    }
    return 0;
}

void dialstr_select_variant(const uint8_t *number)
{
    if (dial_select_flags & 1) dialstr_prefix_append_variant(number);  /* ROM order: bit-set branch first (jr z to else) */
    else              dialstr_prefix_load_simple(number);
}

void dialstr_prefix_append_variant(const uint8_t *number)
{
    uint8_t n = 0;
    uint8_t tmp[12];
    memset_alt(tmp, 0, 12);
    memset_alt(dial_prefix_work_buf, 0, 0x18);
    if (ncc_busy_flag_970b) nibble_unpack(dial_prefix_b_packed, dial_prefix_work_buf, 8);
    else           nibble_unpack(dial_prefix_a_packed, dial_prefix_work_buf, 8);
    nibble_unpack(number, tmp, 12);
    n = (uint8_t)strlen(tmp);
    strncat((char *)dial_prefix_work_buf, (const char *)tmp, n);
}

void dialstr_prefix_load_simple(const uint8_t *number)
{
    memset_alt(dial_prefix_work_buf, 0, 0x18);                      /* call 1239 */
    nibble_unpack(number, dial_prefix_work_buf, 0x14);            /* call 42a0, result discarded (ROM returns void) */
}

void dialstr_begin_rst_snap_ledger(const uint8_t *number)
{
    dialstr_set_state(1);
    dla_handoff_flags |= 2;
    dialstr_select_variant(number);
    asci1_set_rate_cfg(1);
    task_signal(0x28, 0x8000);
    dtmf_event_flags_update(2);
    provision_param_9879 = ledger_aaca.b.lo;
    tone_param_9878 = ledger_aaca.v1.ledger_aacb.b.lo;
}

void dtmf_sess_full_teardown(void)
{
    slot_disarm(0xFF);
    tone_seq_stop();
    modem_set_receive();                          /* resident 45f4 -> modem 638a */
    modem_write_cr3_80();                          /* resident 4630 -> modem 6412 */
    port40_clear_bits_0_2();
    asci1_b03_tx_abort = 1;
    uart1_idle_handlers_on_reset();
    asci1_set_rate_cfg(0);
    dla_handoff_status = 0;
    line_timeout_200tick_check(0x80);
    dtmf_sess_event_flags_hdlr(10);
    dla_handoff_flags &= 0xFD;
    task_evt_clear_locked(0x28);
}

void dtmf_sess_tdown_sig_nvram(void)
{
    task_signal(((uint8_t *)sm_cba5_dial_ctx.p)[3], *(uint16_t *)((uint8_t *)sm_cba5_dial_ctx.p + 4));
    dtmf_sess_full_teardown();
    task_flags_reset_clr_slots(0x28);
    timer_cancel(0x28, 0x10, 0xc000);
    dial_string_step = 0;
    dialstr_set_state(0);
}

void dialstr_set_state(uint8_t v) { dial_string_state = v; }
