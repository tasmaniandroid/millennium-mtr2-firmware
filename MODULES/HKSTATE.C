/* HKSTATE.C -- Hook-state (807c) dispatch and hook count/compare handlers, startup state handler.
 * 10 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_dl_settings_commit
	.public	_dl_settings_load_defaults
	.public	_startup_state_handler
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void sched_timer_snapshot_setup();
extern void config_blk_b2dc_init_cksum();
extern void config_blk_b340_init_cksum();
extern uint8_t periph_phase_request_push();
extern uint8_t periph_cmd_start_by_bits();
extern uint8_t periph_txq_put_char(uint8_t ch);
extern void cdr_summary_tmr_select();
uint8_t config_block_rw(void *src, uint8_t off, uint16_t len);
extern int16_t config_load();
extern void stats_block_flush_if_dirty();
extern uint16_t crc16_calc_buf_bank51();
extern void dl_timer_cancel_reset(void);
extern int dl_schedule_timer_arm();
extern void config_sel_init_b();
extern void config_sel_init_default();
extern void config_apply_default_sel();
extern void ncc_table5e_code_download(void);

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "DT6.H"
#include "CFGTYPE.H"
#include "CDRRECT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CDRSUM.H"
#include "CFGDEF.H"
#include "CFGPOLL.H"
#include "CFGSEL.H"
#include "DIASTR.H"
#include "EEPCFGRW.H"
#include "ERRCTR.H"
#include "EVTFLAG.H"
#include "HKSTATE.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "KUTIL.H"
#include "PERLINK.H"
#include "RNGREC.H"
#include "STABLOCK.H"
#include "VFDDRV.H"
/* prototypes from HWBOOT.H, NCCSESS.H, PERTXQ.H, SIONCC1.H, TMRSLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void boot_nvram_restore_q_init(uint8_t warm);
extern void stat_flags_update_by_op(uint8_t op, uint16_t val);

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

extern uint8_t crc16_table_calc(uint16_t len, uint8_t *data, uint16_t *crc);
extern uint8_t get_install_mode(void);
extern uint8_t  ncc_queue_pending();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void  periph_rx_frame_handle();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t  rtc_epoch_to_datetime();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t timer_slot_start(uint8_t task, uint16_t evbits, const uint16_t arg3, uint16_t ticks_or_ptr, uint16_t a5, uint32_t *a6);

/* ---- functions defined in this module ---- */
uint16_t startup_state_handler(void);
void hook_boot_stage_dispatch(void);
void hook_boot_stage_clr_check(void);
void hook_count_match_event_flag(void);
void hook_count_compare(void);
void hook_count_done_reset_cfg(void);
struct dt6 rtc_datetime_after(int16_t secs);
void dl_settings_seal(void);
void dl_settings_commit(void);
void dl_settings_load_defaults(void);

