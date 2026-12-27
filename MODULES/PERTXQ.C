/* PERTXQ.C -- Peripheral transmit queue, receive frame handling and peripheral state machine.
 * 13 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "AUXSTAGE.H"
#include "ERRCTR.H"
#include "EVTFLAG.H"
#include "KSCHED.H"
#include "KTIME.H"
#include "LINCTL.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
/* prototypes from BUFRING.H, CRFMENU.H, FARFETCH.H, KIPC.H, SIOCSIO.H, SIONCC1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void io_port_store_byte(uint16_t port, uint8_t v);   /* hand asm, ASM/BUFRIN_5.ASI */
extern void key_event_disp_by_code(uint8_t code);
extern uint16_t menu_cur_item_id_get(void);
extern void periph_txq_empty_flag_inc(void);   /* hand asm, ASM/SIOCSI_4.ASI */
extern uint16_t ringbuf_pop_byte(uint8_t *q);   /* hand asm, ASM/BUFRIN_2.ASI */
extern void sig929d_set_bits(uint16_t, uint16_t);   /* hand asm, ASM/SIOCSIO.ASI */
extern void task_clear_evt_bits(uint8_t task, uint16_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */

#include <STRING.H>

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

#define P24_Q (&ram_u8_92c2)

/* ---- functions this module calls ---- */
extern void crc16_table_calc(uint8_t a, uint16_t b, uint16_t c);
extern void entry_fetch(uint8_t *buf, uint16_t v);
extern uint16_t menu_cur_node_get(void);
extern uint16_t ring_has_room_u8(uint16_t a, uint16_t b);
extern void ringbuf_push_byte_stkarg(void *q, uint16_t c);
extern void sig929d_clear_bits(uint8_t task, uint16_t v);
extern void task_clear_flags(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint8_t periph_txq_free_slots(void);
uint8_t periph_txq_check_full(void);
uint8_t periph_txq_put_bytes(const uint8_t *buf, uint8_t n);
uint8_t periph_txq_put_char(uint8_t ch);
uint8_t periph_txq_put_byte_flag10(uint8_t ch);
uint8_t periph_txq_flush_frame(void);
void periph_rx_frame_handle(uint8_t flags);
void periph_txq_get_error_report(uint8_t a, uint8_t n);
void periph_rxq_drain(void);
uint8_t periph_state_machine(void);
void periph_cmd_disp_large(uint8_t cmd);
void periph_task_a_start_tmr_4b(void);
void task10_clear_evt_and_flags(void);

uint8_t periph_txq_free_slots(void)
{
    return (uint8_t)(0xa0 - periph_txq_used_count);
}

uint8_t periph_txq_check_full(void)
{
    uint8_t *p = &ram_u8_92c2;
    irq_disable();
    if (p[2] > 0 && periph_txq_empty_flag == 0) {
        crit_exit_keep_ix();
        sig929d_set_bits(TASK_PERIPH_MAIN, 0x80);
        error_report(0x4045);
        return 1;
    }
    crit_exit_keep_ix();
    return 0;
}

uint8_t periph_txq_put_bytes(const uint8_t *buf, uint8_t n)
{
    uint8_t *q = &ram_u8_92c2;
    if (periph_txq_check_full())
        return 3;
    if (n > (uint8_t)(0xa0 - q[2])) {
        error_report(0x4041);
        return 2;
    }
    if (*buf >= 0xc0 && buf[1] < 3) {
        error_report(0x4042);
        return 3;
    }
    while (n > 0) {
        ringbuf_push_byte_stkarg(q, *buf++);
        n--;
    }
    periph_txq_empty_flag_inc();
    return 4;
}

uint8_t periph_txq_put_char(uint8_t ch)
{
    if (ch == '.' && call_input_mode == 3 && (call_phase == 0x10 || call_phase == 3))
        return 6;
    if (ui_dial_flag0_test() != 0 && ch == '&' && (ram_u8_bf29 == 0 || (periph_txq_option_flags & 2) != 0))
        ch = 0x27;   /* 2.12: also when the bf29 mode byte is 0 */
    return periph_txq_put_bytes(&ch, 1);
}

uint8_t periph_txq_put_byte_flag10(uint8_t ch)
{
    ch |= 0x10;
    return periph_txq_put_bytes(&ch, 1);
}

uint8_t periph_txq_flush_frame(void)
{
    uint8_t i, j, res, sum, tmp;
    uint8_t s[17];

    res = 0;
    if (periph_txq_check_full() != 0)
        return 3;
    if (0x7e < periph_txq_free_slots()) {
    ringbuf_push_byte_stkarg(P24_Q, 0xc0);
    ringbuf_push_byte_stkarg(P24_Q, 0x7e);
    sum = 0;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 5; j++) {
            sum = (tmp = *((uint16_t)i * 0x39 + line_records.raw + 1 + 1 + 1 + j)) + sum;
            ringbuf_push_byte_stkarg(P24_Q, tmp);
        }
        tmp = *((uint16_t)i * 0x39 + line_records.raw + 1 + 1 + 1 + j) & 0xf0;
        tmp |= *((uint16_t)i * 0x39 + line_records.raw) & 7;
        tmp |= (*((uint16_t)i * 0x39 + line_records.raw) >> 1) & 8;
        sum += tmp;
        ringbuf_push_byte_stkarg(P24_Q, tmp);
    }
    for (i = 0; i < 10; i++) {
        entry_fetch(s, i);
        for (j = 0; j < 4; j++) {
            sum = (tmp = *(s + 4 + j)) + sum;
            ringbuf_push_byte_stkarg(P24_Q, tmp);
        }
        if ((s[8] & 0x0f) && s[3]) {
            sum = (tmp = s[8] & 0xf0) + sum;
            ringbuf_push_byte_stkarg(P24_Q, tmp);
            error_report(0x3034);
            res = 5;
            tmp = 0;
        } else {
            sum = (tmp = s[8]) + sum;
            ringbuf_push_byte_stkarg(P24_Q, tmp);
            tmp = s[9] & 0xf0;
        }
        tmp = s[3] << 4;
        tmp |= s[0] & 7;
        tmp |= (s[0] >> 1) & 8;
        sum += tmp;
        ringbuf_push_byte_stkarg(P24_Q, tmp);
    }
    sum = sum + periph_txq_frame_checksum_word;
    ringbuf_push_byte_stkarg(P24_Q, periph_txq_frame_checksum_word);
    sum += (tmp = periph_txq_frame_checksum_word >> 8);
    ringbuf_push_byte_stkarg(P24_Q, tmp);
    sum += 3;
    ringbuf_push_byte_stkarg(P24_Q, 3);
    ringbuf_push_byte_stkarg(P24_Q, sum);
    periph_txq_empty_flag_inc();
    } else {
        error_report(0x4041);
        return 2;
    }
    if (res == 0)
        return 4;
    return res;
}

