/* CALPHVAL.C -- Call phase nibble validate; call phase set from slot. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 3c, logical 54BD-5F49; 2 C function(s).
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
#include "AUXDEV.H"
#include "CALCLIDX.H"
#include "CALPHNRM.H"
#include "CALPHVAL.H"
#include "CDRSUM.H"
#include "KUTIL.H"
#include "PERTXQ.H"
/* prototypes from RNGREC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void ring_entry_rec_tbl_write(uint8_t *p, uint8_t idx, uint8_t wr);












#undef SUB






























/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern uint8_t ring_entry_guard_write(uint8_t *sum, uint16_t wr);

/* ---- functions defined in this module ---- */
void call_phase_set_from_slot(void);
uint8_t call_phase_nibble_validate(uint8_t a, uint8_t b2);

void call_phase_set_from_slot(void)
{
    uint8_t ph;

    if ((call_flags_9466 & 4) && (call_flags_a & 1)) {
        call_route_hdr.call_state_9445 = (call_mode_9465 & 0xf0) | line_records.aafd[ui_call_screen_tab_index].phase;
    }
    call_phase_update_by_event(&call_route_hdr.call_state_9445, (uint8_t *)&call_class_a, 3);
    if (!(dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) && (rec33_table.lrec_a0d8[coin_class_idx].flags & 1)
          && call_coin_route_pending && !(call_flags_a & 1)))
        call_mode_9465 = call_route_hdr.call_state_9445;
    ph = 0;
    switch (call_mode_9465 & 0x0f) {
    case 3: ph = 0x0a; break;
    case 4: ph = 0x0b; break;
    case 5: ph = 0x0c; break;
    case 6: ph = 0x0d; break;
    case 7: ph = 8; break;
    case 8: ph = 0x0e; break;
    case 9: ph = 0x0f; break;
    case 10: ph = 9; break;
    }
    if (ph)
        call_phase_nibble_validate(4, ph);
}