uint16_t startup_state_handler(void)
{
    /* frame locals at fn scope so SC180 gives each a distinct slot (ROM frame = -5):
     * order chosen so status lands at ix-5:ix-4, sum at ix-3, nibval at ix-2:ix-1 (CR6). */
    uint16_t nibval;            /* ix-2:ix-1 (9721 BCD value)  */
    volatile uint8_t fsum;      /* ix-3      (C2 sum8 spill)   */
    uint16_t status;            /* ix-5:ix-4 (status word, declared last -> sp+0) */
    event_grp23.b.queue_events |= (event_grp0.b.ctl_events & 1);   /* fold "pending bit0" into cause bits (in place, c00d) */
    boot_stage_flags |= event_grp23.b.queue_events;

    /* -- A) config load request -- */
    if (event_grp0.b.ctl_events == 0x80) {
        config_load();                 /* -> config/config.c: validates image, in-service decision */
        return 0;                      /* ROM 6b83: ld hl,0; jp 7125 */
    }
    /* -- B) restart/commit branch (ROM 6b99; emitted BEFORE C) -- */
    else if ((event_grp23.b.queue_events & 4) && (terminal_status & 0x80)) {
        config_apply_default_sel();
        config_sel_init_b();
        config_sel_init_default();
        task_swap_byte1(3, 0);
        ring_flags.b.craft_error_flags |= 1;
        stat_flags_update_by_op(0x3f, 0);
        if (ui_cardslot_flags.b.lo & 0x80) {
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x40;
            task_signal(TASK_DLA, 0x800);
        }
        ui_cardslot_flags.w &= 0xf728;
        return 0;                          /* ROM 6bef: ld hl,0; jp epilogue */
    }
    /* -- C) boot sequence -- */
    else {
        if (terminal_status & 0x80)           /* ROM 6bf6: fault 23 (RAM defective, public alarm-table label) latched -> return 0 */
            return 0;
        {

            /* C1: cause classification (ROM 6c09; hard-restart emitted before warm) */
            if (event_grp23.b.queue_events & 2) {
                /* events&2: hard-restart cause */
                task_clear_flags(TASK_STARTUP, 1);
                periph_txq_put_char(0x3d);           /* post event/error 0x3d */
                ring_flags.b.craft_error_flags |= 8;
                ncc_dla_state_flags.b.lo |= 1;
                boot_stage_flags |= BSF_RESET_HANDLED;
            } else if (event_grp23.b.queue_events & 1) {
                /* warm-start bookkeeping */
                ui_cardslot_flags.b.lo &= 0xfe;
                startup_state_flags = 1;
                *(unsigned long *)RA_timer_now_adjust = 0;
                pm_902f.w = 0;
                boot_stage_flags |= BSF_RESET_HANDLED;
            }

            /* C2: events&3 -> validate saved RAM records, then derive status */
            if ((event_grp23.b.queue_events & 3) != 0) {
                /* record @b2d8: payload b3cd len 0x3a, tag '5' */
                fsum = sum8_buf((cdr_call_record_buf.raw + 1), 0x3a);
                if (rec_b2d8_hdr.p != cdr_call_record_buf.raw || rec_b2d8_hdr.p[0] != fsum || cdr_call_record_buf.raw[1] != '5')
                    rec_b2d8_hdr.p = 0;
                /* record @b2d6: payload b392 len 0x3a, tag '5' */
                fsum = sum8_buf(((uint8_t *)&cdr_open_record_buf + 1), 0x3a);
                if (rec_b2d6_hdr.p != (uint8_t *)&cdr_open_record_buf || rec_b2d6_hdr.p[0] != fsum || ((uint8_t *)&cdr_open_record_buf)[1] != '5')
                    rec_b2d6_hdr.p = 0;
                /* record @b2d4: payload b340 len 0x51, tag '8' */
                fsum = sum8_buf((call_stats_record_buf.raw + 1), 0x51);
                if (call_stats_record_ptr.p != call_stats_record_buf.raw || call_stats_record_buf.raw[1] != '8' || call_stats_record_buf.raw[0] != fsum)
                    call_stats_record_ptr.p = 0;

                ring_header_init(1);                      /* opaque */

                /* b2d4 invalid and flag 2 set -> re-initialise the b340 config block checksum */
                if (call_stats_record_ptr.p == 0 && (ui_cardslot_flags.b.lo & 2))
                    config_blk_b340_init_cksum();                  /* no arg; A=2 from the &2 test */
                ui_cardslot_flags.b.lo &= 0xfd;

                /* record @b2d2: payload b2dc len 0x63, tag '%' */
                fsum = sum8_buf(&startup_rec_b2db_buf[1], 0x63);
                if (rec_b2d2_hdr.p != startup_rec_b2db_buf || startup_rec_b2db_buf[1] != '%' || startup_rec_b2db_buf[0] != fsum)
                    rec_b2d2_hdr.p = 0;
                else if (rec_b2d2_hdr.p == 0 && (ui_cardslot_flags.b.lo & 4))
                    config_blk_b2dc_init_cksum();                      /* ROM: else of validation (jr past on invalid) */
                ui_cardslot_flags.b.lo &= 0xfb;

                if (craft_session_active == 0)
                    config_sel_init_b();                      /* ROM 6d77: call 43c0, no arg */

                if (startup_state_flags & 1)
                    ui_cardslot_flags.b.lo &= 0xfe;

                if (ui_cardslot_flags.b.lo & 1) {
                    boot_stage_flags |= 0x10;       /* ROM 6d93: 970a |= 0x10 (byte) */
                    ring_flags.b.craft_error_flags |= 0x40;
                } else {
                    *(unsigned long *)RA_nvram_time_window_ref = *(unsigned long *)0x0024;   /* R-U32 4-byte copy 0024->c047 */
                }

                /* report the two stored records */
                if (rec_b2d8_hdr.p != 0) {            /* ROM 6db0: hdr!=0 branch first (fall-through) */
                    sched_locked_delta_update((rec_b2d8_hdr.p + 1) + 0x33, rec_b2d8_hdr.p, (rec_b2d8_hdr.p + 1)[0x33] | 0x80);
                    ncc_dla_state_flags.b.lo |= 2;
                } else {
                    if ((event_grp23.b.queue_events & 1) == 0) {
                        sched_timer_snapshot_setup(&call_stats_record_buf.f.sched_snapshot_record_buf, pm_902f.w);   /* ROM reads 902f 16-bit */
                        periph_txq_put_char(0x35);                 /* post event/error 0x35 */
                    }
                }
                if (rec_b2d6_hdr.p != 0) {
                    sched_locked_delta_update((rec_b2d6_hdr.p + 1) + 0x33, rec_b2d6_hdr.p, (rec_b2d6_hdr.p + 1)[0x33] | 0x80);
                    ncc_dla_state_flags.b.lo |= 2;
                }
            }

            /* C3 (ROM 6e3f): event_grp23 bit2 -> c034 bit2 (byte RMW, not c033) */
            if (event_grp23.b.queue_events & 4)
                ring_flags.b.craft_error_flags |= 4;

            /* C4 gate 1 (ROM 6e4f) */
            if ((boot_stage_flags & 0x4a) == 0x0a) {
                boot_stage_flags |= 0x40;
                periph_txq_put_char(0x34);
            }
            /* C4 gate 2 (ROM 6e68): go-live -> derive a status word, then service it */
            if ((boot_stage_flags & 0xac) == 0x8c) {
                boot_stage_flags |= 0x20;
                ring_flags.w |= 0x0130;
                cdr_summary_tmr_select();
                call_event_hold_flag = 0;
                status = 0;
                stats_block_flush_if_dirty((void *)&status);
                if (get_install_mode() == 2 || get_install_mode() == 3) {
                    task_flags_mask_sig_wrap(TASK_PERIPH_POLL);
                    if (ui_cardslot_flags.b.ncc_call_req_flags & 0x40) {
                        periph_phase_request_push(0x0b);
                        ncc_busy_flag_970b = 0;
                        ncc_call_event_counter = 0;
                        ncc_call_idle_counter_b = 0;
                        ncc_tx_suppress_flag = 0;
                        ncc_call_req_active_flag = 0;
                    }
                    periph_cmd_start_by_bits(2);
                }
                if (config_image.startup_select_char) {
                    vfd_put_char(0x1a);
                    vfd_put_char(config_image.startup_select_char);
                }
                vfd_ctrl_cmd(0x14, 0);
                if (boot_stage_flags & 1)
                    event_flag_set_counted(0x101, 0);
                else if (!(ui_cardslot_flags.b.lo & 8))
                    periph_rx_frame_handle(2);
                if      (terminal_cond == 8)   terminal_cond_msg_id = 0x182b;
                else if (terminal_cond == 7)   terminal_cond_msg_id = 0x182a;
                else if (terminal_cond == 0xb) terminal_cond_msg_id = 0x1829;
                else if (terminal_cond != 0xa) terminal_cond_msg_id = 0;
                if (terminal_cond_msg_id)
                    error_report(terminal_cond_msg_id);
                if (!(ncc_dla_state_flags.b.lo & 1))
                    status |= 0x2000;
                if (ui_cardslot_flags.b.ncc_call_req_flags & 8) {
                    event_flag_set_counted(0x16, 0);
                    ui_cardslot_flags.b.ncc_call_req_flags &= 0xf7;
                }
                if (ui_cardslot_flags.b.ncc_call_req_flags & 4)
                    status = 0x1000;
                if (ncc_queue_pending(RA_ncc_alarm_queue, 0))
                    status |= 0x2800;
                if (ncc_queue_pending(RA_ncc_maint_queue, 0))
                    status |= 0x40;
                stat_flags_update_by_op(0x3f, 0);
                hook_boot_stage_dispatch();
                if (status) goto L70c2;
                if ((terminal_status & 0xe0) && !(ui_cardslot_flags.b.lo & 8)) {
                    event_flag_set_counted(8, 0);
                    status = 0x2800;
                    goto L70c2;
                }
                if (ui_cardslot_flags.b.lo & 1)
                    goto L70c2;
                if (terminal_cond == 1
                    || *(volatile char *)&config_hook_count > 0
                    || (boot_stage_flags & 1)) {
                    task_signal(TASK_DLA, 0x2000);
                } else if (!(boot_stage_flags & 1)) {
                    nibval = (uint16_t)((((config_image.startup_delay_bcd & 0xf0) >> 4) * 10
                             + (config_image.startup_delay_bcd & 0x0f)) * 0x24);
                    timer_slot_start(TASK_DLA, 0x2000, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, nibval, 0, 0);
                }
              L70c2:
                if (status) task_signal(TASK_DLA, status);
                task_signal(TASK_MENU, 0x80);
            }
            /* C5 service gate (ROM 70e9): not-ready -> return 0 (fall-through), else service */
            if ((boot_stage_flags & 0x3c) != 0x3c)
                return 0;
            periph_phase_request_push(0x0a);
            startup_alarm_tmr_rearm();
            boot_nvram_restore_q_init(1);
            hook_count_compare();
            ring_flags.b.lo |= 0x40;
            task_swap_byte1(3, 0);
        }
    }
    return 0;
}

