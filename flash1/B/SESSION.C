/* SESSION.C -- from src/flash1/dl_b/dl_session.c */
#pragma SEG(CONST,CODE)
/* dl_session.c -- FLASH1 image B ("Download Appl 0.95"): one banked object (chip 5000-634b): the application entry chain and
 * event dispatch, the download session state machine, and the session strings that close it. */
/* FLASH1 image B ("Download Appl 0.95"): application entry chain and event dispatch (5000-51a7).
 * SC180-compiled C: frameless entries (no locals, no arguments) and one ix-framed switch. */
#include <STDINT.H>
#include "CPUZ180.H"
#include "DLBCELLS.H"


extern void display_out_of_service(void);
extern void eecfg_read_dla_sel(uint8_t *p);
extern void dl_agent_init(void);
extern void dl_progress_enter_state9(void);
extern void dl_block_commit(void);
extern void dl_blocks_restore(uint16_t v);

/* 5000 dl_main_loop -- one-time display_out_of_service, then dl_wdog_strobe forever */
void dl_main_loop(void)
{
    display_out_of_service();
    for (;;)
        dl_wdog_strobe();
}

/* 5009 dl_appl_start -- initialise 807a/8027, fill dl_nv_crc from dl_crc16_far, run eecfg_write_byte23 / eecfg_write_byte74, enter the main loop */
void dl_appl_start(void)
{
    dl_target_region = 4;
    dl_nv_phase = 0;
    dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
    eecfg_write_byte23(dl_nv_phase);
    eecfg_write_byte74(dl_target_region);
    dl_main_loop();
}

/* 5046 dl_select_active_copy -- ask eecfg_read_dla_sel (-> dl_nv_alt) which copy of this image runs, select reset-window sector D (1) or E (2) */
void dl_select_active_copy(void)
{
    eecfg_read_dla_sel(&dl_nv_alt);
    if (dl_nv_alt == 0)
        dl_c0_shadow = 1;
    else
        dl_c0_shadow = 2;
    dl_state_next = dl_st_wait_b;
}

/* 5067 dl_session_reset -- zero the e083/e085/e087 counters, reset the serial state machine, point e0d8/e0d4 at dl_state_idle */
void dl_session_reset(void)
{
    dl_timeout_ticks = 0;
    dl_timer16a = 0;
    dl_timer16b = 0;
    dl_xm_init();
    dl_state_fn = dl_state_idle;
    dl_state_fn2 = dl_state_idle;
    dl_agent_init();
    dl_xm_init();
}

/* 5096 dl_progress_act -- act on dl_progress.state (3..0x14), then clear it and reseal the record */
void dl_progress_act(uint8_t arg)
{
    switch (dl_progress.state) {
    case 3:
        dl_progress.active = 0;
        dl_progress.page_bitmap = 0;
        dl_progress.addr2 = 0;
        break;
    case 8:
        dl_progress_enter_state9();
        if (arg == 1)
            dl_blocks_restore(arg);
        dl_progress.active = 0;
        dl_progress.page_bitmap = 0;
        dl_progress.addr2 = 0;
        break;
    case 0x0a:
        dl_block_commit();
    case 6:
    case 7:
    case 0x0c:
        if (arg == 1)
            dl_blocks_restore(arg);
        break;
    case 0x0e:
        dl_progress_enter_state14(arg);
    case 0x0f:
        dl_progress_step15(arg);
    case 0x11:
        if (arg == 1)
            dl_crc_table_write(arg);
    case 0x12:
        if (arg == 1)
            dl_blocks_restore(arg);
        break;
    case 0x13:
        eecfg_write_dla_sel(dl_nv_alt);
        break;
    case 0x14:
        eecfg_write_byte74(dl_target_region);
        break;
    default:
        break;
    }
    dl_progress.state = 0;
    dl_progress_seal(&dl_progress);
}

/* dl_session.c -- "Download Appl 0.95" (second flash chip, sector D): the download session state machine.
 *
 * The application runs as a chain of state handlers: dl_dispatch_event latches the two pending event bytes and
 * calls the current handler through dl_state_fn; a handler reacts to the latched link/data event, arms the
 * tick-down timer dl_timeout_ticks and installs the next handler. The progress record dl_progress is
 * CRC-sealed into dl_progress_saved after every change; the parameter block dl_nv_body (0x7f bytes) is
 * sealed into dl_nv_crc the same way. Logical addresses 0000-ffff; the image is linked at 0000.
 */