uint8_t call_phase_nibble_validate(uint8_t a, uint8_t b2)
{
    uint8_t b, x, sum, ctl;
    struct cstat st;
    int q, p;

    b = b2;
    if (a & 8)
        call_phase_valid_flags &= 0xbf;
    if (a & 0x10)
        call_phase_valid_flags |= 0x40;
    if (a & 4) {
        if (b2 == 7)
            call_phase_valid_flags |= 0x80;
        else {
            if (call_phase_valid_flags & 0x3f) {
                error_report(0x53);
                error_report(0x2030);
                call_phase_valid_flags &= 0xc0;
            }
            call_phase_valid_flags |= b2;
        }
    }
    if (a & 1)
        b = call_phase_valid_flags;
    if (call_stats_record_ptr.w && (a & 3) && ((a & 0x20) | !(call_phase_valid_flags & 0x40))) {
        switch (b & 0x3f) {
        case 10: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x0d)), call_stats_record_ptr.w); break;
        case 11: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x0f)), call_stats_record_ptr.w); break;
        case 12: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x11)), call_stats_record_ptr.w); break;
        case 13: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x13)), call_stats_record_ptr.w); break;
        case 1: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x15)), call_stats_record_ptr.w); break;
        case 2: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x17)), call_stats_record_ptr.w); break;
        case 3: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x19)), call_stats_record_ptr.w); break;
        case 8: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x1b)), call_stats_record_ptr.w); break;
        case 14: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x1d)), call_stats_record_ptr.w); break;
        case 15: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x1f)), call_stats_record_ptr.w); break;
        case 6: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x21)), call_stats_record_ptr.w); break;
        case 5: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x25)), call_stats_record_ptr.w); break;
        case 9: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x23)), call_stats_record_ptr.w); break;
        case 4: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x27)), call_stats_record_ptr.w); break;
        case 7: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x2b)), call_stats_record_ptr.w); inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + 0x2d + ui_call_screen_tab_index * 2), call_stats_record_ptr.w); break;
        case 16:
            inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x49)), call_stats_record_ptr.w);
            switch (call_mode_9465 & 0x0f) {
            case 3: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x0d)), call_stats_record_ptr.w); break;
            case 4: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x0f)), call_stats_record_ptr.w); break;
            case 5: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x11)), call_stats_record_ptr.w); break;
            case 6: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x13)), call_stats_record_ptr.w); break;
            case 1: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x17)), call_stats_record_ptr.w); break;
            case 2: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x19)), call_stats_record_ptr.w); break;
            case 7: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x1b)), call_stats_record_ptr.w); break;
            case 11: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x21)), call_stats_record_ptr.w); break;
            case 10: inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x23)), call_stats_record_ptr.w); break;
            }
            break;
        case 17:
            break;
        default:
            error_report(0x53);
            error_report(0x2030);
            break;
        }
        if (ui_dial_flag0_test()) {
            inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x4b)), call_stats_record_ptr.w);
            if (call_aux_stage == 5)
                inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (0x4f)), call_stats_record_ptr.w);
            ui_dial_flags |= 0x8000;
        }
        if (index_image_valid) {
            call_class_idx_get(&x);
            ring_entry_rec_tbl_write(&st, x, 0);
            ring_entry_guard_write(&sum, 0);
            ctl = card_type_tbl.rec36[card_type_idx].f;
            if (ctl & 1)
                q = p = (int)&st.a[2] - (int)&st.a[0];
            else {
                q = (int)&st.a[22] - (int)&st.a[0];
                p = (int)&st.a[20] - (int)&st.a[0];
            }
#define SUB(arr) \
            switch (call_mode_9465 & 0xf0) { \
            case 0x30: inc_u16_at((uint16_t *)&arr[0], (uint16_t)&sum); break; \
            case 0x40: inc_u16_at((uint16_t *)&arr[2], (uint16_t)&sum); break; \
            case 0x60: inc_u16_at((uint16_t *)&arr[4], (uint16_t)&sum); break; \
            case 0x50: inc_u16_at((uint16_t *)(arr + p), (uint16_t)&sum); break; \
            case 0x80: inc_u16_at((uint16_t *)&arr[6], (uint16_t)&sum); break; \
            case 0x90: inc_u16_at((uint16_t *)&arr[8], (uint16_t)&sum); break; \
            case 0xa0: inc_u16_at((uint16_t *)&arr[10], (uint16_t)&sum); break; \
            case 0xb0: inc_u16_at((uint16_t *)&arr[12], (uint16_t)&sum); break; \
            case 0xc0: case 0xd0: case 0xe0: break; \
            }
            switch (b & 0x3f) {
            case 10: SUB(st.a) break;
            case 11: SUB(st.b) break;
            case 12: SUB(st.c) break;
            case 13: SUB(st.d) break;
            case 8: inc_u16_at(&st.e[0], (uint16_t)&sum); break;
            case 14:
                if (call_mode_flags_9464 & 2)
                    inc_u16_at((uint16_t *)(st.d + q), (uint16_t)&sum);
                else switch (dial_class_variant) {
                case 0: inc_u16_at((uint16_t *)(st.a + q), (uint16_t)&sum); break;
                case 1: inc_u16_at((uint16_t *)(st.b + q), (uint16_t)&sum); break;
                case 2: inc_u16_at((uint16_t *)(st.c + q), (uint16_t)&sum); break;
                }
                break;
            case 16:
                switch (call_mode_9465 & 0x0f) {
                case 3: inc_u16_at((uint16_t *)(st.a + q), (uint16_t)&sum); break;
                case 4: inc_u16_at((uint16_t *)(st.b + q), (uint16_t)&sum); break;
                case 5: inc_u16_at((uint16_t *)(st.c + q), (uint16_t)&sum); break;
                case 6: inc_u16_at((uint16_t *)(st.d + q), (uint16_t)&sum); break;
                default: inc_u16_at(&st.e[2], (uint16_t)&sum); break;
                }
                break;
            case 9: inc_u16_at(&st.e[3], (uint16_t)&sum); break;
            }
            switch (b & 0x3f) {
            case 14: case 16:
                if (dial_pack_state_9582 == 2 && !(call_flags_9540 & 2)) inc_u16_at(&st.e[6], (uint16_t)&sum);
                else inc_u16_at(&st.e[7], (uint16_t)&sum);
                break;
            case 8: case 9: case 10: case 11: case 12: case 13:
                if (dial_pack_state_9582 == 2) {
                    if (call_flags_9540 & 2) inc_u16_at(&st.e[7], (uint16_t)&sum);
                    else inc_u16_at(&st.e[6], (uint16_t)&sum);
                }
                break;
            }
            ring_entry_rec_tbl_write(&st, x, 1);
            return ring_entry_guard_write(&sum, 1);
        }
    }
}
