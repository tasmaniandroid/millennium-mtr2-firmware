/* LINEND.C -- Call-end cleanup, line teardown, stats bucket increment, line event notify.
 * Window 21, logical 6AF0-6DE7; 6 C function(s).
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
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "BANK_21_.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "HEAPTONE.H"
#include "KTIME.H"
#include "KUTIL.H"
#include "LINCTL.H"
#include "LINEND.H"
#include "PERTXQ.H"
/* prototypes from DTMEVT.H, KIPC.H, MDMREG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void modem_set_receive(void);   /* hand asm, ASM/MDMREG_5.ASI */
extern void modem_write_cr0_1b(void);   /* hand asm, ASM/MDMREG_4.ASI */
extern void modem_write_cr3_80(void);   /* hand asm, ASM/MDMRE_15.ASI */












/* ---- functions this module calls ---- */
extern void dtmf_event_flags_update(uint16_t a);
extern void dtmf_sess_event_flags_hdlr(uint16_t a);
extern void modem_write_cr3_00(void);
extern void task_evt_clear_locked(uint16_t a);
extern void task_flags_reset_clr_slots(uint16_t a);
extern void task_signal(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint8_t call_end_cleanup_signal(void);
void modem_set_receive_then_cr3_80(void);
void stats_bucket_inc_by_threshold(uint16_t *out, uint16_t val, uint16_t *tbl);
void line_event_notify(uint8_t ev);
void line_tdown_tone_stop_slots(void);
void modem_write_cr0_1b_cr3_00(void);

uint8_t call_end_cleanup_signal(void)
{
    if (line_call_state == 0) {
        task_signal(7, 0x8000);
        dtmf_event_flags_update(2);
        provision_param_9879 = ledger_aaca.b.lo;
        tone_param_9878 = ledger_aaca.b.hi;
        line_event_suppress_flag = 0;
        return 1;
    } else {
        error_report(0x49);
        error_report(0x2030);
        craft_op_msg_index = 0x0a;
        return 0;
    }
}

void modem_set_receive_then_cr3_80(void) { modem_set_receive(); modem_write_cr3_80(); }

void stats_bucket_inc_by_threshold(uint16_t *out, uint16_t val, uint16_t *tbl)
{
    uint8_t i;
    uint16_t th;

    if (rec_b2d2_hdr.w != 0) {
        if (val < (th = tbl[0])) {
            inc_u16_at(out, rec_b2d2_hdr.w);
            return;
        }
        out++;
        for (i = 1; i < 6; i++, out++) {
            if (val < (th += tbl[1])) {
                inc_u16_at(out, rec_b2d2_hdr.w);
                return;
            }
        }
        inc_u16_at(out, rec_b2d2_hdr.w);
    }
}

void line_event_notify(uint8_t ev)
{
    if (rec_b2d2_hdr.w != 0) {
        switch (ev) {
        case 1:
            line_event_tick_b = tick_get();
            line_event_flag = 1;
            break;
        case 2:
            line_event_flag = 0;
            break;
        case 3:
            inc_u16_at((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x0d), rec_b2d2_hdr.w);
            line_event_tick_a = tick_get();
            break;
        case 4:
            stats_bucket_inc_by_threshold((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x15), tick_elapsed(line_event_tick_a), route_entry_pool.f.line_stats_threshold_tbl_a);
            line_event_tick_a = tick_get();
            break;
        case 5:
            inc_u16_at((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x0f), rec_b2d2_hdr.w);
            break;
        case 6:
            stats_bucket_inc_by_threshold((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x23), tick_elapsed(line_event_tick_a), route_entry_pool.f.line_stats_threshold_tbl_b);
            line_event_tick_a = tick_get();
            break;
        case 7:
            stats_bucket_inc_by_threshold((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x31), tick_elapsed(line_event_tick_a), route_entry_pool.f.line_stats_threshold_tbl_c);
            break;
        case 9:
            if (line_event_flag) {
                stats_bucket_inc_by_threshold((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x3f), tick_elapsed(line_event_tick_b), route_entry_pool.f.line_stats_threshold_tbl_d);
                line_event_flag = 0;
            }
            break;
        case 8:
            if (line_call_state == 0x0c && !line_event_suppress_flag && line_event_notify_enable)
                inc_u16_at((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x11), rec_b2d2_hdr.w);
            break;
        case 10:
            inc_u16_at((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x57), rec_b2d2_hdr.w);
            break;
        case 11:
            inc_u16_at((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x59), rec_b2d2_hdr.w);
            break;
        case 12:
            inc_u16_at((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x5b), rec_b2d2_hdr.w);
            break;
        case 13:
            inc_u16_at((uint16_t *)((uint8_t *)rec_b2d2_hdr.w + 1 + 0x13), rec_b2d2_hdr.w);
            break;
        default:
            error_report(0x49);
            error_report(0x2030);
            break;
        }
    }
}

void line_tdown_tone_stop_slots(void)
{
    slot_disarm(0xff);
    tone_seq_stop();
    modem_set_receive_then_cr3_80();
    port40_clear_bits_0_2();
    dla_handoff_status = 0;
    line_timeout_200tick_check(0x80);
    task_flags_reset_clr_slots(7);
    line_event_notify(8);
    line_call_state = 0;
    dtmf_sess_event_flags_hdlr(0x0a);
    task_evt_clear_locked(7);
}

void modem_write_cr0_1b_cr3_00(void) { modem_write_cr0_1b(); modem_write_cr3_00(); }