void periph_rx_frame_handle(uint8_t flags)
{
    if (flags & 1) {
        periph_rx_frame_cnt++;
        flags |= 2;
    }
    if (flags & 2) {
        if (periph_rx_frame_cnt > 0) {
            if ((craft_session_active == 0 && menu_cur_node_get() != 0x3e9) || (flags & 1)) {
                if (ring_has_room_u8(RA_ram_u8_92c2, 0x7e) != 0xff) {
                    periph_txq_flush_frame();
                    if (flags & 1)
                        periph_rx_frame_cnt = 1;
                    else if (periph_rx_frame_cnt > 2)
                        periph_rx_frame_cnt = 2;
                }
            }
        }
    }
    if (flags & 4) {
        if (periph_rx_frame_cnt > 0)
            periph_rx_frame_cnt--;
        else {
            error_report(0x2030);
            periph_rx_frame_cnt = 0;
        }
    }
}

void periph_txq_get_error_report(uint8_t a, uint8_t n)
{
    error_report(0x4043);
    if (a >= 0xc0) {
        if (n <= 0 && (n = ringbuf_pop_byte(RA_call_input_ringbuf)) == 0xff)
            goto fail;
        if (n > periph_txq_count) {
            sig929d_set_bits(TASK_PERIPH_MAIN, 4);
        } else {
            n -= 2;
            while (n > 0) {
                if (ringbuf_pop_byte(RA_call_input_ringbuf) == 0xffff) {
                    sig929d_set_bits(TASK_PERIPH_MAIN, 4);
                    break;
                }
                n--;
            }
        }
        return;
    fail:
        sig929d_set_bits(TASK_PERIPH_MAIN, 4);
    }
}