void hook_boot_stage_dispatch(void)
{
    switch (boot_stage) {
    case 4:
    case 5:
        if (config_hook_count != 0xff) {
            (config_hook_count)++;
            dl_block_check = crc16_calc_buf_bank51(dl_status_block, 0x7f);
        }
        hook_count_match_event_flag();
        hook_boot_stage_clr_check();
        hook_count_done_reset_cfg();
        break;
    case 3:
    case 0x10:
        hook_boot_stage_clr_check();
        dl_timer_cancel_reset();
        break;
    }
}

void hook_boot_stage_clr_check(void)
{
    boot_stage = 0;
    dl_block_check = crc16_calc_buf_bank51(dl_status_block, 0x7f);
}

void hook_count_match_event_flag(void)
{
    if (dl_settings_block.hook_count_limit == config_hook_count
        || (dl_settings_block.hook_count_limit == 0 && config_hook_count == 5))
        event_flag_set_counted(0x1a6, 0);
}

void hook_count_compare(void)
{
    if (config_hook_count != 0) {
        if (dl_settings_block.hook_count_limit == 0 || dl_settings_block.hook_count_limit > config_hook_count)
            dl_schedule_timer_arm();
    } else {
        if (hook_count_flags_b9c7 & 1)
            dl_schedule_timer_arm();
    }
}

