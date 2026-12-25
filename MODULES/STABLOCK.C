/* STABLOCK.C -- Stats block rebuild/commit/flush, alarm LED update, counter add.
 * Window 33, logical 5000-5549; 9 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_stats_blk86a4_set_adj_sum
	.public	_b33_clear_8f9f_50da
	.public	_stats_counter_add_by_index
	.public	_stats_blk_accum_and_commit
	.public	_stats_block_flush_if_dirty
	.public	_stats_report_block_rebuild
	.public	_stats_record_clear_and_seal
	.public	_stats_alarm_leds_update
	.public	_stats_block_commit_to_backup
#endasm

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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "KTIME.H"
#include "KUTIL.H"
#include "PERTXQ.H"







struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

/* ---- functions this module calls ---- */
extern void *_memcpy();
extern void *_memset();
extern void event_flag_update(uint16_t a, uint8_t b, uint8_t c);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_signal(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void stats_report_block_rebuild(uint8_t *extra);
void stats_blk86a4_set_adj_sum(uint8_t *p, uint8_t v);
void stats_record_clear_and_seal(void);
void b33_clear_8f9f_50da(void);
void stats_block_commit_to_backup(void);
void stats_blk_accum_and_commit(void);
void stats_alarm_leds_update(void);
void stats_counter_add_by_index(uint8_t i);
void stats_block_flush_if_dirty(uint16_t *p);

void stats_report_block_rebuild(uint8_t *extra)
{
    stats_block_dirty_flags &= 0xfe;
    _memset((uint8_t *)&provision_table_checksum, 0, 0x3c);
    provision_table_checksum.provision_table_data = 0x26;
    memcpy(provision_table_checksum.stats_block_tail_bytes, rtc_date_time_bytes.raw, 6);
    if (extra)
        memcpy(provision_table_checksum.raw_9, extra, 4);
    provision_table_checksum.sum8 = sum8_buf(&provision_table_checksum.provision_table_data, 0x3b);
    stats_block_dirty_flags &= 0xfd;
    stats_alarm_leds_update();
}

void stats_blk86a4_set_adj_sum(uint8_t *p, uint8_t v)
{
    uint8_t old;

    old = *p;
    sched_lock();
    *p = v;
    provision_table_checksum.sum8 += (uint8_t)(v - old);
    sched_unlock();
}

void stats_record_clear_and_seal(void)
{
    stats_block_dirty_flags &= 0xfa;
    _memset(stats_record_block.raw, 0, 0x48);
    stats_record_block.f.tag = 0x33;
    stats_record_block.f.sum8 = sum8_buf(&stats_record_block.f.tag, 0x47);
}

void b33_clear_8f9f_50da(void)
{
    _memset(stats_blk_scratch, 0, 0x25);
}

void stats_block_commit_to_backup(void)
{
    uint8_t buf[0x48];
    sched_lock();
    stats_block_dirty_flags |= 1;
    ui_cardslot_flags.b.ncc_call_req_flags |= 0x20;
    sched_unlock();
    stats_blk_ptr.p = buf;
    memcpy(stats_blk_ptr.p, stats_record_block.raw, 0x48);
    if (stats_record_block.f.stats_block_word_flag) {
        stats_blk_ptr.p[2] |= 1;
    } else {
        memcpy(stats_blk_ptr.p + 1 + 0x0f, provision_table_checksum.stats_block_tail_bytes, 0x38);
        memcpy(stats_blk_ptr.p + 1 + 0x0f, rtc_date_time_bytes.raw, 6);
        memcpy(stats_blk_ptr.p + 3, stats_block_tail_7b, 7);
    }
    if (++stats_backup_commit_seq == 0)
        stats_backup_commit_seq = 1;
    *(uint16_t *)(stats_blk_ptr.p + 1 + 9) = stats_backup_commit_seq;
    *(uint32_t *)(stats_blk_ptr.p + 1 + 0x0b) += provision_table_checksum.ram_86b2.l;
    *stats_blk_ptr.p = sum8_buf(stats_blk_ptr.p + 1, 0x47);
    sched_lock();
    memcpy(stats_record_block.raw, stats_blk_ptr.p, 0x48);
    stats_block_dirty_flags = ((stats_block_dirty_flags | 4) | 2) & 0xfe;
    sched_unlock();
    stats_report_block_rebuild(&stats_block_tail_7b[3]);
    ncc_dla_state_flags.b.lo |= 4;
    task_signal(8, 0x80);
    prov_checksum_shadow.l = provision_table_checksum.ram_86b2.l;
    ncc_provision_flags = 0;
}

void stats_blk_accum_and_commit(void)
{
    uint8_t i;
    uint8_t buf[0x3c];

    if (stats_commit_state == 2) {
        stats_blk_ptr.stats_blk = (struct stats_blk *)buf;
        _memcpy(stats_blk_ptr.stats_blk, (uint8_t *)&provision_table_checksum, 0x3c);
        for (i = 0; i < 16; i++)
            stats_blk_ptr.stats_blk->sub.arr[i] += stats_counter_tab[i];
        stats_blk_ptr.stats_blk->sub.total += (int16_t)charge_delta;
        stats_blk_ptr.stats_blk->cnt += stats_counter_total;
        stats_blk_ptr.stats_blk->sub.pct = (uint8_t)(((int32_t)stats_blk_ptr.stats_blk->cnt * 100 + (provision_percent_a577 >> 1)) / provision_percent_a577);
        if (stats_blk_ptr.stats_blk->cnt >= provision_percent_a577) {
            stats_blk_ptr.stats_blk->sub.pct = 100;
            stats_blk_ptr.stats_blk->sub.flags |= 4;
        } else {
            if (stats_blk_ptr.stats_blk->sub.total > stats_blk_total_limit)
                stats_blk_ptr.stats_blk->sub.flags |= 1;
            if (stats_blk_ptr.stats_blk->cnt > stats_blk_count_limit)
                stats_blk_ptr.stats_blk->sub.flags |= 2;
        }
        stats_blk_ptr.stats_blk->sum = sum8_buf(&stats_blk_ptr.stats_blk->sub, 0x3b);
        sched_lock();
        _memcpy((uint8_t *)&provision_table_checksum, stats_blk_ptr.stats_blk, 0x3c);
        call_charge_accum_a += (int16_t)charge_delta;
        call_credit_remaining += (int16_t)charge_delta;
        call_acct_countdown_secs = ui_prompt_elapsed.w.lo;
        ui_prompt_mode_flags &= ~8;
        _memset(stats_blk_scratch, 0, 0x25);
        stats_commit_state = 3;
        sched_unlock();
        stats_alarm_leds_update();
        task10_clear_evt_and_flags();
    }
}

void stats_alarm_leds_update(void)
{
    event_flag_update(0x1b, (provision_table_checksum.periph_validator_status_flags & 3) != 0, 0);
    event_flag_update(0x1e, (provision_table_checksum.periph_validator_status_flags & 4) != 0, 0);
}

void stats_counter_add_by_index(uint8_t i)
{
    sched_lock();
    charge_delta += charge_increment_table[i];
    call_charge_work += (int32_t)charge_increment_table[i];
    call_charge_step_acc.sl -= (int32_t)charge_increment_table[i];
    stats_counter_total += stats_count_increment_table[i];
    stats_counter_tab[i]++;
    sched_unlock();
    if (stats_counter_total >= stats_counter_limit)
        task_signal(0x1c, 8);
}

void stats_block_flush_if_dirty(uint16_t *p)
{
    if (stats_block_dirty_flags & 1)
        stats_block_commit_to_backup();
    if (stats_block_dirty_flags & 4) {
        *p |= 0x80;
    }
    stats_alarm_leds_update();
}
