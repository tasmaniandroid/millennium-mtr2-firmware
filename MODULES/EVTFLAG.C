/* EVTFLAG.C -- Event flags: set/clear/counted update, startup counters, RTC time sync apply.
 * 9 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct ncc_qslot;
struct ncc_queue_desc;
extern void stats_block_commit_to_backup();
extern void call_tick_1s_countdown();
extern void line_event_menu_notify(uint8_t on);
extern uint8_t * ncc_queue_find_free_slot(struct ncc_queue_desc *q);
extern void ncc_queue_slot_finalize(struct ncc_queue_desc *q, struct ncc_qslot *s, uint16_t *clr);
extern void call_class_idx_get(uint8_t *p);
extern uint8_t ui_dial_flag012_test();
extern uint8_t ctl_table_scan_hij_flags();
extern void ring_entry_rec_tail_write();
extern void ring_entry_guard_write();
extern void alarm_log_add(uint8_t idx);

#include "BUFPOOL.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXSTAGE.H"
#include "CALACCT.H"
#include "ERRCTR.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "KUTIL.H"
#include "OPCBUF.H"
#include "RNGREC.H"
#include "RTCCAL.H"
#include "STABLOCK.H"

#include <STRING.H>

/* prototypes from ALMLOG.H, CALCLIDX.H, CRFMENU.H, KIPC.H, TMRSLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void clock_adjust_and_reschedule(uint32_t *delta, uint8_t flag);
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern uint16_t timer_cancel(uint16_t id_sel, uint16_t key, uint16_t cls);

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

extern uint8_t timer_slot_start(uint8_t task, uint16_t evbits, const uint16_t arg3, uint16_t ticks_or_ptr, uint16_t a5, uint32_t *a6);

/* ---- functions defined in this module ---- */
void rtc_time_sync_apply(uint16_t key, uint32_t *base);
void startup_alarm_tmr_rearm(void);
void startup_event_cnt_update(void);
void event_flag_update(uint16_t code, uint8_t set, uint8_t extra);
uint8_t event_code_in_clear_map(uint16_t code);
uint8_t event_flag_set_counted(uint16_t code, uint8_t flag);
void event_flag_clear(uint16_t code, uint8_t flag);
void ncc_status_flags_merge(const uint8_t *rec);
uint8_t provision_flags_sync(uint8_t mode);

void rtc_time_sync_apply(uint16_t key, uint32_t *base)
{
    uint32_t t;
    uint16_t f;

    rtc_datetime_to_epoch(key, &t);
    if ((int32_t)t >= 0x259e9d80L) {
        t -= *base;
        f = ui_cardslot_flags.w;
        clock_adjust_and_reschedule(&t, 0);
        if (!((uint8_t)f & 1))
            task_signal(TASK_STARTUP, 0x10);
        else
            startup_alarm_tmr_rearm();
    }
}

void startup_alarm_tmr_rearm(void)
{
    uint32_t deadline;
    ring_flags.b.lo |= 0x80;
    if (route_entry_pool.f.a80d_deadline[0] != 0 && (timer_event_flags & 0x80) == 0) {
        rtc_datetime_to_epoch(route_entry_pool.f.a80d_deadline, &deadline);
        if ((int32_t)dl_schedule_timer_arg.l <= (int32_t)deadline) {
            timer_slot_start(TASK_UPTIME, 8, 0, (uint16_t)(uintptr_t)&deadline, 0, 0);
            return;
        }
    }
    timer_cancel(TASK_UPTIME, 8, 0xc000);
}

