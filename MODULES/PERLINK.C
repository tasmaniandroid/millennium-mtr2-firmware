/* PERLINK.C -- Peripheral link: reset, tx bytes, phase request push, coin enable table send.
 * Window 1e, logical 5000-6976; 23 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void stats_blk_accum_and_commit();
extern void stats_counter_add_by_index();
extern void b33_clear_8f9f_50da();
extern void call_wait_tmr_poll_tariff();
extern void stats_blk86a4_set_adj_sum();
extern void periph_task_a_start_tmr_4b();
extern void call_mode_chg_by_new_mode();
extern void call_event_entry_not_st12();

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
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "CDR.H"
#include "CRAFT.H"
#include "Z180.H"
#include "CALEVENT.H"
#include "CALMODCH.H"
#include "CALWTMR.H"
#include "CNUART.H"
#include "CRFMENU.H"
#include "EVTFLAG.H"
#include "HWBRDRET.H"
#include "KTIME.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "STABLOCK.H"
#include "TMRSLOT.H"
/* prototypes from BUFRING.H, KIPC.H, SIONCC1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void cur_task_clr_ev_bits_exit(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void io_port_store_byte(uint16_t port, uint8_t v);   /* hand asm, ASM/BUFRIN_5.ASI */
extern void task_clear_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flag40(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */







#define TASK_PERIPH  0x1b     /* keypad / peripheral link task          */






/* ---- functions this module calls ---- */

extern void __di(void);
extern uint8_t crc16_table_calc(uint16_t len, const uint8_t *data, uint8_t *out2);
extern void evt_bcast_pending_set(uint16_t a);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t periph_cmd_arg_dispatch_alt(uint8_t cmd);
extern uint16_t ring_has_room_u8(uint16_t a, uint8_t b);
extern uint16_t ringbuf_pop_byte(uint8_t *q);
extern void ringbuf_push_byte_stkarg(uint16_t a, uint8_t b);
extern void task_clear_evt_bits(uint16_t a, uint16_t b);
extern void task_or_flags4_locked(uint8_t task, uint16_t bits);
extern void task_set_flags_alt(uint16_t a, uint16_t b, uint16_t c);
extern void task_signal_alt(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void periph_link_reset(void);
uint8_t periph_tx_bytes(const uint8_t *p, uint8_t n);
void periph_cmd_arg_dispatch(uint8_t arg);
void periph_state_clear3(void);
uint8_t periph_phase_request_push(uint8_t arg);
uint8_t coin_enable_table_send_next(uint8_t c);
uint8_t periph_mask_test(uint8_t a, uint8_t b);
void coin_escrow_refund_seq_step(void);
uint8_t periph_cmd_start_by_bits(uint8_t bits);
uint8_t coin_escrow_collect_seq_step(void);
void periph_handshake_start(uint8_t n);
void periph_coin_event(uint8_t arg);
uint8_t coin_fault_debounce(uint8_t frame_status);
uint8_t periph_sub_handshake(uint8_t cmd);
void periph_timer_post_and_arm(uint16_t code);
uint8_t periph_frame_buf_push(uint8_t limit, uint8_t val);
void periph_rx_cmd_dispatch(void);
void periph_handshake_reset_evt(void);
void periph_link_phase_dispatch(void);
int periph_poll_main_handler(int unused);
void periph_rx_cmd_done_handler(void);
void coin_accept_mode_update(void);
void periph_charge_credit_update(void);

void periph_link_reset(void)
{
    memset(&periph_status_bits, 0, 0x0b);
    periph_handshake_retry_count = 0;
    periph_sub_state  = 0;
    periph_retry_loop_count  = 0;
    periph_mode_flag  = 0;
    periph_hw_busy_flag    = 0;
    if (stats_commit_state > 4)
        stats_commit_state = 0;
    periph_link_phase = 0;
}

uint8_t periph_tx_bytes(const uint8_t *p, uint8_t n)
{
    if (*p == 'a' && (call_input_mode == 2 || call_input_mode == 1))
        return 3;
    if (ring_has_room_u8(0x8ffb, n) == 0xff) {
        error_report(0x204c);
        return 1;
    }
    while (n-- > 0)
        ringbuf_push_byte_stkarg(0x8ffb, *p++);
    __di();
    coin_uart_tx_irq_enable();
    crit_exit_keep_ix();
    return 2;
}

void periph_cmd_arg_dispatch(uint8_t arg)
{
    if (arg == 0x67 || arg == 0x72)
        task_set_flags_alt(0x1b, 3, 0xfa);
    else if (arg == 0x7a)
        periph_mode_flag = 0;
    else if (arg == 0x61)
        periph_mode_flag = 1;
    periph_tx_bytes(&arg, 1);
}

void periph_state_clear3(void)
{
    coin_uart_soft_state.periph_frame_buf.periph_rx_ringbuf[0] = coin_uart_soft_state.periph_frame_buf.periph_rx_ringbuf[1] = 0;
    coin_uart_soft_state.periph_frame_buf.periph_rx_ringbuf[2] = 0;
}

uint8_t periph_phase_request_push(uint8_t arg)
{
    if (ring_has_room_u8(0x8fdb, 1) == 0xff) {
        error_report(0x204d);
        return 1;
    }
    ringbuf_push_byte_stkarg(0x8fdb, arg);
    task_signal_alt(0x1b, 2);
    return 2;
}

/* ---- natural boundary: the link layer (reset, tx bytes, command dispatch, phase push) above, the coin/escrow and handshake protocol below.  Not split into two modules: the part above
   (358 bytes) would have fitted the 4351-byte free tail of window 1b, so SLINK's next-fit would
   have placed it there; the ROM keeps it here, which one object explains without a bank break. ---- */

/* coin_enable_table_send_next: a coin routine between periph routines -- the ROM places it here (link order kept) */

uint8_t coin_enable_table_send_next(uint8_t c)
{
    uint8_t buf[2];

    if (c) {
        periph_phase_request_push(9);
    } else if (periph_cmd_substep < 0x10) {
        if (coin_unit_flags_tab[periph_cmd_substep] & 1)
            buf[0] = 0x65;
        else
            buf[0] = 0x64;
        buf[1] = t1e_tab_2f2e[periph_cmd_substep++];
        periph_tx_bytes(buf, 2);
        task_set_flags(TASK_PERIPH, 1, 6);
    } else {
        periph_cmd_arg_dispatch_alt(0x6b);
        task_set_flags(TASK_PERIPH, 1, 6);
        periph_cmd_substep = 0xff;
    }
}

/* periph_mask_test: a periph routine between coin routines -- the ROM places it here (link order kept) */

uint8_t periph_mask_test(uint8_t a, uint8_t b)
{
    return ((coin_uart_soft_state.periph_frame_buf.periph_status_aux_byte & a) || (coin_uart_soft_state.periph_frame_buf.periph_status_frame_byte & b)) ? 0 : 1;
}

/* coin_escrow_refund_seq_step: a coin routine between periph routines -- the ROM places it here (link order kept) */

void coin_escrow_refund_seq_step(void)
{
    switch (periph_cmd_substep) {
    case 4:
        periph_cmd_arg_dispatch_alt(0x7a);
        task_set_flags(TASK_PERIPH, 1, 0x32);
        periph_cmd_substep = 2;
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            periph_cmd_arg_dispatch_alt(0x66);
            b33_clear_8f9f_50da();
            task_set_flags(TASK_PERIPH, 1, 0x32);
            periph_escrow_step_count = 0;
            periph_cmd_substep = 5;
        }
        break;
    case 5:
        if (event_grp23.w & 0x10) {
            periph_cmd_arg_dispatch_alt(0x72);
            periph_cmd_substep = 6;
            task_clear_flags(TASK_PERIPH, 1);
        } else if (event_grp0.b.ctl_events & 1) {
            periph_cmd_arg_dispatch_alt(0x72);
            periph_cmd_substep = 8;
        }
        break;
    case 8:
        if (event_grp0.b.ctl_events & 4) {
            periph_cmd_substep = 0;
            periph_handshake_reset_evt();
            periph_link_mode = 0;
        } else if (event_grp0.b.ctl_events & 1) {
            periph_cmd_arg_dispatch_alt(0x72);
            if ((uint16_t)periph_escrow_step_count * (uint16_t)0x32 + 0x32 >= 0x190) {
                periph_cmd_substep = 6;
                periph_hw_busy_flag = 1;
                dispatch_9032_if_c033_bit4(2, 0x49);
            }
        } else if (event_grp23.w & 0x10) {
            if (periph_mask_test(0, 0x18)) {
                if (periph_escrow_step_count) {
                    periph_link_mode = 0;
                    periph_cmd_substep = 0;
                    periph_handshake_reset_evt();
                    periph_hw_busy_flag = 0;
                    periph_retry_loop_count = 0;
                } else {
                    periph_cmd_arg_dispatch_alt(0x72);
                    periph_cmd_substep = 6;
                    periph_hw_busy_flag = 1;
                }
            } else {
                periph_escrow_step_count++;
                task_set_flags(TASK_PERIPH, 1, 0x32);
            }
        }
        break;
    case 6:
        if (event_grp0.b.ctl_events & 4) {
            periph_cmd_substep = 0;
            periph_handshake_reset_evt();
            periph_link_mode = 0;
        } else if (event_grp23.w & 0x10) {
            periph_cmd_arg_dispatch_alt(0x6e);
            periph_cmd_substep = 7;
            task_set_flags(TASK_PERIPH, 1, 100);
        }
        break;
    case 7:
        if (event_grp0.b.ctl_events & 1) {
            periph_cmd_arg_dispatch_alt(0x66);
            if (periph_escrow_retry_count++ < 5) {
                periph_cmd_substep = 5;
                task_set_flags(TASK_PERIPH, 1, 0x32);
                periph_escrow_step_count = 0;
            } else {
                if (periph_link_mode == 1)
                    periph_link_mode = 2;
                periph_handshake_reset_evt();
                periph_cmd_substep = 0;
            }
        }
        break;
    default:
        error_report(0x204a);
        periph_cmd_substep = 0;
        task_clear_byte6(TASK_PERIPH, 1);
        periph_handshake_reset_evt();
        break;
    }
}

/* periph_cmd_start_by_bits: a periph routine between coin routines -- the ROM places it here (link order kept) */

uint8_t periph_cmd_start_by_bits(uint8_t bits)
{
    if (bits & 1) {
        periph_phase_request_push(5);
        periph_task_a_start_tmr_4b();
        periph_link_mode = 1;
    } else if (bits & 2) {
        if (stats_commit_state == 0)
            return 0;
        periph_link_phase = 5;
        periph_cmd_substep = 1;
        task_set_flag40(TASK_PERIPH);
    } else {
        return 0;
    }
    return 1;
}

/* coin_escrow_collect_seq_step: a coin routine between periph routines -- the ROM places it here (link order kept) */

uint8_t coin_escrow_collect_seq_step(void)
{
    switch (periph_cmd_substep) {
    case 1:
        periph_cmd_arg_dispatch_alt(0x7a);
        task_set_flags(TASK_PERIPH, 1, 0x32);
        periph_cmd_substep = 2;
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            periph_cmd_arg_dispatch_alt(0x63);
            if (stats_commit_state == 1)
                stats_commit_state = 2;
            task_set_flags(TASK_PERIPH, 1, 0x32);
            periph_escrow_step_count = 0;
            periph_cmd_substep = 3;
        }
        break;
    case 3:
        if (event_grp23.w & 0x10) {
            periph_cmd_arg_dispatch_alt(0x72);
            periph_cmd_substep = 6;
            task_clear_flags(TASK_PERIPH, 1);
        } else if (event_grp0.b.ctl_events & 1) {
            periph_cmd_arg_dispatch_alt(0x72);
            periph_cmd_substep = 8;
        }
        break;
    case 8:
        if (event_grp0.b.ctl_events & 4) {
            periph_link_mode = 0;
            return 0;
        } else if (event_grp0.b.ctl_events & 1) {
            periph_cmd_arg_dispatch_alt(0x72);
            if ((uint16_t)periph_escrow_step_count * (uint16_t)0x32 + 0x32 >= 0x190) {
                periph_cmd_substep = 6;
                periph_hw_busy_flag = 1;
                dispatch_9032_if_c033_bit4(2, 0x49);
            }
        } else if (event_grp23.w & 0x10) {
            if (periph_mask_test(0, 0x18)) {
                if (periph_escrow_step_count) {
                    periph_link_mode = 0;
                    stats_commit_state = 0;
                    periph_cmd_substep = 0;
                    periph_hw_busy_flag = 0;
                    periph_retry_loop_count = 0;
                    return 1;
                } else {
                    periph_cmd_arg_dispatch_alt(0x72);
                    periph_cmd_substep = 6;
                    periph_hw_busy_flag = 1;
                }
            } else {
                periph_escrow_step_count++;
                task_set_flags(TASK_PERIPH, 1, 0x32);
            }
        }
        break;
    case 6:
        if (event_grp0.b.ctl_events & 4) {
            periph_link_mode = 0;
            return 0;
        } else if (event_grp23.w & 0x10) {
            periph_cmd_arg_dispatch_alt(0x6e);
            periph_cmd_substep = 7;
            task_set_flags(TASK_PERIPH, 1, 100);
        }
        break;
    case 7:
        if (event_grp0.b.ctl_events & 1) {
            periph_cmd_arg_dispatch_alt(0x63);
            if (periph_escrow_retry_count++ < 5) {
                task_set_flags(TASK_PERIPH, 1, 0x32);
                periph_cmd_substep = 3;
                periph_escrow_step_count = 0;
            } else {
                if (periph_link_mode == 1)
                    periph_link_mode = 2;
                return 0;
            }
        }
        break;
    default:
        error_report(0x204a);
        task_clear_byte6(TASK_PERIPH, 1);
        return 0;
    }
    return 1;
}