#include <STDINT.H>
#include <string.h>
#include <CPUZ180.H>
#include "DLSESSIO.H"
extern uint16_t dl_block_copy_in(uint16_t dst_off, uint32_t src, uint32_t len);

/* ---------------------------------------------------------------- dl_session_begin (51a8) */
void dl_session_begin(void)
{
    uint8_t ok;
    uint8_t rc;

    if (!(in0(0x40) & 0x20)) {
        if (eecfg_read_byte74(&dl_target_region) && dl_target_region) {
            eecfg_write_sig18(0);
            dl_target_region = 0;
            dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
            dl_flag_fffe = 0;
        }
        dl_rx_flag_f55a = 0;
        return;
    }
    dl_status_block_check();
    if (dl_target_region == 4)
        dl_main_loop();
    ok = dl_crc_table_load(1);
    if (dl_target_region) {
        dl_p40_sel_bits_set2();
        dl_block_bits_sync();
        rc = dl_progress_sync();
        if (rc == 1)
            dl_progress_act(ok);
    } else if (dl_nv_phase == 0) {
        dl_progress.active = 0;
        dl_progress_seal(&dl_progress);
        dl_block_bits_clear();
    }
    if (ok == 1) {
        if (dl_target_region == 0)
            return;
        if (dl_crc_table_scan(3) == 0) {
            dl_session_end(0);
            return;
        }
        if (dl_nv_phase == 1) {
            dl_nv_phase = 2;
            dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
            eecfg_write_byte23(dl_nv_phase);
        }
        dl_state_next = dl_st_wait_b;
    } else if (dl_target_region) {
        dl_block_bits_clear();
        dl_nv_phase = 2;
        eecfg_write_byte23(dl_nv_phase);
        dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
        dl_state_next = dl_st_wait_a;
        dl_crc_table_scan(1);
    } else {
        if (dl_crc16_far(0, dl_crc_table, 0x200, 0) != dl_crc_table_crc)
            dl_appl_start();
    }
}

/* ---------------------------------------------------------------- dl_progress_seal (5313) */
void dl_progress_seal(dl_progress_t *p)
{
    p->crc = dl_crc16_far(0, p, 0x18, 0);
    dl_progress_saved = *p;
}

/* ---------------------------------------------------------------- dl_dispatch_event (5357) */
void dl_dispatch_event(void)
{
    dl_irq_disable();
    dl_evt_data = dl_evt_data_pending;
    dl_evt_link = dl_evt_link_pending;
    dl_evt_data_pending = 0;
    dl_evt_link_pending = 0;
    dl_crit_exit();
    (*dl_state_fn)();
}

/* ---------------------------------------------------------------- dl_state_idle (5378) */
void dl_state_idle(void)
{
}

/* ---------------------------------------------------------------- dl_sched_next_state (5379) */
void dl_sched_next_state(void)
{
    dl_timeout_ticks = 200;
    dl_state_fn = dl_state_next;
}

/* ---------------------------------------------------------------- dl_st_wait_a (538d) */
void dl_st_wait_a(void)
{
    if (dl_timeout_ticks == 0) {
        dl_xm_tx_start();
        dl_timeout_ticks = 4000;
        dl_state_fn = dl_st_dial_a;
    }
}

