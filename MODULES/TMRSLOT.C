/* TMRSLOT.C -- Software timer slots: start/cancel/expire scan and clock-adjust rescheduling.
 * Window 00, logical 5109-5AC0; 9 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct dt6;
extern void event_flag_update(uint16_t a, uint8_t b, uint8_t c);
extern void config_blk_b2dc_wr_flagged();
extern void config_blk_b340_wr_flagged();
extern uint8_t hw_input_sense(uint8_t a);
uint8_t rtc_epoch_to_datetime(const uint32_t *epoch, struct dt6 *dt);
uint8_t date_leap_year_offset(uint8_t year);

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
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "Z180.H"









#include "CPUZ180.H"
#include "CFGW2DC.H"
#include "KTIME.H"
#include "KUTIL.H"
#include "PERTXQ.H"
#include "RTCCAL.H"
#include "TMRSLOT.H"





#define TIMER_TABLE_BASE   ((struct timer_entry *)timer_table_base)

#define TIMER_TABLE_END    ((struct timer_entry *)0xBAEA)   /* == task_table */

#define TF_ENABLED         0x20     /* ring_flags: timer table live                         */

#define TE_IN_USE          0x80

#define TE_CLASS_MASK      0x07



/* ---- functions this module calls ---- */

extern void __ei_keep(void);
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_signal(uint16_t task, uint16_t events);
extern void task_signal_grp(uint16_t task, uint16_t events);

/* ---- functions defined in this module ---- */
uint8_t timer_slot_start(uint8_t id, uint16_t key, uint16_t fl, uint16_t arg, uint16_t w5, uint32_t *t11p);
uint16_t timer_find_or_cancel_match(uint16_t id_sel, uint16_t key, uint16_t cls);
uint16_t timer_cancel(uint16_t id_sel, uint16_t key, uint16_t cls);
uint16_t timer_cancel_by_key(uint16_t id, uint16_t key, uint16_t cls);
void timer_expire_dispatch(uint16_t ev, uint16_t ev_unused);
void timer_list_expire_scan(void);
void clock_adjust_and_reschedule(uint32_t *delta, uint8_t flag);
uint8_t rtc_increment_second(struct dt6 *t);
void uptime_tick_watchdog_signal(void);

uint8_t timer_slot_start(uint8_t id, uint16_t key, uint16_t fl, uint16_t arg, uint16_t w5, uint32_t *t11p)
{
    union { uint16_t w; struct { uint8_t lo; uint8_t hi; } b; } flags;
    uint8_t cls;
    uint32_t t;
    struct timer_entry *p;
    struct timer_entry *fre;

    fre = 0;
    if (!(ring_flags.b.lo & TF_ENABLED))
        return 0;
    flags.w = fl;
    if (flags.b.hi & (TREQ_ABSOLUTE >> 8))
        t = (uint32_t)arg;
    else
        t = *(uint32_t *)arg;
    if (((uint16_t)flags.b.hi & (uint8_t)(TREQ_ANY_CLASS >> 8)) == (uint8_t)(TREQ_ANY_CLASS >> 8))
        cls = (uint8_t)(TREQ_ANY_CLASS >> 8);
    else
        cls = flags.b.lo & TREQ_CLASS_MASK;
    for (p = (struct timer_entry *)TIMER_TABLE_BASE; p < (struct timer_entry *)TIMER_TABLE_END; p++) {
        if (!(p->state & TE_IN_USE)) {
            if (!fre)
                fre = p;
            if (flags.b.hi & (TREQ_ALLOC_ONLY >> 8))
                break;
        }
        if (!(flags.b.hi & (TREQ_ALLOC_ONLY >> 8)) && (p->state & TE_IN_USE) && p->id == id && p->key == key &&
            (cls == (uint8_t)(TREQ_ANY_CLASS >> 8) || (p->state & TE_CLASS_MASK) == cls)) {
            if (p->state & TREQ_COPY_AUX) {
                timer_now.l = p->expiry + p->aux32;
            } else {
                timer_now.l = t;
                if (p->state & TREQ_RTC_RELATIVE)
                    timer_now.l = timer_now.l + dl_schedule_timer_arg.l;
            }
            sched_locked_snapshot4(&p->expiry, (uint8_t *)p + 1);
            p->state &= 0xbf;
            return 0;
        }
    }
    if (fre) {
        memset(fre, 0, 15);
        fre->id = id;
        fre->key = key;
        if (flags.b.hi & (TREQ_STORE_EXTRA >> 8))
            fre->extra16 = w5;
        if (flags.b.lo & TREQ_RTC_RELATIVE)
            t = t + dl_schedule_timer_arg.l;
        fre->expiry = t;
        if (flags.b.lo & TREQ_COPY_AUX)
            fre->aux32 = *t11p;
        fre->state = (flags.b.lo & 0x3f) | TE_IN_USE;
        fre->sum8 = sum8_buf((uint8_t *)fre + 2, 13);
        return 0;
    }
    error_report(0x303d);
    return 1;
}

uint16_t timer_find_or_cancel_match(uint16_t id_sel, uint16_t key, uint16_t cls)
{
    uint8_t lo, hi, n;
    struct timer_entry *p;
    n = 0;
    lo = (uint8_t)id_sel;
    hi = (uint8_t)(id_sel >> 8);
    if (!(ring_flags.b.lo & TF_ENABLED))
        return 0;
    for (p = (struct timer_entry *)TIMER_TABLE_BASE; p < (struct timer_entry *)TIMER_TABLE_END; p++) {
        if ((p->state & TE_IN_USE) && p->id == lo && p->key == key &&
            (cls == TREQ_ANY_CLASS || (p->state & TE_CLASS_MASK) == cls)) {
            if (hi)
                return (uint16_t)p;
            p->state = 0;
            n++;
        }
    }
    return n;
}

