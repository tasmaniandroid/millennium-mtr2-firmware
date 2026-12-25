/* EVTFLAG.C -- Event flags: set/clear/counted update, startup counters, RTC time sync apply.
 * Window 06, logical 5000-5B77; 8 C function(s).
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
extern uint8_t aux_dev_ready_test();
extern uint8_t ctl_table_scan_hij_flags();
extern void ring_entry_rec_tail_write();
extern void ring_entry_guard_write();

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
#include "PERIPH.H"
#include "Z180.H"
#include "AUXDEV.H"
#include "CALACCT.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "KUTIL.H"
#include "OPCBUF.H"
#include "PERTXQ.H"
#include "RNGREC.H"
#include "STABLOCK.H"
/* prototypes from CALCLIDX.H, CRFMENU.H, KIPC.H, RTCCAL.H, TMRSLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void clock_adjust_and_reschedule(uint32_t *delta, uint8_t flag);
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern uint16_t timer_cancel(uint16_t id_sel, uint16_t key, uint16_t cls);






#include <STRING.H>

struct ptab;




#define MP(a)  (*(uint8_t **)(a))




struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };




/* ---- functions this module calls ---- */

extern uint8_t rtc_datetime_to_epoch_alt2(uint8_t *key, uint32_t *out);
extern uint8_t rtc_datetime_to_epoch(const uint8_t *src, uint32_t *dst);
extern uint8_t timer_slot_start(uint8_t task, uint16_t evbits, const uint16_t arg3, uint16_t ticks_or_ptr, uint16_t a5, uint32_t *a6);

/* ---- functions defined in this module ---- */
void rtc_time_sync_apply(uint16_t key, uint32_t *base);
void startup_alarm_tmr_rearm(void);
void startup_event_cnt_update(void);
void event_flag_update(uint16_t code, uint8_t set, uint8_t extra);
uint8_t event_flag_set_counted(uint16_t code, uint8_t flag);
void event_flag_clear(uint16_t code, uint8_t flag);
void ncc_status_flags_merge(const uint8_t *rec);
uint8_t provision_flags_sync(uint8_t mode);

void rtc_time_sync_apply(uint16_t key, uint32_t *base)
{
    uint32_t t;
    uint16_t f;

    rtc_datetime_to_epoch_alt2(key, &t);
    if ((int32_t)t >= 0x259e9d80L) {
        t -= *base;
        f = ui_cardslot_flags.w;
        clock_adjust_and_reschedule(&t, 0);
        if (!((uint8_t)f & 1))
            task_signal(3, 0x10);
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
            timer_slot_start(1, 8, 0, (uint16_t)(uintptr_t)&deadline, 0, 0);
            return;
        }
    }
    timer_cancel(1, 8, 0xc000);
}

void startup_event_cnt_update(void)
{
    uint8_t b;
    uint8_t t[5];
    if ((craft_session_active == 1 && (ring_flags.b.lo & 0x10)) || aux_dev_ready_test()) {
        if (ncc_dla_state_flags.b.lo & 8) {
            if (MP(0xb2d8))
                sched_locked_copy4_inc_u32(MP(0xb2d8) + 0x37, MP(0xb2d8));
        }
        if (MP(0xb2d6) && MP(0xb2d6) == (uint8_t *)&cdr_open_record_buf)
            sched_locked_copy4_inc_u32(MP(0xb2d6) + 0x37, MP(0xb2d6));
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
            call_tick_1s_countdown();
            if (MP(0xb2d4)) {
                sched_locked_copy4_inc_u32(MP(0xb2d4) + 1 + 0x45, MP(0xb2d4));
                if (call_state == 0x0d)
                    sched_locked_copy4_inc_u32(MP(0xb2d4) + 1 + 0x41, MP(0xb2d4));
            }
            if (index_image_valid && call_state == 0x0d) {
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
                timer_slot_start(1, 2, (void *)0x108, hw_input2_timer_ticks, 0, 0);
            }
        } else {
            if (timer_hw_input_sense_level) {
                timer_hw_input_sense_level = 0;
                ui_cardslot_flags.b.ncc_call_req_flags &= 0xdf;
                timer_cancel(1, 2, 0xc000);
                event_flag_update(0x1c, 0, 0);
            }
            event_flag_update(0x1d, hw_input_sense(3), 0);
        }
        if (hw_input3_sense_level = hw_input_sense(3)) {
            if (!(ui_cardslot_flags.b.ncc_call_req_flags & 0x20))
                stats_block_commit_to_backup();
        } else if (!timer_hw_input_sense_level)
            ui_cardslot_flags.b.ncc_call_req_flags &= 0xdf;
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
        error_report(0x2030);                     /* error_report, returns */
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
                timer_slot_start(1, 4, (const void *)0x0108, 0x0258, 0, 0);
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
            timer_cancel(1, 4, 0xc000);
            ring_flags.b.craft_error_flags = (uint8_t)((unsigned)ring_flags.b.craft_error_flags & 0xff7f);
            line_event_menu_notify(1);
        }
        event_flag_set_counted(code, 0);
    }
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
            if (code == 0x82 || code == 0x83 || code == 0x84 || code == 0x85 || code == 0x86 ||
                code == 0x8b || code == 0xa5 || code == 0x16 || code == 0x94) {
                ;
            } else {
                if (code == 0x101) {
                    if (!(old & mask))
                        task_signal(0x11, 0x10);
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
    }
    for (q = (struct evrec *)0x9bf8; q < (struct evrec *)0x9c50; q = q + 1) {
        if (q->f & 0x80) {
            if (q->b[7] == idx)
                return 1;
        }
    }
    if (code & 0x80)
        ui_cardslot_flags.b.ncc_call_req_flags |= 1;
    if (code & 0x100)
        ui_cardslot_flags.b.ncc_call_req_flags |= 2;
    if (!(code & 0x200) && !(ncc_dla_state_flags.b.lo & 0x20) && code != 0x16 && !(ui_cardslot_flags.b.lo & 8)) {
        w = 0x800;
        if (code == 0x94) {
            w |= 0x1000;
            craft_status_bytes.f.craft_status_flags_9843 |= 4;
        }
        task_signal(8, w);
    }
    if (!(q = ncc_queue_find_free_slot(ncc_alarm_queue.raw))) {
        if (!(ring_flags.b.craft_error_flags & 0x20))
            error_report(0x303a);
        return 4;
    }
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
        task_signal(0x11, 0x20);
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
    rv = 0;
    f = ctl_table_scan_hij_flags();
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
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xff7f;
    if (term_fault_word_b.w != s52 || term_fault_word_a.w != s50 || (f && mode == 0))
        rv = 1;
    return rv;
}
