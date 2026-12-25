/* CDRSUM.C -- CDR summary event handler/build/CRC and pending-bank checks.
 * Window 3c, logical 5F8A-6B12; 15 C function(s).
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
#include "PERIPH.H"
#include "CDR.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"





#include "CPUZ180.H"
#include "CDRRESET.H"
#include "CDRSUM.H"
#include "KIPC.H"
#include "KTIME.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"
/* prototypes from RNGREC.H, RTCCAL.H, SIONCC1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void ring_rec_commit_and_notify(uint16_t entry, const uint8_t *rec, uint8_t flag);








#define SLOT_AT(i)  (CDR_SLOT_BASE + (uint16_t)(i) * CDR_SLOT_STRIDE)

#define CS_U8(o)  (*(uint8_t *)(CDR_SLOT_BASE + (uint16_t)idx * CDR_SLOT_STRIDE + 2 + (o)))



#undef SUB






























/* ---- functions this module calls ---- */
extern void cdr_summary_by_req_alt(uint16_t req);
extern void crc16_table_calc(uint8_t len, const uint8_t *data, uint8_t *out2);
extern void duration3_to_seconds(uint8_t *src, uint32_t *dst);
extern int  memcmp();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * ring_poll_pending_flush();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t rtc_epoch_to_datetime(const uint32_t *src, struct dt6 *dst);
extern void rtc_epoch_to_field_4(uint32_t *secs, uint8_t *dur3);
extern void rtc_round_down_to_unit_u32(uint32_t *dst, const uint32_t *src);

/* ---- functions defined in this module ---- */
uint16_t cdr_summary_event_handler(uint16_t unused);
void cdr_summary_accumulate_b(uint8_t *p, uint8_t flag);
uint8_t cdr_slot_find_by_key(uint8_t *key);
uint8_t cdr_slots_shift_and_clear(void);
void cdr_summary_by_req(uint8_t req);
uint8_t call_idle_state_check(void);
void cdr_summary_build_active(void);
uint8_t cdr_slot_build_rec(uint8_t idx);
uint8_t cdr_room_for(uint8_t bank);
uint8_t cdr_pending_bank_busy(uint8_t bank);
uint16_t cdr_summary_slot_crc(uint8_t idx);
void cdr_summary_timer_rearm(uint8_t flag, uint8_t delay);
void cdr_slots_post_all(void);
void cdr_summary_tmr_select(void);
void cdr_post_commit(void);

uint16_t cdr_summary_event_handler(uint16_t unused)
{
    if (event_grp23.w & 1)
        cdr_summary_by_req_alt(0);
    if (event_grp23.w & 2) {
        timer_cancel(0x2e, 1, 0xc000);
        cdr_summary_by_req_alt(2);
    }
    if (event_grp23.w & 4) {
        timer_cancel(0x2e, 2, 0xc000);
        cdr_summary_timer_rearm(0, 0);
    }
    return 0;
}

void cdr_summary_accumulate_b(uint8_t *p, uint8_t flag)
{
    uint32_t acc = 0;
    uint8_t  i;
    uint8_t  key[3];

    if (flag == 0) {
        if (cdr_flag_filter(call_mode_9465) != 0) {
            if (*(p + 0x0c) == 0 || *(p + 0x0c) == 0xff) {
                if ((long)*(uint32_t *)(p + 0x17) > 0) {
                    /* keys: "MON" (0x4d4f4e) / "VIS" (0x564953) / "SCC" (0x534343) / "PRO" (0x50524f) / "TRN" (0x54524e, see below) */
                    if (call_mode_9465 == 0x63 || call_mode_9465 == 0x33) {
                        key[0] = *(p + 0x0d);
                        key[1] = *(p + 0x0d + 1);
                        key[2] = *(p + 0x0d + 1 + 1);
                    } else if (call_mode_9465 == 0x83) {
                        key[0] = 0x4d; key[1] = 0x4f; key[2] = 0x4e;
                    } else if (call_mode_9465 == 0x93) {
                        key[0] = 0x56; key[1] = 0x49; key[2] = 0x53;
                    } else if (call_mode_9465 == 0xa3) {
                        key[0] = 0x53; key[1] = 0x43; key[2] = 0x43;
                    } else if (call_mode_9465 == 0xb3) {
                        key[0] = 0x50; key[1] = 0x52; key[2] = 0x4f;
                    }
                    i = cdr_slot_find_by_key(key);
                    if (i != 0x63) {
                        sched_lock();
                        duration3_to_seconds(p + 0x27, &acc);
                        *(uint32_t *)(SLOT_AT(i) + 2 + 6) += acc;
                        *(uint16_t *)(SLOT_AT(i) + 2 + 4) += 1;
                        *(uint32_t *)(SLOT_AT(i) + 2) += *(uint32_t *)(p + 0x17);
                        memcpy(SLOT_AT(i) + 2 + 0x0a, key, 3);
                        *(SLOT_AT(i) + 2 + 0x0d) = call_mode_9465;
                        *(uint16_t *)SLOT_AT(i) = cdr_summary_slot_crc(i);
                        sched_unlock();
                    }
                }
            }
        }
    } else {
        key[0] = 0x54; key[1] = 0x52; key[2] = 0x4e;
        i = cdr_slot_find_by_key(key);
        if (i != 0x63) {
            sched_lock();
            *(uint32_t *)(SLOT_AT(i) + 2 + 6) += 0;   /* AUDIT: ROM adds the local acc (==0 here); writing `+= acc` here shifts the frame (not byte-exact), so the constant form is kept */
            *(uint16_t *)(SLOT_AT(i) + 2 + 4) += 1;
            *(uint32_t *)(SLOT_AT(i) + 2) += trn_amount_a;
            *(SLOT_AT(i) + 2 + 0x0d) = 0x8e;
            memcpy(SLOT_AT(i) + 2 + 0x0a, key, 3);
            *(uint16_t *)SLOT_AT(i) = cdr_summary_slot_crc(i);
            sched_unlock();
        }
    }
}

