/* SWPSTATE.C -- Swipe state machine: run/idle/transition/clear and buffer checks.
 * Window 30, logical 59A1-68D1; 26 C function(s).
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
#include "CALL.H"


#include "CPUZ180.H"
#include "CMDTAB.H"
#include "SWPTRK2.H"
#include "CRDEXPRY.H"
#include "CALMODCH.H"
#include "KIPC.H"
#include "KTIME.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
/* prototypes from BUFRING.H, EVTFLAG.H, LRCSTATE.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void event_flag_update(uint16_t code, uint8_t set, uint8_t extra);
extern void io_port_store_byte(uint16_t port, uint8_t v);   /* hand asm, ASM/BUFRIN_5.ASI */
extern void lrec_clear(void);
extern uint8_t lrec_cur_id_if_source_is_1(void);
extern uint8_t lrec_get(void);

#undef Y

#undef M







/* ---- functions this module calls ---- */

extern void __ei_keep(void);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t port_in(uint16_t a);
extern uint8_t slot_find_first_active(void);

/* ---- functions defined in this module ---- */
void swipe_state_run_if_active(void);
uint16_t swipe_state_idle(uint16_t unused);
uint16_t swipe_state_machine(void);
uint8_t swipe_buffer_empty_check(void);
void swipe_state_transition(uint16_t ev);
void swipe_char_buf_reset(uint8_t full);
void swipe_state_clear(void);
void swipe_dma1_setup_wrapper(void);
void swipe_dma0_setup(void);
void swipe_dma1_setup(void);
void swipe_dma1_stop(void);
void swipe_rx_dma0_stop_all(void);
void dma1_stop(void);
void swipe_dma1_start(void);
void swipe_rx_dma0_start_int(void);
void dma1_start_int(void);
void swipe_sample_setup(uint16_t x);
void swipe_sensors_read(void);
uint16_t track2_symbol_accept(uint8_t mode, uint8_t clear);
void track2_symbol_validate(uint8_t mode);
uint16_t track2_parity_check(uint8_t x);
uint16_t track2_classify_event(uint8_t mode);
int16_t track2_single_bit_repair(uint8_t idx, uint8_t a, uint8_t b);
void swipe_reset_restart_dma(void);
void line_current_loss_cnt_tick(void);
void track2_collect_compare(uint16_t c);

void swipe_state_run_if_active(void) { if (swipe_rx_status_code) swipe_state_transition(swipe_rx_event_class); }

uint16_t swipe_state_idle(uint16_t unused)
{
    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x04)) {
        swipe_sensors_read();
        return 0;
    }
    if (event_grp23.b.queue_events & 0x08) {
        if (call_input_mode == 1)
            return 0;
    }
    if (event_grp23.b.queue_events & 0x80) {
        swipe_rx_status_code = 0;
        swipe_rx_event_class = 0;
        swipe_same_count_agree = 0;
        swipe_event_count = 0;
        swipe_rx_err_bits = 0;
        swipe_rx_validate_flags = 0;
        swipe_es_retry_count = 0;
        swipe_validate_flag_a = 0;
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
            rx_9597_state.w = 0x19;
        else if (ui_cardslot_flags.b.lo & 0x08)
            rx_9597_state.w = 0x11;
        else
            rx_9597_state.w = 0;
        swipe_sensors_read();
        if (card_cmd_enable_flag == 1) {
            swipe_rx_dir_mode = 3;
            swipe_rx_err_bits = 1;
        } else
            swipe_rx_dir_mode = 1;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
    }
    if (event_grp23.b.queue_events & 0x08)
        swipe_state_transition(swipe_rx_event_class);
    if (event_grp23.b.queue_events & 0x10)
        swipe_event_count++;
    return 0;
}

uint16_t swipe_state_machine(void)
{
    uint8_t cls;
    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x04)) {
        swipe_sensors_read();
        return 0;
    }
    cls = track2_classify_event(swipe_rx_dir_mode);
    if (cls != swipe_rx_event_class)
        swipe_same_count_agree = 0;
    switch (cls) {
    case 1:
        if (swipe_rx_event_class == 1 || swipe_rx_event_class == 0x10 || call_input_mode == 1)
            break;
        track2_collect_compare(cls);
        swipe_rx_event_class = 1;
        if (cdr_list_ring.f.stored.s < cdr_list_ring.f.capacity.s) {
            task_signal(0x30, 0x10);
            swipe_active_flag = 1;
        } else {
            task_signal(0x16, 8);
            if (!swipe_buffer_empty_check())
                swipe_rx_event_class = 6;
        }
        swipe_rx_status_code = 2;
        evt_bcast_pending_set(0x40);
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 0x10:
        if (swipe_rx_event_class != cls) {
            track2_collect_compare(cls);
            swipe_rx_event_class = cls;
            task_signal(0x16, 8);
            task_signal(0x30, 8);
        }
        break;
    case 7:
        break;
    }
    return 0;
}