void periph_rxq_drain(void)
{
    while (ringbuf_pop_byte(RA_call_input_ringbuf) != 0xffffu)
        ;
    call_input_pending_cnt = 0;
    task_flags_mask_sig_wrap(TASK_CALL_INPUT);
}

uint8_t periph_state_machine(void)
{
    switch (periph_sm_state) {
    case 0:
    case 6:
    case 7:
        return 2;
    case 1:
        if (event_grp0.b.ctl_events & 1) {
            irq_disable();
            io_port_store_byte(0x40, port40_out_shadow |= 0x20);
            crit_exit_keep_ix();
            task_set_flags(TASK_PERIPH_MAIN, 2, 6);
            periph_sm_state = 2;
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 2) {
            sig929d_clear_bits(TASK_PERIPH_MAIN, 2);
            task_set_flags(TASK_PERIPH_MAIN, 1, 0x64);
        }
        if (event_grp0.b.ctl_events & 1) {
            periph_main_event_flags |= 1;
            if (periph_sm_retry_cnt++ == 0) {
                sig929d_set_bits(TASK_PERIPH_MAIN, 2);
            } else if (periph_sm_retry_cnt <= 3) {
                task_set_flags(TASK_PERIPH_MAIN, 2, 2);
                periph_sm_state = 3;
                break;
            } else {
                periph_main_event_flags |= 4;
                periph_sm_state = 6;
                return 3;
            }
        }
        if ((event_grp0.b.line_call_status_flags & 0x80) && (periph_main_cmd_flags & 2)) {
            port40_set_bits_0_1();
            task_set_flags(TASK_PERIPH_MAIN, 2, 5);
            periph_sm_state = 3;
        }
        break;
    case 3:
        if (event_grp0.b.ctl_events & 2) {
            irq_disable();
            io_port_store_byte(0x40, port40_out_shadow &= 0xdf);
            crit_exit_keep_ix();
            task_set_flags(TASK_PERIPH_MAIN, 1, 0x0f);
            periph_sm_state = 1;
        }
        break;
    case 4:
        if ((event_grp0.b.line_call_status_flags & 0x80) && (periph_main_cmd_flags & 2)) {
            port40_set_bits_0_1();
            task_set_flags(TASK_PERIPH_MAIN, 2, 5);
            periph_sm_state = 5;
        }
        break;
    case 5:
        if (event_grp0.b.ctl_events & 2) {
            if (periph_main_event_flags & 1) {
                periph_sm_state = 6;
                return 4;
            }
            sig929d_clear_bits(TASK_PERIPH_MAIN, 2);
            periph_txq_put_char('0');
            periph_txq_put_char('3');
            periph_txq_put_char('8');
            periph_txq_put_char('1');
            periph_sm_state = 7;
            return 2;
        }
        break;
    }
    return 1;
}