uint8_t cdr_slot_find_by_key(uint8_t *key)
{
    uint8_t i;
    uint8_t a;
    uint8_t res;
    uint8_t b;

    a = 0x63;
    res = 0x63;
    b = 0x63;
    for (i = 0; i < 0x18; i += 2) {
        if (!memcmp(SLOT_AT(i) + 2 + 0x0a, key, 3)) {
            a = i;
            break;
        }
    }
    if (a != 0x63) {
        res = a;
    } else {
        for (i = 0; i < 0x18; i += 2) {
            if (*(uint16_t *)(SLOT_AT(i) + 2 + 4) == 0) {
                b = i;
                break;
            }
        }
        if (b != 0x63) {
            res = b;
        } else {
            timer_cancel(0x2e, 1, 0xc000);
            timer_cancel(0x2e, 2, 0xc000);
            if (!cdr_slots_shift_and_clear()) {
                error_report(0x2030);
                res = 0x63;
            } else {
                res = 0;
            }
            cdr_summary_timer_rearm(1, 1);
        }
    }
    return res;
}

uint8_t cdr_slots_shift_and_clear(void)
{
    uint8_t i;

    if (cdr_pending_bank_busy(1) == 0) {
        for (i = 0; i < 0x18; i += 2) {
            if (*(uint16_t *)(SLOT_AT(i) + 2 + 4) != 0) {
                sched_lock();
                memcpy(SLOT_AT(i + 1), SLOT_AT(i), 0x10);
                memset(SLOT_AT(i), 0, 0x10);
                sched_unlock();
            }
        }
        return 1;
    } else {
        return 0;
    }
}

void cdr_summary_by_req(uint8_t req)
{
    if (req == 1) {
        cdr_slots_post_all();
        cdr_summary_timer_rearm(0, 0);
    } else if (req == 0) {
        timer_cancel(0x2e, 1, 0xc000);
        timer_cancel(0x2e, 2, 0xc000);
        if (!cdr_slots_shift_and_clear())
            error_report(0x2030);
        cdr_summary_timer_rearm(1, 1);
    } else {
        if (call_idle_state_check()) {
            cdr_summary_build_active();
            if (!cdr_pending_bank_busy(1))
                task_signal(0x2e, 4);
            else
                cdr_summary_timer_rearm(1, 1);
        } else {
            cdr_summary_timer_rearm(1, 1);
        }
    }
}

/* call_idle_state_check: a call routine between cdr routines -- the ROM places it here (link order kept) */

uint8_t call_idle_state_check(void)
{
    if (call_state == 0 && line_call_state == 0) return 1;
    return 0;
}

void cdr_summary_build_active(void)
{
    uint8_t i;

    for (i = 1; i < CDR_SLOT_COUNT; i += 2) {
        uint8_t r = cdr_slot_build_rec(i);

        if (r == 3 && cdr_list_ring.f.stored.u == cdr_list_ring.f.capacity.u) {
            error_report(0x94);
            return;
        }
        if (r == 1)
            return;
    }
}