uint8_t swipe_buffer_empty_check(void)
{
    uint8_t r;
    uint8_t f;
    int16_t i;
    f = 1;
    if (swipe_rx_dir_mode == 3) {
        for (i = 0; i < 40; i++) {
            if (swipe_char_buf[i]) {
                f = 0;
                break;
            }
        }
        if (swipe_rx_err_bits == 0 && f == 0)
            r = 1;
        else
            r = 0;
    } else {
        for (i = 1; i < 255; i++) {
            if (swipe_sample_buf[i]) {
                f = 0;
                break;
            }
        }
        r = (f == 0) ? 1 : 0;
    }
    return r;
}

void swipe_state_transition(uint16_t ev)
{
    switch ((uint8_t)ev) {
    case 3:
        swipe_rx_status_code = 0;
        evt_bcast_pending_set(0x40);
        swipe_rx_dir_mode = 1;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    case 4:
        swipe_rx_status_code = 1;
        evt_bcast_pending_set(0x40);
        break;
    case 1:
        if (lrec_cur_id_if_source_is_1()) {
            if (!lrec_get())
                swipe_rx_status_code = 0x0a;
            else
                swipe_rx_status_code = 0x0b;
            evt_bcast_pending_set(0x40);
            swipe_disable();
        } else if (!(swipe_rx_err_bits & 0x10)) {
            swipe_rx_status_code = 2;
            evt_bcast_pending_set(0x40);
            if (swipe_rx_enable) {
                swipe_dma1_stop();
                track2_symbol_accept(swipe_rx_dir_mode, 1);
            }
        } else if (swipe_rx_enable || slot_find_first_active()) {
            swipe_rx_status_code = 9;
            evt_bcast_pending_set(0x40);
        }
        swipe_rx_dir_mode = 3;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    case 2:
        swipe_rx_status_code = 1;
        evt_bcast_pending_set(0x40);
        break;
    case 6:
        if (swipe_rx_enable || slot_find_first_active()) {
            swipe_rx_status_code = 3;
            evt_bcast_pending_set(0x40);
            swipe_rx_event_class = 1;
            swipe_rx_err_bits |= 0x10;
        }
        swipe_rx_dir_mode = 3;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    case 5:
        if ((swipe_rx_enable || swipe_rx_enable_alt) && !(swipe_rx_err_bits & 0x10)) {
            if (swipe_char_buf_fresh_flag == 1) {
                swipe_dma1_stop();
                track2_symbol_accept(swipe_rx_dir_mode, 1);
            }
            if (!swipe_rx_err_bits) {
                swipe_begin();
                if (!swipe_rx_err_bits) {
                    if (swipe_rx_validate_flags) {
                        if (swipe_rx_validate_flags & 0x04) {
                            swipe_rx_status_code = 5;
                            dial_pack_state_9582 = 1;
                        } else if (swipe_rx_validate_flags & 0x20) {
                            swipe_rx_status_code = 8;
                            dial_pack_state_9582 = 1;
                        } else {
                            swipe_rx_status_code = 4;
                            dial_pack_state_9582 = 1;
                        }
                    } else {
                        swipe_rx_status_code = 7;
                        dial_pack_state_9582 = 2;
                        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
                            task_signal(9, 0x4000);
                            if ((dial_pack_flags_9586 & 0x08) || (!(dial_pack_flags_9586 & 0x80) && cdr_list_ring.f.stored.s < cdr_list_ring.f.capacity.s)) {
                                if (!call_coin_route_pending && line_sub != 9 && (call_dial_flags_aab9 & 0x40))
                                    call_mode_chg_by_new_mode(0x40);
                            }
                        }
                        swipe_disable();
                        lrec_clear();
                    }
                }
            }
            if (swipe_rx_err_bits)
                swipe_rx_status_code = 6;
            evt_bcast_pending_set(0x40);
        }
        swipe_rx_dir_mode = 1;
        swipe_char_buf_reset(swipe_rx_dir_mode);
        break;
    case 0x10:
        swipe_es_retry_count++;
        if (rx_9597_state.w) {
            if (rx_9597_state.w == 0x11)
                swipe_rx_status_code = 0x10;
            else
                swipe_rx_status_code = 2;
            evt_bcast_pending_set(0x40);
        }
        swipe_rx_dir_mode = 3;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    default:
        swipe_rx_dir_mode = 1;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    }
}