void startup_event_cnt_update(void)
{
    uint8_t b;
    uint8_t t[5];
    uint8_t s;
    if ((ring_flags.b.lo & 0x10) && (craft_session_active == 1 || ui_dial_flag012_test())) {
        if (ncc_dla_state_flags.b.lo & 8) {
            if (rec_b2d8_hdr.p)
                sched_locked_copy4_inc_u32(rec_b2d8_hdr.p + 0x37, rec_b2d8_hdr.p);
        }
        if (rec_b2d6_hdr.p && rec_b2d6_hdr.p == (uint8_t *)&cdr_open_record_buf)
            sched_locked_copy4_inc_u32(rec_b2d6_hdr.p + 0x37, rec_b2d6_hdr.p);
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
            call_tick_1s_countdown();
            if (call_stats_record_ptr.p) {
                sched_locked_copy4_inc_u32(call_stats_record_ptr.p + 1 + 0x45, call_stats_record_ptr.p);
                if (call_state == 0x64)
                    sched_locked_copy4_inc_u32(call_stats_record_ptr.p + 1 + 0x41, call_stats_record_ptr.p);
            }
            if (index_image_valid && call_state == 0x64) {
                call_class_idx_get(&b);
                ring_entry_rec_tail_write(&t[1], b, 0);
                ring_entry_guard_write(t, 0);
                sched_locked_copy4_inc_u32(&t[1], t);
                ring_entry_rec_tail_write(&t[1], b, 1);
                ring_entry_guard_write(t, 1);
            }
        }
    }
    if (ring_flags.b.craft_error_flags & 1) {
        event_flag_update(0x198, hw_input_sense(0), 0);
        event_flag_update(0x19a, hw_input_sense(1), 0);
        if (hw_input_sense(2)) {
            if (!timer_hw_input_sense_level) {
                timer_hw_input_sense_level = 1;
                timer_slot_start(TASK_UPTIME, 2, (void *)0x108, hw_input2_timer_ticks, 0, 0);
            }
        } else {
            if (timer_hw_input_sense_level) {
                timer_hw_input_sense_level = 0;
                ui_cardslot_flags.b.ncc_call_req_flags &= 0xdf;
                timer_cancel(TASK_UPTIME, 2, 0xc000);
                event_flag_update(0x1c, 0, 0);
            }
            event_flag_update(0x1d, hw_input_sense(3), 0);
        }
        s = hw_input_sense(3);
        if (hw_input3_sense_level != s) {
            hw_input3_sense_level = s;
            if (hw_input3_sense_level == 1) {
                if (!timer_hw_input_sense_level)
                    event_flag_update(0x1d, 1, 0);
                stats_block_commit_to_backup();
            } else
                event_flag_update(0x1d, 0, 0);
        }
    }
}

void event_flag_update(uint16_t code, uint8_t set, uint8_t extra)
{
    uint8_t idx;
    uint8_t mask;
    uint8_t bi;
    uint8_t *p;

    if (code == 99) {
        event_flag_set_counted(code, 0);
        return;
    }
    if ((idx = (uint8_t)(code & 0x7f)) > 0x27) {
        error_report(0x2030);   /* returns */
        return;
    }
    bi   = (uint8_t)((idx & 0x7f) >> 3);
    mask = (uint8_t)(1u << (idx & 7));
    p    = ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + bi);

    if (set == 0) {
        if (code == 0x198) {
            if (extra == 0) {
                if ((*p & mask) == 0) return;
                *p &= (uint8_t)~mask;
                if ((unsigned)ring_flags.b.craft_error_flags & 0x80)
                    return;
                ring_flags.b.craft_error_flags = (uint8_t)((unsigned)ring_flags.b.craft_error_flags | 0x80);
                timer_slot_start(TASK_UPTIME, 4, (const void *)0x0108, 0x0258, 0, 0);
                line_event_menu_notify(0);
                event_flag_clear(code, 0);
                return;
            }
            /* extra != 0: fall to the common clear below */
        } else if ((*p & mask) == 0) {
            return;
        }
        event_flag_clear(code, 1);
    } else {
        if (*p & mask) return;
        if (code == 0x198) {
            timer_cancel(TASK_UPTIME, 4, 0xc000);
            ring_flags.b.craft_error_flags = (uint8_t)((unsigned)ring_flags.b.craft_error_flags & 0xff7f);
            line_event_menu_notify(1);
        }
        event_flag_set_counted(code, 0);
    }
}