uint8_t cdr_slot_build_rec(uint8_t idx)
{
    void    *entry;
    uint8_t  ret;
    struct tcdr_rec_65c6 rec;

    ret = 0;
    if (*(uint16_t *)(CDR_SLOT_BASE + (uint16_t)idx * CDR_SLOT_STRIDE + 2 + 4) != 0) {
        if ((entry = ring_poll_pending_flush(&cdr_list_ring.f)) == 0) {
            entry = 0;
            error_report(0x2030);
            ret = 1;
        } else {
            memset(&rec, 0, 0x36);
            memset(rec.called, 0xee, 10);
            memset(rec.card.b, 0xee, 10);
            if (CS_U8(0x0d) == 0x63) {
                rec.card.b[0] = CS_U8(0x0a);
                rec.card.b[1] = *(uint8_t *)(CDR_SLOT_BASE + (uint16_t)idx * CDR_SLOT_STRIDE + 2 + 0x0a + 1);
                rec.card.b[2] = *(uint8_t *)(CDR_SLOT_BASE + (uint16_t)idx * CDR_SLOT_STRIDE + 2 + 0x0a + 1 + 1);
            }
            rec.id = 0x35;
            if (rec.card.w == 0xeeee) {
                rec.flags |= 1;
                rec.ctype = 0x33;
            } else {
                rec.flags |= 8;
                rec.ctype = 0x63;
            }
            rec.call_count = *(uint16_t *)(CDR_SLOT_BASE + (uint16_t)idx * CDR_SLOT_STRIDE + 2 + 4);
            rec.cost1 = *(uint32_t *)(CDR_SLOT_BASE + (uint16_t)idx * CDR_SLOT_STRIDE + 2);
            rtc_epoch_to_field_4((uint8_t *)(CDR_SLOT_BASE + (uint16_t)idx * CDR_SLOT_STRIDE + 2 + 6), rec.dur);
            rtc_epoch_to_datetime((const uint8_t *)&dl_schedule_timer_arg, rec.ts);
            rec.ctype = CS_U8(0x0d);
            rec.flags2 |= 2;
            rec.flags2 |= 0x20;
            rec.seq = seq_counter_next_nonzero();
            ring_rec_commit_and_notify(entry, &rec, 1);
            sched_lock();
            memset((void *)(CDR_SLOT_BASE + (uint16_t)idx * CDR_SLOT_STRIDE), 0, 0x10);
            sched_unlock();
            ret = 3;
        }
    } else {
        ret = 4;
    }
    return ret;
}

uint8_t cdr_room_for(uint8_t bank)
{
    int room = 0;
    uint8_t  used = 0;
    uint8_t  ok = 1;

    room = (uint16_t)(cdr_list_ring.f.capacity.u - cdr_list_ring.f.stored.u);
    if (!bank) {
        used = cdr_pending_bank_busy(0);
        if (used > room)
            ok = 0;
        else
            ok = 1;
    } else {
        used = cdr_pending_bank_busy(1);
        if (used > room)
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}

uint8_t cdr_pending_bank_busy(uint8_t bank)
{
    uint8_t i;
    uint8_t n = 0;

    if (!bank) {
        for (i = 0; i < CDR_SLOT_COUNT; i += 2) {
            if (*(uint16_t *)(CDR_SLOT_BASE + (uint16_t)i * CDR_SLOT_STRIDE + 2 + 4))
                n++;
        }
    } else {
        for (i = 1; i < CDR_SLOT_COUNT; i += 2) {
            if (*(uint16_t *)(CDR_SLOT_BASE + (uint16_t)i * CDR_SLOT_STRIDE + 2 + 4))
                n++;
        }
    }
    return n;
}

uint16_t cdr_summary_slot_crc(uint8_t idx)
{
    uint16_t crc = 0;
    crc16_table_calc(0x0e, SLOT(idx) + 2, (uint8_t *)&crc);
    return crc;
}

void cdr_summary_timer_rearm(uint8_t flag, uint8_t delay)
{
    uint32_t a = 0;
    uint32_t u = 0;
    uint32_t t = 0;

    if (delay == 0) {
        if (flag == 0) {
            u = dl_schedule_timer_arg.l + 0x15180UL;
            rtc_round_down_to_unit_u32(&a, &u);
            timer_slot_start(0x2e, 1, 0x10, &a, 0, 0);
        }
        timer_cancel(0x2e, 2, 0xc000);
    } else {
        t = dl_schedule_timer_arg.l + 0x0fUL;
        timer_slot_start(0x2e, 2, 0x10, &t, 0, 0);
        timer_cancel(0x2e, 1, 0xc000);
    }
}

void cdr_slots_post_all(void)
{
    uint8_t i;
    if (cdr_room_for(1)) {
        for (i = 1; i < 0x18; i += 2)
            cdr_slot_build_rec(i);
    }
    if (cdr_room_for(0)) {
        for (i = 0; i < 0x18; i += 2)
            cdr_slot_build_rec(i);
    }
}

void cdr_summary_tmr_select(void)
{
    if (cdr_pending_bank_busy(1) > 0)
        cdr_summary_timer_rearm(1, 1);
    else
        cdr_summary_timer_rearm(0, 0);
}

void cdr_post_commit(void)
{
    if (cdr_pending_bank_busy(1) == 0)
        return;
    if (cdr_pending_bank_busy(0) < 0x0b)
        return;

    timer_cancel(0x2e, 2, 0xc000);
    timer_cancel(0x2e, 1, 0xc000);
    cdr_summary_build_active();
    if (cdr_pending_bank_busy(1) == 0)
        task_signal(0x2e, 4);
    else
        cdr_summary_timer_rearm(1, 1);
}