void periph_handshake_start(uint8_t n)
{
    uint8_t buf[3];
    uint8_t i;

    switch (n) {
    case 0:
        coin_uart_soft_state.periph_cur_cmd   = 0xff;
        coin_uart_soft_state.periph_frame_cnt = 0;
        buf[0] = 0x71;
        buf[2] = 0xfc;
        buf[1] = 0x01;
        for (i = 0; i < 4; i++, buf[2]++)
            periph_tx_bytes(buf, 3);
        task_set_flags(TASK_PERIPH, 3, 250);
        break;
    case 1:
        task_clear_flags(TASK_PERIPH, 3);
        memcpy(ncc_record_b40a_base.f.periph_frame_copy, (uint8_t *)&coin_uart_soft_state.periph_frame_buf, 4);
        crc16_table_calc(0x1c, ncc_record_b40a_base.raw, periph_crc16_result);
        periph_handshake_reset_evt();
        break;
    }
}

void periph_coin_event(uint8_t arg)
{
    if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
        if (call_phase == 2 || call_phase == 3) {
            stats_counter_add_by_index(arg);
            call_wait_tmr_poll_tariff();
            call_credit_snapshot.l = call_credit_remaining + charge_delta;
            if (call_event_flags & 0x20)
                call_mode_chg_by_new_mode(0x30);
            evt_bcast_pending_set(0x20);
            task_signal_alt(0x1a, 0x4000);
        } else {
            periph_phase_request_push(3);
        }
    } else if (ui_cardslot_flags.b.lo & 0x08) {
        dispatch_9032_if_c033_bit4(1, arg);
    }
}