void hook_count_done_reset_cfg(void)
{
    if (dl_settings_block.hook_count_limit == 0)
        return;
    if (dl_settings_block.hook_count_limit != config_hook_count)
        return;
    config_hook_count = 0;
    hook_count_nv_image = 0;
    config_block_rw(&hook_count_nv_image, 0x23, 1);
    dl_block_check = crc16_calc_buf_bank51(dl_status_block, 0x7f);
}

/* dl_settings_defaults @ 06:6652-66b6: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t dl_settings_defaults[100] = {
    0x5e, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x26, 0x1a, 0x98, 0x20, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x02, 'N',  'L',  'A',  '1',  'X',  '0',  '5',  'V',  '1',  '.',  '3',  0x00, 0x03,
    0xc8, 0x00, 0x0a, 0xc8, 0x02, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00,
    0x04, 0x00, 0x00, 0x00, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

struct dt6 rtc_datetime_after(int16_t secs)
{
    struct dt6 dt;
    uint32_t t;
    t = dl_schedule_timer_arg.l + secs;
    rtc_epoch_to_datetime(&t, &dt);
    return dt;
}

void dl_settings_seal(void)
{
    *(struct dt6 *)dl_settings_block.sched_base_time = rtc_datetime_after(2);
    crc16_table_calc(0x64, (uint8_t *)&dl_settings_block, &dl_settings_crc);
}

void dl_settings_commit(void)
{
    dl_settings_seal();
    ncc_table5e_code_download();
}

void dl_settings_load_defaults(void)
{
    dl_settings_block = *(const struct dl_settings_blk *)dl_settings_defaults;
    dl_settings_commit();
}