/* ---------------------------------------------------------------- dl_st_dial_a (53b3) */
void dl_st_dial_a(void)
{
    uint8_t n;

    if (dl_evt_link == 0x20) {
        if (dl_link_status == 0) {
            dl_state_fn = dl_st_dial_wait_a;
            n = dl_msg_build_type4(dl_dial_pos);
            dl_dial_pos += n;
            dl_xm_tx_block(n);
            dl_timeout_ticks = 6000;
        } else
            dl_session_abort(4);
    } else if (dl_evt_link == 1)
        dl_session_abort(4);
    else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_st_dial_wait_a (5436) */
void dl_st_dial_wait_a(void)
{
    if (dl_evt_link == 8) {
        if (dl_link_status == 0) {
            dl_xm_send_eot();
            dl_state_fn = dl_st_connect_wait_a;
            dl_timeout_ticks = 8000;
        } else if (dl_link_status == 5 || dl_link_status == 2)
            dl_session_abort(4);
    } else if (dl_evt_link == 0x20) {
        if (dl_link_status == 1)
            dl_session_abort(4);
    } else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_st_connect_wait_a (54a3) */
void dl_st_connect_wait_a(void)
{
    if (dl_evt_link == 0x80) {
        dl_xm_rx_start();
        dl_state_fn = dl_st_rx_table;
        dl_timeout_ticks = 6000;
        dl_progress.addr2 = 0;
        dl_progress.active = 0;
        dl_progress.page_bitmap = 0;
        dl_progress.state = 1;
        dl_progress_seal(&dl_progress);
    } else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_st_rx_table (54ff) */
void dl_st_rx_table(void)
{
    uint8_t *pkt;

    if (dl_evt_data == 2) {
        dl_timeout_ticks = 50000;
        pkt = dl_xm_buf_rd_advance(10);
        if (pkt) {
            if (*pkt == 4) {
                if (dl_rx_remaining >= 0x202 && dl_rx_status == 0)
                    dl_rx_crc_table();
                dl_state_fn = dl_st_rx_ready;
            } else if (*pkt == 2) {
                dl_xm_send_ack();
                do {
                } while (dl_xm_is_idle() == 0);
                dl_busy_wait(6000);
                dl_nv_result = 3;
                dl_session_abort(3);
            } else
                dl_session_abort(4);
        }
        if (dl_rx_status == 0)
            dl_xm_send_ack();
        else
            dl_session_abort(4);
    } else if (dl_timeout_ticks == 0 || dl_evt_data == 4)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_rx_crc_table (55c4) */
void dl_rx_crc_table(void)
{
    uint8_t *pkt;

    pkt = dl_xm_buf_rd_advance(0x202);
    if (pkt) {
        display_puts_pad_to(dl_str_rx_crc_table, 0, 0x13);
        memcpy(dl_crc_table, pkt, 0x202);
    }
}

/* ---------------------------------------------------------------- dl_st_rx_ready (560e) */
void dl_st_rx_ready(void)
{
    uint8_t one;

    if (dl_evt_data == 2) {
        dl_timeout_ticks = 50000;
        if (dl_rx_remaining >= 0x202 && dl_rx_status == 0)
            dl_rx_crc_table();
        if (dl_rx_status == 0)
            dl_xm_send_ack();
        if (dl_rx_status == 4)
            dl_session_abort(4);
    } else if (dl_evt_data == 4) {
        if (dl_crc_table_scan(2) == 1) {
            memcpy(dl_crc_table_copy, dl_crc_table, 0x202);
            dl_crc_table_ok = dl_crc_table_ok2 = 1;
            dl_timeout_ticks = 200;
            dl_state_fn = dl_st_wait_b;
            dl_state_next = dl_st_wait_b;
            dl_xm_init();
            dl_xm_idle();
            dl_modem_r3_00();
            if (dl_nv_mode_8074 == 1)
                dl_asci1_config(1);
            else
                dl_asci1_config(2);
        } else {
            memcpy(dl_crc_table_copy, dl_crc_table, 0x202);
            dl_crc_table_ok = dl_crc_table_ok2 = 1;
            one = 1;
            dl_progress_enter_state14(one);
            dl_progress_step15(one);
            dl_crc_table_write(one);
            dl_progress_enter_state18(one);
            dl_session_end(0);
        }
    } else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_st_wait_b (5734) */
void dl_st_wait_b(void)
{
    if (dl_timeout_ticks == 0) {
        dl_xm_tx_start();
        dl_timeout_ticks = 4000;
        dl_state_fn = dl_st_dial_b;
    }
}

/* ---------------------------------------------------------------- dl_st_dial_b (575a) */
void dl_st_dial_b(void)
{
    uint8_t n;

    if (dl_evt_link == 0x20) {
        if (dl_link_status == 0) {
            dl_state_fn = dl_st_dial_wait_b;
            n = dl_msg_build_status_bits(dl_dial_pos);
            dl_dial_pos += n;
            dl_xm_tx_block(n);
            dl_timeout_ticks = 6000;
        } else
            dl_session_abort(4);
    } else if (dl_evt_link == 1)
        dl_session_abort(4);
    else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_state_idle_b (57dd) */
void dl_state_idle_b(void)
{
}

/* ---------------------------------------------------------------- dl_st_dial_wait_b (57de) */
void dl_st_dial_wait_b(void)
{
    if (dl_evt_link == 8) {
        if (dl_link_status == 0) {
            dl_xm_send_eot();
            dl_state_fn = dl_st_connect_wait_b;
            dl_timeout_ticks = 10000;
        } else
            dl_session_abort(4);
    } else if (dl_evt_link == 0x20) {
        if (dl_link_status == 1)
            dl_session_abort(4);
    } else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_st_connect_wait_b (583d) */
void dl_st_connect_wait_b(void)
{
    if (dl_evt_link == 0x80) {
        dl_xm_rx_start();
        dl_state_fn = dl_st_rx_blocks;
        dl_timeout_ticks = 6000;
        dl_progress.state = 1;
        dl_progress_seal(&dl_progress);
    } else if (dl_timeout_ticks == 0) {
        dl_session_abort(4);
        dl_progress.state = 0;
        dl_progress_seal(&dl_progress);
    }
}

/* ---------------------------------------------------------------- dl_rx_block_handler (5890) */
void dl_rx_block_handler(void)
{
    uint32_t newaddr;
    uint8_t *pkt;
    char buf[20];

    pkt = dl_xm_buf_rd_advance(10);
    if (pkt) {
        switch (*pkt) {
        case 1:
            dl_progress.blk = pkt[1];
            if (dl_dla_page[dl_nv_alt] == pkt[1]) {
                dl_session_abort(4);
                return;
            }
            dl_progress.addr = pkt[1];
            dl_progress.addr <<= 12;
            dl_progress.blk_crc = pkt[2];
            dl_progress.blk_crc |= (uint16_t)pkt[3] << 8;
            display_puts_pad_to(dl_str_rx_block, 0, 0x13);
            fmt_u32_radix(buf, (uint32_t)pkt[1], 10);
            display_puts_pad_to(buf, 0x10, 0x13);
            if (dl_progress.addr < 0xd0000L && dl_target_region == 0) {
                dl_target_region = 1;
                dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
                dl_progress.state = 0x14;
                dl_progress_seal(&dl_progress);
                eecfg_write_byte74(dl_target_region);
            } else if (dl_progress.addr >= 0xd0000L && dl_target_region != 2) {
                dl_target_region = 2;
                dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
                dl_progress.state = 0x14;
                dl_progress_seal(&dl_progress);
                eecfg_write_byte74(dl_target_region);
            }
            if (dl_progress.active == 1) {
                dl_u32_seg_base_store(dl_progress.addr, &newaddr);
                if (newaddr != dl_progress.addr2) {
                    dl_progress.state = 0xc;
                    dl_progress_seal(&dl_progress);
                    dl_blocks_write_clean(dl_progress.addr2);
                    dl_progress.addr2 = newaddr;
                    dl_progress.state = 3;
                    dl_progress_seal(&dl_progress);
                    dl_block_copy_in(0, newaddr, 0x10000L);
                    dl_sector_erase(newaddr, 8);
                    dl_timeout_ticks = 50000;
                    dl_progress.state = 6;
                } else
                    dl_progress.state = 7;
                dl_progress_seal(&dl_progress);
            } else {
                dl_wdog_strobe();
                dl_progress.active = 1;
                dl_progress.page_bitmap = 0;
                dl_u32_seg_base_store(dl_progress.addr, &dl_progress.addr2);
                dl_progress.state = 3;
                dl_progress_seal(&dl_progress);
                dl_block_copy_in(0, dl_progress.addr2, 0x10000L);
                dl_sector_erase(dl_progress.addr2, 8);
                dl_progress.state = 6;
                dl_progress_seal(&dl_progress);
                dl_timeout_ticks = 50000;
            }
            dl_state_fn = dl_st_rx_data;
            if (dl_progress.addr & 0xff)
                dl_rx_status = 4;
            phys_to_bank_window(dl_progress.addr, &dl_progress.w4, &dl_progress.b2);
            dl_progress_seal(&dl_progress);
            dl_rx_remaining -= 10;
            break;
        case 2:
            dl_xm_send_ack();
            do {
            } while (dl_xm_is_idle() == 0);
            dl_busy_wait(6000);
            dl_nv_result = 3;
            dl_session_abort(3);
            break;
        case 0x1a:
            if (dl_progress.active == 1) {
                dl_progress.state = 0xc;
                dl_progress_seal(&dl_progress);
                dl_blocks_write_clean(dl_progress.addr2);
                dl_progress.addr2 = 0;
                dl_progress.state = 2;
                dl_progress.active = 0;
                dl_progress_seal(&dl_progress);
            }
            display_puts_pad_to(dl_str_rx_eod, 0, 0x13);
            dl_session_abort(4);
            dl_rx_remaining--;
            break;
        default:
            dl_rx_remaining--;
            break;
        }
    }
}

/* ---------------------------------------------------------------- dl_st_rx_blocks (5c75) */
void dl_st_rx_blocks(void)
{
    if (dl_evt_data == 2) {
        dl_timeout_ticks = 50000;
        dl_rx_block_handler();
        if (dl_rx_status == 0)
            dl_xm_send_ack();
        if (dl_rx_status == 4)
            dl_session_abort(4);
    } else if (dl_evt_data == 4)
        dl_rx_eod();
    else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_rx_block_write (5cca) */
void dl_rx_block_write(uint16_t len)
{
    uint8_t *pkt;

    pkt = dl_xm_buf_rd_advance(len);
    if (dl_crc16_far(0, pkt, len, 0) != dl_progress.blk_crc) {
        display_puts_pad_to(dl_str_rx_corrupt, 0, 0x13);
        dl_session_abort(4);
        dl_rx_remaining = 0;
        return;
    }
    dl_progress.rx_ptr = pkt;
    dl_progress.state = 0xa;
    dl_progress_seal(&dl_progress);
    dl_flash_write_block(pkt, dl_progress.addr, 0x1000);
    dl_page_bit_set(dl_progress.addr2, dl_progress.addr);
    dl_crc_table_update(dl_progress.addr, dl_progress.blk_crc);
    dl_state_fn = dl_st_rx_blocks;
    dl_block_bit_clear(dl_progress.addr);
    dl_rx_remaining -= len;
    dl_progress.addr += len;
    dl_progress.state = 7;
    dl_progress_seal(&dl_progress);
    phys_to_bank_window(dl_progress.addr, &dl_progress.w4, &dl_progress.b2);
}

/* ---------------------------------------------------------------- dl_rx_eod (5dfb) */
void dl_rx_eod(void)
{
    uint8_t one;

    dl_timeout_ticks = 100;
    dl_wdog_strobe();
    if (dl_progress.active == 1) {
        dl_progress.state = 0xc;
        dl_blocks_write_clean(dl_progress.addr2);
        dl_progress.active = 0;
        dl_progress.state = 0;
        dl_progress_seal(&dl_progress);
    }
    dl_wdog_strobe();
    one = 1;
    dl_progress_enter_state14(one);
    dl_progress_step15(one);
    dl_crc_table_write(one);
    dl_progress_enter_state18(one);
    dl_progress.state = 0;
    dl_progress_seal(&dl_progress);
    dl_line_release();
    dl_crc_table_scan(5);
    if (dl_block_bits_all_clear() == 1)
        dl_session_end(0);
    else
        dl_session_abort(3);
}

/* ---------------------------------------------------------------- dl_st_rx_data (5eaa) */
void dl_st_rx_data(void)
{
    if (dl_evt_data == 2) {
        while (dl_rx_remaining >= 0x1000 && dl_rx_status == 0)
            dl_rx_block_write(0x1000);
        dl_timeout_ticks = 50000;
        if (dl_rx_status == 0)
            dl_xm_send_ack();
        if (dl_rx_status == 4)
            dl_session_abort(4);
    } else if (dl_evt_data == 4)
        dl_rx_eod();
    else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_st_wait_c (5f17) */
void dl_st_wait_c(void)
{
    if (dl_timeout_ticks == 0) {
        dl_xm_tx_start();
        dl_state_fn = dl_st_dial_c;
        dl_timeout_ticks = 50000;
    }
}

/* ---------------------------------------------------------------- dl_st_dial_c (5f3d) */
void dl_st_dial_c(void)
{
    uint16_t n;

    if (dl_evt_link == 0x20) {
        if (dl_link_status == 0) {
            n = dl_dial_put_8();
            dl_timeout_ticks = 50000;
            dl_xm_tx_block(n);
            dl_state_fn = dl_st_dial_wait_c;
        }
    } else if (dl_evt_link == 1 || dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_st_dial_wait_c (5f9c) */
void dl_st_dial_wait_c(void)
{
    if (dl_evt_link == 8) {
        if (dl_link_status == 0) {
            dl_xm_send_eot();
            dl_state_fn = dl_st_connect_wait_c;
            dl_timeout_ticks = 3000;
        } else if (dl_link_status == 2 || dl_link_status == 5)
            dl_session_abort(4);
    } else if (dl_timeout_ticks == 0)
        dl_session_abort(4);
}

/* ---------------------------------------------------------------- dl_st_connect_wait_c (5ff1) */
void dl_st_connect_wait_c(void)
{
    if (dl_evt_link == 0x80 || dl_timeout_ticks == 0)
        dl_session_end(0);
}

/* ---------------------------------------------------------------- dl_redial_schedule (600f) */
void dl_redial_schedule(uint32_t ticks)
{
    dl_state_fn = dl_state_idle;
    dl_xm_init();
    dl_callback_after(ticks);
    display_label_u32(dl_str_redial, (uint32_t)dl_nv_retries, 10, 1);
}

/* ---------------------------------------------------------------- dl_redial_decide (6054) */
void dl_redial_decide(void)
{
    if (dl_nv_retry_max == 0) {
        dl_redial_schedule((long)((uint16_t)dl_nv_delay_min * 60 + dl_nv_delay_sec) * 100);
    } else if (dl_nv_retries < dl_nv_retry_max) {
        dl_nv_retries++;
        dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
        dl_redial_schedule((long)((uint16_t)dl_nv_delay_min * 60 + dl_nv_delay_sec) * 100);
    } else if (dl_nv_delay_sec != 0) {
        dl_redial_schedule((long)dl_nv_delay_sec * 360000L);
    } else
        dl_appl_start();
}

/* ---------------------------------------------------------------- dl_session_abort (6106) */
void dl_session_abort(uint8_t code)
{
    int i = 0;

    switch (code) {
    case 3:
    case 4:
        dl_xm_tx_abort();
        dl_xm_idle();
        break;
    }
    if (dl_target_region == 0)
        dl_session_end(code);
    else {
        for (i = 0; i < 10000; i++)
            ;
        dl_line_release();
        dl_redial_decide();
    }
}

/* ---------------------------------------------------------------- dl_session_end (616e) */
void dl_session_end(uint8_t code)
{
    unsigned int i;
    uint8_t acc;
    uint8_t k;
    uint8_t buf[32];
    uint8_t *p;

    dl_rx_flag_f55a = 0;
    dl_progress.state = 0;
    dl_progress_seal(&dl_progress);
    if (code == 0) {
        eecfg_read_blk42(buf);
        p = buf + (dl_dla_page[0] >> 3);
        acc = 0;
        for (k = 0; k < 4; k++)
            acc |= *p++;
        if (strncmp(dl_nv_tag_a, dl_nv_tag_b, 4) && acc) {
            dl_nv_alt = (~dl_nv_alt) & 1;
            dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
            dl_progress.state = 0x13;
            dl_progress_seal(&dl_progress);
            eecfg_write_dla_sel(dl_nv_alt);
        }
    }
    if (dl_target_region) {
        dl_flag_fffe = 0;
        dl_target_region = 0;
        dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
        dl_progress.state = 0x14;
        dl_progress_seal(&dl_progress);
        eecfg_write_byte74(dl_target_region);
    }
    if (code == 0) {
        dl_nv_phase = 0;
        dl_nv_result = 0x10;
        dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
        eecfg_write_byte23(dl_nv_phase);
    } else {
        dl_nv_result = code;
        dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
    }
    for (i = 0; i < 10000; i++)
        ;
    dl_line_release();
    dl_ram_restart_app(1);
}

/* display strings of the session module (chip 6300-634b): defined here, in chip order, so they follow the
 * module's code as the ROM has them */
#pragma SEG(DATA,CODE)
char dl_str_rx_crc_table[] = "Received CRC table";
char dl_str_rx_block[] = "Received Block:";
char dl_str_rx_eod[] = "Received EOD:";
char dl_str_rx_corrupt[] = "Rx corrupted block";
char dl_str_redial[] = "Redial ";
#pragma SEG(DATA,DATA)

/* RAM of this module, placed by the link in the segments named with the declarations in dl_session.h */
void   (*dl_state_fn)(void);        /* e0d8 */
void   (*dl_state_next)(void);      /* e0d6 */
void   (*dl_state_fn2)(void);       /* e0d4 */
uint8_t  dl_evt_link;               /* e0d3 */
uint8_t  dl_evt_data;               /* e0d2 */
dl_progress_t dl_progress;          /* f53f */
uint8_t  dl_flag_fffe;              /* fffe */