/* coin_fault_debounce: a coin routine between periph routines -- the ROM places it here (link order kept) */

uint8_t coin_fault_debounce(uint8_t frame_status)
{
    uint8_t i;
    uint8_t mask;
    uint8_t changed;
    uint8_t want;

    want = 0;
    if (periph_status_bits & 0x02) {
        want |= 0x1c;
        if (periph_hw_busy_flag == 1)
            frame_status |= 0x08;
    }
    if (periph_status_bits & 0x40)
        want |= 0x62;
    if (periph_status_bits & 0x80)
        want |= 0x01;
    changed = 0;
    periph_fault_changed_bits = 0;
    i = 0;
    mask = 1;
    while (i < 8) {
        if (mask & want) {
            if ((periph_fault_debounced_bits ^ frame_status) & mask) {
                if (++periph_fault_debounce_cnt[i] >= 0x1e) {
                    periph_fault_debounced_bits = (periph_fault_debounced_bits & ~mask) | (frame_status & mask);
                    periph_fault_debounce_cnt[i] = 0;
                    periph_fault_changed_bits |= mask;
                } else {
                    changed |= mask;
                }
            } else {
                periph_fault_debounce_cnt[i] = 0;
            }
        }
        i++;
        mask <<= 1;
    }
    if (changed != 0 || periph_link_mode == 2)
        task_set_flags(TASK_PERIPH, 2, 100);
    return changed;
}