uint16_t timer_cancel(uint16_t id_sel, uint16_t key, uint16_t cls)
{
    uint16_t r;
    r = timer_find_or_cancel_match(id_sel, key, cls);
    return r;
}

uint16_t timer_cancel_by_key(uint16_t id, uint16_t key, uint16_t cls)
{
    uint16_t r = timer_find_or_cancel_match(id | 0x1000, key, cls);
    return r;
}

void timer_expire_dispatch(uint16_t ev, uint16_t ev_unused)
{
    uint8_t i;
    uint8_t bit;
    int32_t delta;
    union { uint16_t w; struct { uint8_t lo; uint8_t hi; } b; } flags;

    flags.w = ev;
    if (flags.b.lo & 0x08) {
        delta = (int32_t)route_entry_pool.f.timer_expire_delta;
        clock_adjust_and_reschedule((uint32_t *)&delta, 1);
    }
    if (flags.w & 0x10)
        config_blk_b340_wr_flagged(0);
    if (flags.w & 0x20)
        config_blk_b2dc_wr_flagged(0);
    if (flags.b.lo & 0x40)
        ui_cardslot_flags.b.lo |= 0x20;
    if (flags.b.lo & 0x80)
        ui_cardslot_flags.b.lo &= 0xdf;
    if (flags.b.lo & 0x04)
        event_flag_update(0x198, hw_input_sense(0), 1);
    if (flags.b.lo & 0x02) {
        timer_hw_input_sense_level = hw_input_sense(2);
        event_flag_update(0x1c, timer_hw_input_sense_level, 0);
        event_flag_update(0x1d, hw_input_sense(3), 0);
    }
    if (flags.b.hi && (ncc_dla_state_flags.b.lo & 0x10)) {
        ncc_dla_state_flags.b.lo &= 0xef;
        i = 0;
        bit = 1;
        while (i < 8) {
            if (flags.b.hi & bit)
                craft_status_bytes.raw[i] &= 0x7f;
            if (craft_status_bytes.raw[i] & 0x80)
                ncc_dla_state_flags.b.lo |= 0x10;
            i++;
            bit = bit * 2;
        }
        task_signal(8, 0x1000);
    }
}

void timer_list_expire_scan(void)
{
    struct timer_entry *p;
    uint16_t a;
    uint16_t b;

    a = 0;
    b = 0;
    if ((ring_flags.b.lo & TF_ENABLED) == TF_ENABLED) {
        for (p = (struct timer_entry *)TIMER_TABLE_BASE; p < (struct timer_entry *)TIMER_TABLE_END; p++) {
            if ((p->state & 0xc0) == 0x80 && ((ring_flags.b.lo & 0xe0) == 0xe0 || (p->state & 0x08))) {
                if ((int32_t)dl_schedule_timer_arg.l >= (int32_t)p->expiry) {
                    if (p->state & 0x10) {
                        p->state |= 0x40;
                    } else if (p->state & 0x20) {
                        timer_now.l = p->expiry + p->aux32;
                        sched_locked_snapshot4(&p->expiry, (uint8_t *)p + 1);
                    }
                    if (!(p->state & 0x30))
                        p->state = 0;
                    if (p->id != 1) {
                        task_signal(p->id, p->key);
                        if (p->extra16)
                            task_signal_grp(p->id, p->extra16);
                    } else {
                        a |= p->key;
                        b |= p->extra16;
                    }
                }
            }
        }
        if (a || b)
            timer_expire_dispatch(a, b);
    }
}

void clock_adjust_and_reschedule(uint32_t *delta, uint8_t flag)
{
    struct timer_entry *p;
    nvram_time_window_ref.l = dl_schedule_timer_arg.l;
    timer_now.l = *delta + dl_schedule_timer_arg.l;
    sched_lock();
    dl_schedule_timer_arg.l = timer_now.l;
    ui_cardslot_flags.b.lo |= 1;
    if (flag)
        timer_event_flags |= 0x80;
    crit_nest = 1;
    sched_unlock();
    rtc_epoch_convert_status = rtc_epoch_to_datetime(&dl_schedule_timer_arg.l, rtc_date_time_bytes.raw);
    crit_nest = 0;
    __ei_keep();
    timer_cancel(8, 0x2000, 0xc000);
    for (p = (struct timer_entry *)TIMER_TABLE_BASE; p < (struct timer_entry *)TIMER_TABLE_END; p++) {
        if ((p->state & TE_IN_USE) && (p->state & 8)) {
            timer_now.l = *delta + p->expiry;
            sched_locked_snapshot4(&p->expiry, (uint8_t *)p + 1);
        }
    }
    task_signal(0x15, 4);
}

uint8_t rtc_increment_second(struct dt6 *t)
{
    uint8_t carry = 0;
    if (++t->s == 60) {
        t->s = 0;
        if (++t->mi == 60) {
            t->mi = 0;
            if (++t->h == 24) {
                carry = 1;
                t->h = 0;
                if (++t->d > rtc_month_len_2473[(uint8_t)(t->mo - 1) + date_leap_year_offset(t->y)]) {
                    t->d = 1;
                    if (++t->mo == 13) {
                        t->mo = 1;
                        ++t->y;
                    }
                }
            }
        }
    }
    return carry;
}

void uptime_tick_watchdog_signal(void)
{
    if (wdog_kick_flag == 0) {
        if (wdog_miss_count < 2)
            (wdog_miss_count)++;
    } else {
        wdog_miss_count = 0;
    }
    wdog_kick_flag = 0;
    if (rtc_date_time_bytes.raw[3] == 0 && rtc_date_time_bytes.raw[4] == 0)
        task_signal(0x15, 4);
    task_signal(0x0b, 0x2000);
}