void swipe_char_buf_reset(uint8_t full)
{
    uint8_t i;
    swipe_char_wr_ptr = swipe_char_buf;
    if (full == 1) {
        swipe_char_buf_fresh_flag = 1;
        for (i = 0; i < CHAR_BUF_LEN; i++) *swipe_char_wr_ptr++ = 0;
        swipe_rx_err_bits = 0;
    } else {
        if (swipe_rx_err_bits == 0 && swipe_char_buf[0] != 0) {
            swipe_char_buf_fresh_flag = 0;
        } else {
            swipe_char_buf_fresh_flag = 1;
            for (i = 0; i < CHAR_BUF_LEN; i++) *swipe_char_wr_ptr++ = 0;
        }
        if (!(swipe_rx_err_bits & 0x10)) swipe_rx_err_bits = 0;
    }
    swipe_dma1_setup_wrapper();   /* re-prime the DMA destination/count (swipe_rx_dma1_restart @30:5f6e) */
    swipe_dma_prev_count = 0;
}

void swipe_state_clear(void) { swipe_rx_status_code = 0; dial_pack_state_9582 = 0; }

void swipe_dma1_setup_wrapper(void) { swipe_dma1_setup(); }

void swipe_dma0_setup(void)
{
    uint8_t i;
    uint16_t p;
    out0(0x20, 0x40);
    out0(0x21, 0);
    out0(0x22, 0);
    p = 0x23;
    swipe_sample_setup(0x95ec);
    i = 0;
    while (i < 3)
        io_port_store_byte(p++, ((uint8_t *)&swipe_dma_phys_addr_acc.v)[i++]);
    out0(0x26, 0xff);
    out0(0x27, 0);
    out0(0x31, 0x0c);
    out0(0x32, 0x74);
}

void swipe_dma1_setup(void)
{
    uint8_t i;
    uint16_t p;
    out0(0x2b, 0x40);
    out0(0x2c, 0);
    p = 0x28;
    swipe_sample_setup(0x95ec);
    i = 0;
    while (i < 3)
        io_port_store_byte(p++, ((uint8_t *)&swipe_dma_phys_addr_acc.v)[i++]);
    out0(0x2e, 0xff);
    out0(0x2f, 0);
    irq_disable();
    out0(0x32, in0(0x32) | 0x7a);
    __ei_keep();
}

void swipe_dma1_stop(void) { dma1_stop(); }

void swipe_rx_dma0_stop_all(void) { out0(0x30, 0); }

/* dma1_stop: a dma1 routine between swipe routines -- the ROM places it here (link order kept) */

void dma1_stop(void)
{
    irq_disable();
    out0(0x30, in0(0x30) & 0x57);
    __ei_keep();   /* ROM tail-calls 09c5 with no pushed arg (not crit_exit_keep_ix(saved)) */
}

void swipe_dma1_start(void) { dma1_start_int(); }

void swipe_rx_dma0_start_int(void) { out0(0x30, 0x64); }

/* dma1_start_int: a dma1 routine between swipe routines -- the ROM places it here (link order kept) */

void dma1_start_int(void)
{
    irq_disable();
    out0(0x30, (in0(0x30) & 0x57) | 0x88);
    __ei_keep();
}

void swipe_sample_setup(uint16_t x)
{
    uint8_t v;
    swipe_dma_phys_addr_acc.v = 0;
    v = port_in(0x38);
    swipe_dma_phys_addr_acc.m.swipe_dma_cbr_lo_shifted = (v & 0x0f) << 4;
    swipe_dma_phys_addr_acc.m.swipe_dma_cbr_hi_shifted = (v & 0xf0) >> 4;
    swipe_dma_phys_addr_acc.v += x;
}

void swipe_sensors_read(void)
{
    uint8_t r;
    uint16_t x = 0x40;
    r = port_in(x);
    if (r & 2) swipe_sensor_p40b1 = 1; else swipe_sensor_p40b1 = 0;
    if (r & 4) card_cmd_enable_flag = 1; else card_cmd_enable_flag = 0;
    swipe_sensor_any = swipe_sensor_p40b1 | card_cmd_enable_flag;
}