uint8_t event_code_in_clear_map(uint16_t code)
{
    uint8_t idx;
    idx = (uint8_t)(code & 0x7f);
    if (code == 0x63)
        return 0;
    return (event_clear_report_map[(uint16_t)idx >> 3] & (1 << (idx & 7))) ? 1 : 0;
}

uint8_t event_flag_set_counted(uint16_t code, uint8_t flag)
{
    uint8_t bi;
    uint8_t mask;
    struct evrec *q;
    uint8_t idx;
    uint8_t *p;
    uint8_t old;
    uint16_t w;
    idx = (uint8_t)(code & 0x7f);
    if (code != 0x63) {
        p = cfg_ram_block + idx;
        if (*p != 0xff)
            *p = *p + 1;
        bi = (code & 0x7f) >> 3;
        mask = 1 << (code & 7);
        p = (uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + bi;
        old = *p;
        *p = *p | mask;
        if (code == 0x101)
            ncc_dla_state_flags.b.lo &= 0xfe;
        if (ui_cardslot_flags.b.lo & 8) {
            if (code == 0x202 || code == 0x203 || code == 0x204 || code == 0x205 || code == 0x86 ||
                code == 0x8b || code == 0xa5 || code == 0x16 || code == 0x294) {
                ;
            } else {
                if (code == 0x101) {
                    if (!(old & mask))
                        task_signal(TASK_MENU, 0x10);
                }
                return 3;
            }
        } else if (!flag)
            stat_flags_update_by_op(1, code);
        p = (uint8_t *)&boot_state_tab_master.ev_latched + bi;
        if (*p & mask) {
            if (code != 8) {
                p = (uint8_t *)&boot_state_tab_copy_b.ev_pend_c + bi;
                if (*p & mask) {
                    *p &= (uint8_t)~mask;
                    p = (uint8_t *)&boot_state_tab_master.ev_latched + bi;
                } else
                    return 2;
            }
        }
        *p = *p | mask;
        alarm_log_add(idx);
    }
    for (q = (struct evrec *)ring_big_buf.ncc_alarm_slot_tbl; q < (struct evrec *)ring_big_buf.ncc_alarm_slot_tbl + 8; q = q + 1) {
        if (q->f & 0x80) {
            if (q->b[7] == idx)
                return 1;
        }
    }
    if (code & 0x80)
        ui_cardslot_flags.b.ncc_call_req_flags |= 1;
    if (code & 0x100)
        ui_cardslot_flags.b.ncc_call_req_flags |= 2;
    if (!(code & 0x200)) {
        if (!(ncc_dla_state_flags.b.lo & 0x20) && code != 0x16 && !(ui_cardslot_flags.b.lo & 8)) {
            w = 0x800;
            if (code == 0x294) {
                w |= 0x1000;
                craft_status_bytes.f.craft_status_flags_9843 |= 4;
            }
            task_signal(TASK_DLA, w);
        }
    } else if (!(ncc_dla_state_flags.b.lo & 0x20) && (ui_cardslot_flags.b.ncc_call_req_flags & 1) && code != 0x16 &&
               !(ui_cardslot_flags.b.lo & 8) && !(dla_handoff_flags & 1)) {
        w = 0x800;
        if (code == 0x294) {
            w |= 0x1000;
            craft_status_bytes.f.craft_status_flags_9843 |= 4;
        }
        task_signal(TASK_DLA, w);
    }
    if (!(q = ncc_queue_find_free_slot(ncc_alarm_queue.raw))) {
        if (!(ring_flags.b.craft_error_flags & 0x20))
            error_report(0x303a);
        return 4;
    }
    if (event_code_in_clear_map(code))
        call_mode_flags_985c |= 4;
    q->b[7] = idx;
    memcpy(q->b + 1, rtc_date_time_bytes.raw, 6);
    ncc_queue_slot_finalize(ncc_alarm_queue.raw, q, 0);
    return 0;
}

void event_flag_clear(uint16_t code, uint8_t flag)
{
    uint8_t bi;
    uint8_t mask;
    uint8_t *p;
    uint8_t old;
    mask = (uint8_t)(1u << (code & 7));
    bi   = (uint8_t)((code & 0x7f) >> 3);
    p    = ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + bi);
    old = *p;
    *p &= (uint8_t)~mask;

    if (code == 0x101)
        ncc_dla_state_flags.b.lo |= 1;

    if (code == 0x198) {
        if (flag == 0) {
            if (((uint8_t)ui_cardslot_flags.w & 8) == 0) {
                stat_flags_update_by_op(2, code);
                svc_fault_clear_due = 0;
            }
            return;
        }
        /* flag != 0: fall through to the report-array update */
    } else if (((uint8_t)ui_cardslot_flags.w & 8) == 0) {
        stat_flags_update_by_op(2, code);
    } else if (code == 0x101 && (old & mask)) {
        extern void task_signal(uint8_t task, uint16_t bits);   /* resident 0723 */
        task_signal(TASK_MENU, 0x20);
    }

    p = ((uint8_t *)&boot_state_tab_copy_c.ev_reported + bi);
    if ((*p & mask) == 0) {
        p = ((uint8_t *)&boot_state_tab_copy_b.ev_pend_c + bi);
        *p |= mask;
    } else {
        *p &= (uint8_t)~mask;
        p = ((uint8_t *)&boot_state_tab_master.ev_latched + bi);
        *p &= (uint8_t)~mask;
    }
}