void periph_cmd_disp_large(uint8_t cmd)
{
    uint8_t n;
    uint8_t *p;
    uint8_t sum;
    uint8_t buf[11];

    switch (sum = cmd) {
    case 0x70:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x70);
        break;
    case 0x72:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x72);
        break;
    case 0x74:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x74);
        break;
    case 0x7a:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x7a);
        break;
    case 0x7c:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x7c);
        break;
    case 0x80:
    case 0x82:
    case 0x84:
    case 0x86:
        periph_cmd_type = cmd & 3;
        context_push(TASK_PERIPH_MAIN, 0x40, cmd);
        if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) == 0) {
            key_event_disp_by_code(cmd);
        } else if (craft_session_active == 0) {
            key_event_disp_by_code(cmd);
        }
        break;
    case 0x88:
        periph_cmd_timeout_count = 0;
        event_flag_update(0x19, 0, 0);
        break;
    case 0x8a:
        if (craft_session_active == 0) {
            if (menu_cur_item_id_get() == 0x3ed) {
                if (++periph_cmd_timeout_count >= 0x1e)
                    event_flag_update(0x19, 1, 0);
            }
        }
        break;
    case 0x8c:
        event_flag_update(0x100, 0, 0);
        periph_cmd_retry_count = 0;
        break;
    case 0x8e:
        if (++periph_cmd_retry_count == 5)
            event_flag_update(0x100, 1, 0);
        break;
    case 0xc0:
        sum += (n = ringbuf_pop_byte(RA_call_input_ringbuf));
        if (n != 8) {
            periph_txq_get_error_report(cmd, n);
            break;
        }
        p = (uint8_t *)&pm_9297;
        n += 0xfd;
        while (n > 0) {
            sum += (*p = ringbuf_pop_byte(RA_call_input_ringbuf));
            n--;
            p++;
        }
        if (ringbuf_pop_byte(RA_call_input_ringbuf) != sum) {
            error_report(0x4040);
            break;
        }
        context_push(TASK_PERIPH_MAIN, 0x40, 0xc0);
        break;
    case 0xc4:
        event_flag_update(0x101, 0, 0);
        task_clear_flags(TASK_PERIPH_MAIN, 4);
        periph_cmd_flag_9292 = 0;
        sum += (n = ringbuf_pop_byte(RA_call_input_ringbuf));
        if (n != 4) {
            periph_txq_get_error_report(cmd, n);
            break;
        }
        sum += (periph_cmd_read_byte = ringbuf_pop_byte(RA_call_input_ringbuf));
        if (ringbuf_pop_byte(RA_call_input_ringbuf) != sum) {
            error_report(0x4040);
            break;
        }
        if (periph_cmd_read_byte == 0)
            break;
        error_report(0x4047);
        if (periph_cmd_read_byte & 1)
            periph_rx_frame_handle(1);
        periph_txq_put_char(0x39);
        break;
    case 0xc2:
        p = buf;
        sum += (n = ringbuf_pop_byte(RA_call_input_ringbuf));
        if (n != 0x0e) {
            periph_txq_get_error_report(cmd, n);
            break;
        }
        n += 0xfd;
        while (n > 0) {
            sum += (*p = ringbuf_pop_byte(RA_call_input_ringbuf));
            n--;
            p++;
        }
        if (ringbuf_pop_byte(RA_call_input_ringbuf) != sum) {
            error_report(0x4040);
            break;
        }
        memcpy((ncc_record_b40a_base.raw + 12), buf, 0x0b);
        crc16_table_calc(0x1c, RA_ncc_record_b40a_base, RA_periph_crc16_result);
        break;
    default:
        periph_txq_get_error_report(cmd, 0);
        sig929d_set_bits(TASK_PERIPH_MAIN, 1);
        break;
    }
}

void periph_task_a_start_tmr_4b(void) { task_or_flags4_locked(TASK_CALL_INPUT, 1); task_set_flags(TASK_CALL_INPUT, 1, 0x4b); }

void task10_clear_evt_and_flags(void)
{
    task_clear_evt_bits(TASK_CALL_INPUT, 1);
    task_clear_flags(TASK_CALL_INPUT, 1);
}