uint16_t track2_symbol_accept(uint8_t mode, uint8_t clear)
{
    uint8_t sym;
    uint8_t lrc;
    uint8_t done;
    uint8_t cnt;
    uint8_t tmp;
    uint8_t pcnt;
    uint8_t last;
    int16_t r;
    cnt = 0;
    if (mode == 1) {
        swipe_sample_rd_ptr = swipe_sample_buf;
        while (!(*swipe_sample_rd_ptr & 1) && cnt < 0xff) {
            swipe_sample_rd_ptr++;
            cnt++;
        }
    }
    if (mode == 3) {
        tmp = 0xff - port_in(0x26);
        swipe_sample_rd_ptr = swipe_sample_buf + tmp;
        while (!(*swipe_sample_rd_ptr & 1) && cnt < 0xff) {
            swipe_sample_rd_ptr--;
            cnt++;
        }
    }
    if (cnt == 0xff) {
        swipe_rx_err_bits |= 0x08;
        return 0;
    }
    swipe_char_wr_ptr = swipe_char_buf;
    swipe_rx_fs_idx = 0;
    last = 0;
    done = 0;
    cnt = 0;
    lrc = 0;
    pcnt = 0;
    while (done == 0 && cnt <= 0x28) {
        track2_symbol_validate(mode);
        sym = *swipe_char_wr_ptr++;
        tmp = track2_parity_check(sym);
        if (tmp) {
            last = cnt;
            pcnt++;
        }
        if (cnt++ >= 0x28)
            swipe_rx_err_bits |= 0x08;
        if (cnt == 1 && sym != 0x0b)
            swipe_rx_err_bits |= 0x04;
        if (sym == 0x0d && swipe_rx_fs_idx == 0)
            swipe_rx_fs_idx = cnt;
        if (sym == 0x1a || sym == 0x1c || sym == 0x0e)
            swipe_rx_err_bits |= 0x04;
        if (sym == 0x1f) {
            if (cnt >= 6) {
                done = 1;
                swipe_rx_es_idx = cnt;
            }
        }
        lrc ^= sym;
    }
    if (swipe_rx_fs_idx == 0)
        swipe_rx_fs_idx = cnt;
    track2_symbol_validate(mode);
    sym = *swipe_char_wr_ptr++;
    pcnt += (uint8_t)track2_parity_check(sym);
    if (pcnt == 1) {
        r = track2_single_bit_repair(last, lrc, sym);
        if (r >= 0) {
            pcnt = 0;
            lrc = r;
        }
    }
    if (pcnt)
        swipe_rx_err_bits |= 0x01;
    if ((lrc & 0x0f) != (sym & 0x0f))
        swipe_rx_err_bits |= 0x02;
    if (clear)
        memset(swipe_sample_buf, 0, 0xff);
    return 0;
}

void track2_symbol_validate(uint8_t mode)
{
    uint8_t r;
    uint8_t t;
    uint8_t i;
    r = 0;
    if (mode == 1) {
        for (i = 0; i <= 4; i++) {
            t = (*swipe_sample_rd_ptr++ & 1) << i;
            r |= t;
        }
    }
    if (mode == 3) {
        for (i = 0; i <= 4; i++) {
            t = (*swipe_sample_rd_ptr-- & 1) << i;
            r |= t;
        }
    }
    *swipe_char_wr_ptr = r;
}

uint16_t track2_parity_check(uint8_t x)
{
    uint8_t mask;
    uint8_t i;
    uint8_t cnt;
    uint16_t ret;
    mask = 1;
    cnt = 0;
    ret = 0;
    for (i = 1; i <= 5; i++) {
        if (mask & x)
            cnt++;
        mask <<= 1;
    }
    if (!(cnt & 1))
        ret = 1;
    return ret;
}

uint16_t track2_classify_event(uint8_t mode)
{
    uint8_t cur;
    uint16_t ret;
    cur = port_in(0x2e);
    swipe_sensors_read();
    if (mode == 1) {
        if (swipe_sensor_p40b1 == 1) {
            if (card_cmd_enable_flag == 1)
                ret = 1;
            else if (cur == swipe_dma_prev_count)
                ret = 2;
            else {
                swipe_dma_prev_count = cur;
                ret = 7;
            }
        } else if (card_cmd_enable_flag != 1) {
            if (cur == swipe_dma_prev_count) {
                if (swipe_rx_event_class == 2)
                    ret = 5;
                else if (swipe_rx_event_class == 5) {
                    if (++swipe_same_count_agree > 4)
                        ret = 3;
                    else
                        ret = 5;
                } else
                    ret = 3;
            } else {
                swipe_dma_prev_count = cur;
                ret = 7;
            }
        } else if (cur == swipe_dma_prev_count)
            ret = 0x10;
        else {
            swipe_dma_prev_count = cur;
            ret = 7;
        }
    } else if (mode == 3) {
        if (card_cmd_enable_flag != 1) {
            if (cur == swipe_dma_prev_count) {
                if (swipe_sensor_p40b1 != 1)
                    ret = 5;
                else
                    ret = 4;
            } else {
                swipe_dma_prev_count = cur;
                ret = 7;
            }
        } else
            ret = 1;
    } else {
        ret = 3;
        swipe_rx_dir_mode = 1;
    }
    return ret;
}