void ncc_status_flags_merge(const uint8_t *rec)
{
    uint8_t *pr;
    const uint8_t *rp;
    uint8_t *pe;
    uint8_t *la;

    ((uint8_t *)&boot_state_tab_master.ev_latched)[1] &= 0xfe;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[1] &= 0xfe;      /* b4d8 / b4c2 bit0 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xbf;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xbf;      /* b4d9 / b4c3 bit6 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xfe;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xfe;      /*             bit0 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xfd;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xfd;      /*             bit1 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xfb;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xfb;      /*             bit2 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xf7;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xf7;      /*             bit3 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[4] &= 0xfb;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[4] &= 0xfb;      /* b4db / b4c5 bit2 */

    la = ((uint8_t *)&boot_state_tab_master.ev_latched + 0);
    pr = ((uint8_t *)&boot_state_tab_copy_c.ev_reported + 0);
    pe = ((uint8_t *)&boot_state_tab_copy_b.ev_pend_c + 0);
    rp = rec + 6;
    for (; pr < ((uint8_t *)&boot_state_tab_copy_c.ev_reported + 5); la++, pr++, pe++, rp++) {
        *pr |= *rp;
        if (*pe) {
            uint8_t t = *pr & *pe;
            *pe &= (uint8_t)~t;
            *pr &= (uint8_t)~t;
            *la &= (uint8_t)~t;
        }
    }
    ((uint8_t *)&boot_state_tab_copy_c.ev_reported)[1] &= 0xfe;   /* b4cd */
    ((uint8_t *)&boot_state_tab_copy_c.ev_reported)[2] &= 0xbf;   /* b4ce */
    ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2]   &= 0xbf;   /* b4c3 */
}

uint8_t provision_flags_sync(uint8_t mode)
{
    uint8_t f;
    uint8_t rv;
    uint16_t s52, s50;
    f = ctl_table_scan_hij_flags(mode);
    s52 = term_fault_word_b.w;
    s50 = term_fault_word_a.w;
    if (f & 1)
        term_fault_word_b.b.lo |= 1;
    else
        term_fault_word_b.b.lo &= 0xfe;
    if (f & 2)
        term_fault_word_a.b.lo |= 1;
    else
        term_fault_word_a.b.lo &= 0xfe;
    if (f & 4)
        term_fault_word_a.b.craft_oos_flags |= 1;
    else
        term_fault_word_a.b.craft_oos_flags &= 0xfe;
    if (f & 8)
        term_fault_word_a.b.lo |= 0x10;
    else
        term_fault_word_a.b.lo &= 0xef;
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xff7f;
    if (term_fault_word_b.w != s52 || term_fault_word_a.w != s50 || ((f & 7) && !(mode & 1)))
        rv = 1;
    else
        rv = 0;
    return rv;
}