uint8_t periph_sub_handshake(uint8_t cmd)
{
    uint8_t failed;

    if (cmd == 'E')
        periph_cmd_arg_dispatch_alt(0x6b);

    failed = 0;
    if (cmd != 'D') {
        if (++periph_handshake_retry_count >= 10)
            failed = 1;
    }
    if (failed == 0)
        task_set_flags(TASK_PERIPH, 2, 100);
    else
        timer_slot_start(TASK_PERIPH, 0x20, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
    return failed;
}

void periph_timer_post_and_arm(uint16_t code)
{
    event_flag_update(code, 1, 0);
    timer_slot_start(0x1b, 4, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
}

uint8_t periph_frame_buf_push(uint8_t limit, uint8_t val)
{
    *(uint8_t *)((uint8_t *)&coin_uart_soft_state.periph_frame_buf + coin_uart_soft_state.periph_frame_cnt) = val;
    return (++(coin_uart_soft_state.periph_frame_cnt) == limit) ? 1 : 0;
}

void periph_rx_cmd_dispatch(void)
{
    int x;
    for (;;) {
        if ((x = ringbuf_pop_byte(((uint8_t *)&coin_uart_soft_state + 31))) == -1)
            return;
        if (((uint8_t *)&coin_uart_soft_state)[0] & 1)
            continue;
        if (coin_uart_soft_state.periph_cur_cmd == 0) {
            coin_uart_soft_state.periph_cur_cmd = x;
            coin_uart_soft_state.periph_frame_cnt = 0;
        }
        switch (coin_uart_soft_state.periph_cur_cmd) {
        case '1': periph_coin_event(0); break;
        case '2': periph_coin_event(1); break;
        case '3': periph_coin_event(2); break;
        case '4': periph_coin_event(3); break;
        case '5': periph_coin_event(4); break;
        case '6': periph_coin_event(5); break;
        case '7': periph_coin_event(6); break;
        case '8': periph_coin_event(7); break;
        case '9': periph_coin_event(8); break;
        case 'a': periph_coin_event(9); break;
        case 'b': periph_coin_event(10); break;
        case 'c': periph_coin_event(11); break;
        case 'd': periph_coin_event(12); break;
        case 'e': periph_coin_event(13); break;
        case 'f': periph_coin_event(14); break;
        case 'g': periph_coin_event(15); break;
        case 'h': dispatch_9032_if_c033_bit4(1, 0x68); break;
        case 'i': dispatch_9032_if_c033_bit4(1, 0x69); break;
        case '0': dispatch_9032_if_c033_bit4(2, 0x30); break;
        case 'A':
            task_clear_flags(TASK_PERIPH, 3);
            if (periph_mode_flag)
                periph_cmd_arg_dispatch_alt(0x61);
            else
                periph_cmd_arg_dispatch_alt(0x7a);
            periph_handshake_retry_count = 0;
            event_flag_update(0x21, 0, 0);
            periph_sub_state = 0;
            dispatch_9032_if_c033_bit4(2, 0x41);
            break;
        case 'C':
            if (periph_sub_state == 0) {
                if ((periph_sub_state = periph_sub_handshake(coin_uart_soft_state.periph_cur_cmd)) == 1) {
                    event_flag_update(0x21, 1, 0);
                    task_clear_flags(TASK_PERIPH, 2);
                }
            } else {
                timer_slot_start(TASK_PERIPH, 0x20, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
            }
            error_report(0x58);
            dispatch_9032_if_c033_bit4(2, 0x43);
            break;
        case 'D':
            periph_cmd_arg_dispatch_alt(0x72);
            periph_status_bits |= 2;
            error_report(0x59);
            dispatch_9032_if_c033_bit4(2, 0x44);
            break;
        case 'E':
            if (periph_sub_state == 0) {
                if ((periph_sub_state = periph_sub_handshake(coin_uart_soft_state.periph_cur_cmd)) == 1) {
                    event_flag_update(0x21, 1, 0);
                    task_clear_flags(TASK_PERIPH, 2);
                }
            } else {
                timer_slot_start(TASK_PERIPH, 0x20, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
            }
            error_report(0x5a);
            dispatch_9032_if_c033_bit4(2, 0x45);
            break;
        case 'F':
            if (periph_sub_state == 0) {
                if ((periph_sub_state = periph_sub_handshake(coin_uart_soft_state.periph_cur_cmd)) == 1) {
                    event_flag_update(0x21, 1, 0);
                    task_clear_flags(TASK_PERIPH, 2);
                }
            } else {
                timer_slot_start(TASK_PERIPH, 0x20, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
            }
            error_report(0x5b);
            dispatch_9032_if_c033_bit4(2, 0x46);
            break;
        case 'G':
            dispatch_9032_if_c033_bit4(2, 0x47);
            error_report(0x5c);
            break;
        case 'H':
            if (periph_sub_state == 0) {
                if ((periph_sub_state = periph_sub_handshake(coin_uart_soft_state.periph_cur_cmd)) == 1) {
                    event_flag_update(0x21, 1, 0);
                    task_clear_flags(TASK_PERIPH, 2);
                }
            } else {
                timer_slot_start(TASK_PERIPH, 0x20, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
            }
            error_report(0x5d);
            dispatch_9032_if_c033_bit4(2, 0x48);
            break;
        case 'I':
            periph_cmd_arg_dispatch_alt(0x72);
            periph_status_bits |= 0x40;
            error_report(0x5e);
            dispatch_9032_if_c033_bit4(2, 0x49);
            break;
        case 'J':
            periph_cmd_arg_dispatch_alt(0x72);
            periph_status_bits |= 0x80;
            error_report(0x5f);
            dispatch_9032_if_c033_bit4(2, 0x4a);
            break;
        case 'B':
            if (periph_frame_buf_push(3, x) != 1)
                continue;
            periph_rx_cmd_done_handler();
            break;
        case 'N':
            periph_cmd_arg_dispatch_alt(0x67);
            break;
        case 0xff:
            if (periph_frame_buf_push(4, x) != 1)
                continue;
            periph_handshake_start(1);
            break;
        default:
            error_report(0x204e);
            break;
        }
        coin_uart_soft_state.periph_cur_cmd = 0;
    }
}

void periph_handshake_reset_evt(void)
{
    periph_link_phase = 0;
    task_clear_evt_bits(0x1b, 6);
    if (((uint8_t *)&coin_uart_soft_state)[13] > 0)
        task_signal_alt(0x1b, 2);
    else
        cur_task_clr_ev_bits_exit(2);
}

void periph_link_phase_dispatch(void)
{
    uint8_t r;
    uint16_t slot;

    r = 0;
    if (event_grp23.w & 2) {
        if (periph_link_phase == 0) {
            if ((slot = ringbuf_pop_byte(coin_uart_soft_state.periph_frame_buf.periph_rx_ringbuf)) != 0xffff) {
                periph_link_phase = (uint8_t)slot;
                task_or_flags4_locked(TASK_PERIPH, 6);
            } else {
                error_report(0x204a);
                return;
            }
            r = 1;
        }
    }
    switch (periph_link_phase) {
    case 0:
        break;
    case 1:
        if (charge_delta > 0) {
            periph_phase_request_push(3);
            periph_phase_request_push(1);
        } else {
            call_charge_work = call_credit_snapshot.l = 0;
            periph_cmd_arg_dispatch_alt(0x61);
        }
        periph_handshake_reset_evt();
        break;
    case 2:
        periph_cmd_arg_dispatch_alt(0x7a);
        periph_cmd_arg_dispatch_alt(0x72);
        periph_handshake_reset_evt();
        break;
    case 3:
        if (r) {
            periph_charge_credit_update();
            periph_escrow_retry_count = 0;
            periph_hw_busy_flag = 0;
            periph_link_phase = 3;
            periph_cmd_substep = 4;
            periph_link_mode = 1;
            task_set_flag40(TASK_PERIPH);
        }
        coin_escrow_refund_seq_step();
        break;
    case 4:
        if (r) {
            periph_cmd_arg_dispatch_alt(0x7a);
            task_set_flags(TASK_PERIPH, 1, 0x32);
        }
        if (event_grp0.b.ctl_events & 1) {
            if (charge_delta > 0) {
                call_credit_snapshot.l = call_charge_work = call_credit_remaining;
                periph_escrow_retry_count = 0;
                periph_hw_busy_flag = 0;
                periph_link_mode = 1;
                periph_link_phase = 3;
                periph_cmd_substep = 2;
                coin_escrow_refund_seq_step();
                task_set_flag40(TASK_PERIPH);
            } else {
                periph_handshake_reset_evt();
            }
        }
        break;
    case 5:
        if (r) {
            periph_hw_busy_flag = 0;
            periph_escrow_retry_count = 0;
            sched_lock();
            periph_cmd_substep = 1;
            stats_commit_state = 1;
            periph_link_phase = 5;
            if (call_sub_state == 0x11)
                call_sub_state = 0x12;
            sched_unlock();
        }
        if (coin_escrow_collect_seq_step() == 0) {
            stats_commit_state = 0;
            periph_cmd_substep = 0;
            periph_handshake_reset_evt();
            break;
        }
        stats_blk_accum_and_commit();
        if (periph_hw_busy_flag)
            break;
        if (stats_commit_state)
            break;
        if (call_phase == 3)
            task_signal(0x1c, 0x10);
        periph_handshake_reset_evt();
        break;
    case 6:
        periph_cmd_arg_dispatch_alt(0x61);
        periph_handshake_reset_evt();
        break;
    case 7:
        periph_cmd_arg_dispatch_alt(0x7a);
        periph_handshake_reset_evt();
        break;
    case 8:
        call_charge_work = 0;
        periph_handshake_reset_evt();
        break;
    case 9:
        if (r) {
            periph_cmd_substep = 0;
            coin_enable_table_send_next(0);
        } else if (event_grp0.b.ctl_events & 1) {
            if (periph_cmd_substep != 0xff) {
                coin_enable_table_send_next(0);
            } else {
                periph_cmd_substep = 0;
                periph_handshake_reset_evt();
            }
        }
        break;
    case 10:
        if (r)
            periph_cmd_arg_dispatch_alt(0x72);
        break;
    case 11:
        if (r) {
            if (coin_uart_soft_state.periph_b8ffd > 0 || coin_uart_soft_state.periph_frame_buf.periph_b8ff1 > 0) {
                periph_phase_request_push(0x0b);
                periph_handshake_reset_evt();
            } else {
                periph_handshake_start(0);
            }
        }
        break;
    case 12:
        periph_cmd_arg_dispatch_alt(0x67);
        periph_handshake_reset_evt();
        break;
    default:
        error_report(0x204a);
        periph_handshake_reset_evt();
        break;
    }
}

int periph_poll_main_handler(int unused)
{
    if (event_grp0.b.ctl_events & 4) {
        if (periph_sub_state == 0) {
            if ((periph_sub_state = periph_sub_handshake(0x20)) == 1) {
                periph_timer_post_and_arm(0x21);
                task_clear_flags(TASK_PERIPH, 2);
            }
        } else {
            timer_slot_start(TASK_PERIPH, 0x20, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
        }
        event_grp23.w &= ~2;
        task_or_flags4_locked(TASK_PERIPH, 6);
        irq_disable();
        io_port_store_byte(0x43, ctrl43_out_shadow &= 0xdf);
        crit_exit_keep_ix();
        task_set_flags(TASK_PERIPH, 4, 0x19);
    }
    if (event_grp23.w & 0x100)
        periph_rx_cmd_dispatch();
    coin_accept_mode_update();
    if (event_grp23.w & 0x200)
        error_report(0x204b);
    if (event_grp23.w & 8)
        ((uint8_t *)&coin_uart_soft_state)[0] &= 0xfe;
    if (event_grp0.b.ctl_events & 2) {
        if (periph_handshake_retry_count)
            task_signal(TASK_PERIPH, 0x20);
        else
            task_signal(TASK_PERIPH, 4);
    }
    if (event_grp0.b.ctl_events & 8) {
        irq_disable();
        io_port_store_byte(0x43, ctrl43_out_shadow |= 0x20);
        crit_exit_keep_ix();
        periph_handshake_reset_evt();
        periph_phase_request_push(0x0a);
    }
    if (event_grp23.w & 4)
        periph_phase_request_push(0x0a);
    if (event_grp23.w & 0x20)
        periph_phase_request_push(0x0c);
    if (event_grp23.w & 0x400)
        error_report(0x204b);
    periph_link_phase_dispatch();
    return 0;
}

void periph_rx_cmd_done_handler(void)
{
    uint8_t r;

    task_clear_flags(TASK_PERIPH, 3);
    if (periph_link_phase == 5 || periph_link_phase == 3) {
        event_grp23.w |= 0x10;
        if (periph_link_phase == 5)
            periph_xfer_outbound_flag = 1;
        else
            periph_xfer_outbound_flag = 0;
        return;
    }
    if (periph_link_mode == 3 || ((terminal_status & 2) && periph_hw_busy_flag == 1)) {
        periph_escrow_retry_count = 0;
        timer_slot_start(TASK_PERIPH, 4, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
        if (periph_retry_loop_count < 100) {
            if (periph_xfer_outbound_flag != 0) {
                if (periph_cmd_substep != 2) {
                    periph_link_phase = 5;
                    periph_cmd_substep = 1;
                    periph_retry_loop_count++;
                }
                coin_escrow_collect_seq_step();
            } else {
                if (periph_cmd_substep != 2) {
                    periph_link_phase = 3;
                    periph_cmd_substep = 4;
                    periph_retry_loop_count++;
                }
                coin_escrow_refund_seq_step();
            }
        }
    }
    if (periph_link_mode != 1)
        r = coin_fault_debounce(coin_uart_soft_state.periph_frame_buf.periph_status_frame_byte);

    if (((((periph_fault_debounced_bits & 0x40) & periph_fault_changed_bits) && (periph_status_bits & 0x40)) ||
         (((periph_fault_debounced_bits & 0x08) & periph_fault_changed_bits) && (periph_status_bits & 0x02))) &&
        (provision_table_checksum.periph_validator_status_flags & 2)) {
        if (!(provision_table_checksum.periph_validator_status_flags & 4)) {
            stats_blk86a4_set_adj_sum(&provision_table_checksum.periph_validator_status_flags, (uint8_t)(provision_table_checksum.periph_validator_status_flags | 4));
            stats_alarm_leds_update();
            periph_link_mode = 0;
        }
        if ((periph_status_bits & 0x80) & (periph_fault_debounced_bits & 1))
            periph_timer_post_and_arm(0x1f);
    } else {
        if (periph_status_bits & 0x02) {
            if ((periph_fault_changed_bits & periph_fault_debounced_bits) & 0x1c) {
                periph_timer_post_and_arm(0x20);
                periph_link_mode = 3;
            }
        }
        if (((periph_status_bits & 0x40) && ((periph_fault_changed_bits & periph_fault_debounced_bits) & 0x02)) ||
            ((periph_status_bits & 0x80) && ((periph_fault_changed_bits & periph_fault_debounced_bits) & 0x01)))
            periph_timer_post_and_arm(0x1f);
        if (periph_status_bits & 0x40) {
            if ((periph_fault_changed_bits & periph_fault_debounced_bits) & 0x60) {
                periph_timer_post_and_arm(0x20);
                periph_link_mode = 3;
            }
        }
    }
    if ((periph_status_bits & 0x40) && (coin_uart_soft_state.periph_frame_buf.periph_status_frame_byte & 0x02)) {
        periph_cmd_arg_dispatch_alt(0x78);
        periph_cmd_arg_dispatch_alt(0x61);
    }
    if (!((r | periph_fault_debounced_bits) & 0x62))
        periph_status_bits &= 0xbf;
    if (!((r | periph_fault_debounced_bits) & 0x1c))
        periph_status_bits &= 0xfd;
    if (!((r | periph_fault_debounced_bits) & 0x01))
        periph_status_bits &= 0x7f;
    if (!(periph_status_bits & 0x80) && !(periph_fault_debounced_bits & 0x27) &&
        (!(periph_status_bits & 0x40) ||
         ((provision_table_checksum.periph_validator_status_flags & 4) && (periph_fault_debounced_bits & 0x40) && (periph_status_bits & 0x40))) &&
        (!(periph_status_bits & 0x02) ||
         ((provision_table_checksum.periph_validator_status_flags & 4) && (periph_fault_debounced_bits & 0x08) && (periph_status_bits & 0x02))) &&
        (periph_hw_busy_flag == 0 || ((provision_table_checksum.periph_validator_status_flags & 4) && periph_hw_busy_flag))) {
        event_flag_update(0x1f, 0, 0);
        event_flag_update(0x20, 0, 0);
    }
    if (r == 0 &&
        ((coin_uart_soft_state.periph_frame_buf.periph_status_aux_byte | coin_uart_soft_state.periph_frame_buf.periph_status_frame_byte | periph_status_bits | (periph_link_mode == 3)) != 0)) {
        timer_slot_start(TASK_PERIPH, 4, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
        if ((provision_table_checksum.periph_validator_status_flags & 4) && periph_link_mode == 0)
            periph_cmd_arg_dispatch_alt(0x6e);
    }
    dispatch_9032_if_c033_bit4(2, 0x42);
    if (periph_link_phase == 10)
        periph_handshake_reset_evt();
}

/* coin_accept_mode_update: a coin routine between periph routines -- the ROM places it here (link order kept) */

void coin_accept_mode_update(void)
{
    if (event_grp23.w & 0x0800) {
        coin_uart_init_16550();
        periph_phase_request_push(3);
        if (call_state != 0 && call_state != 0x0e && call_state != 0x11 && call_state != 0x12) {
            if (call_phase == 3) {
                if (call_state == 0x0d && call_sub_state == 0x12) {
                    if (ui_prompt_mode_flags & 0x20) {
                        di();
                        coin_task_flag &= 0xf3;
                        coin_task_flag |= 4;
                        ei();
                    } else {
                        sched_lock();
                        ui_prompt_elapsed.sl = ((int16_t)call_acct_countdown_secs);
                        ui_prompt_elapsed_snapshot.sl = ui_prompt_elapsed.sl;
                        sched_unlock();
                        di();
                        coin_task_flag &= 0xf3;
                        coin_task_flag |= 8;
                        ei();
                    }
                } else {
                    di();
                    coin_task_flag &= 0xf3;
                    coin_task_flag |= 8;
                    ei();
                    charge_delta = 0;
                    call_event_entry_not_st12();
                }
            } else {
                if (call_phase == 1 || call_phase == 0x10) {
                    di();
                    coin_task_flag &= 0xf3;
                    coin_task_flag |= 4;
                    ei();
                } else {
                    di();
                    coin_task_flag &= 0xf3;
                    coin_task_flag |= 8;
                    ei();
                }
            }
        } else {
            di();
            coin_task_flag &= 0xf3;
            coin_task_flag |= 4;
            ei();
        }
    } else {
        switch (coin_task_flag & 0x0c) {
        case 8:
            di();
            coin_task_flag &= 0xf0;
            ei();
            coin_link_ack_flag = 0;
            periph_phase_request_push(6);
            break;
        case 4:
            di();
            coin_task_flag &= 0xf0;
            ei();
            coin_link_ack_flag = 0;
            periph_phase_request_push(7);
            break;
        }
    }
}

void periph_charge_credit_update(void)
{
    if (call_phase == 3 && charge_delta > 0) {
        if (call_state != 0x0d) {
            call_charge_step_acc.l = 0;
        } else {
            if (call_charge_work == 0) {
                if (call_credit_remaining - call_tariff_rate_amount > 0) {
                    call_charge_step_acc.l -= call_credit_remaining - call_tariff_rate_amount;
                    call_charge_work = call_credit_remaining - call_tariff_rate_amount;
                } else {
                    call_charge_work = 0;
                    call_charge_step_acc.l = tariff_step_work_blk.tcur_97f8.m.tariff_rate_amount;
                }
            } else {
                if (call_charge_work < tariff_step_work_blk.tcur_97f8.m.tariff_rate_amount) {
                    if (call_credit_remaining - call_tariff_rate_amount > 0) {
                        call_charge_step_acc.l = (call_charge_step_acc.l + call_charge_work) - (call_credit_remaining - call_tariff_rate_amount);
                        call_charge_work = call_credit_remaining - call_tariff_rate_amount;
                    } else {
                        call_charge_work = 0;
                        call_charge_step_acc.l = tariff_step_work_blk.tcur_97f8.m.tariff_rate_amount;
                    }
                } else {
                    if (call_state != 0x0d)
                        call_charge_step_acc.l = 0;
                    else
                        call_charge_step_acc.l = tariff_step_work_blk.tcur_97f8.m.tariff_rate_amount;
                    call_charge_work = 0;
                }
            }
        }
        if (call_state == 0x0d) {
            task_signal(0x1a, 0x80);
            task_signal_grp(0x13, 0x80);
        }
    } else if (call_phase == 2) {
        call_credit_snapshot.l = call_charge_work = call_credit_remaining = 0;
    }
}