int16_t track2_single_bit_repair(uint8_t idx, uint8_t a, uint8_t b)
{
    uint8_t d;
    uint8_t t;
    int16_t ret;
    ret = 0;
    swipe_sample_rd_ptr = swipe_char_buf + idx;
    d = (a ^ b) & 0x0f;
    if (d == 0) {
        *swipe_sample_rd_ptr ^= 0x10;
        ret = a;
    } else {
        t = d;
        while (!(t & 1))
            t >>= 1;
        if (t == 1) {
            *swipe_sample_rd_ptr ^= d;
            ret = a ^ d;
        } else
            ret = -1;
    }
    return ret;
}

void swipe_reset_restart_dma(void)
{
    dial_pack_state_9582 = 0;
    swipe_event_count = 0;
    swipe_dma1_stop();
    swipe_char_buf_reset(swipe_rx_dir_mode);
    swipe_dma1_start();
}

void line_current_loss_cnt_tick(void)
{
    extern void event_flag_update(uint16_t code, uint8_t a, uint8_t b);   /* event_flag_update (3-arg) @4930 */

    if (!((craft_session_active == 0 || call_state == 0x11) && (ui_cardslot_flags.b.lo & 8) == 0 &&
          call_state != 0x0D && line_current_loss_limit > 0))
        return;

    if (lrec_cur_id_if_source_is_1() != 0 && (ncc_dla_state_flags.b.craft_call_mode_flags & 4)) {
        line_current_loss_tick_count = 0; line_current_loss_cnt.w = 0;
    } else if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 4)) {
        if (swipe_sensor_any != 0) {
            line_current_loss_tick_count = 0; line_current_loss_cnt.w = 0;
        } else {
            if (line_current_loss_tick_count++ >= 2) { event_flag_update(0x0C, 0, 0); line_current_loss_cnt.w = 0; line_current_loss_tick_count = 0; }
        }
    } else if (swipe_sensor_any != 0) {
        if (line_current_loss_cnt.w++ < line_current_loss_limit) return;
        event_flag_update(0x0C, 1, 0);
    } else {
        line_current_loss_tick_count = 0; line_current_loss_cnt.w = 0;
    }
}

void track2_collect_compare(uint16_t c)
{
    uint8_t slot;
    uint8_t res;
    uint8_t code;
    uint8_t any;
    uint8_t flag;
    struct t2_rec s;
    int16_t i;
    flag = 1;
    memset(&s, 0, 0x2b);
    code = 0x10;
    switch ((uint8_t)c) {
    case 1:
        swipe_dma1_stop();
        track2_symbol_accept(swipe_rx_dir_mode, 0);
        break;
    case 5:
        if (swipe_char_buf_fresh_flag == 1) {
            swipe_dma1_stop();
            if (!craft_session_active && !(ui_cardslot_flags.b.lo & 0x08))
                track2_symbol_accept(swipe_rx_dir_mode, 1);
            else
                track2_symbol_accept(swipe_rx_dir_mode, 0);
        }
        any = 0;
        for (i = 1; i < 40; i++) {
            if (swipe_char_buf[i]) {
                any = 1;
                break;
            }
        }
        if (any == 1) {
            res = expiry_compare_rtc(swipe_char_buf, swipe_rx_fs_idx, swipe_rx_es_idx, &slot);
            if (res == 1)
                code = 8;
            else {
                if (card_type_tbl.card36[slot].f & 8)
                    code = 2;
                else
                    code = 4;
                s.a = slot;
                s.b = res;
                memcpy(s.buf, swipe_char_buf, 0x28);
                s.c = swipe_rx_es_idx;
            }
        }
        break;
    case 2:
    case 3:
    case 4:
    case 6:
    case 0x10:
        break;
    default:
        flag = 0;
        break;
    }
    if (flag == 1) {
        if (code != 0x10)
            cmd_bus_lock_dispatch_hdlr(code, &s);
        else
            cmd_bus_lock_dispatch_hdlr(code, &c);
    }
}
