/* DIAPARSE.C -- Dial-string prefix parse and node push/pop/advance.
 * Window 51, logical 5FEE-64FC; 4 C function(s), 2 assembly routine(s).
 */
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
#include "UI.H"
#include "CALL.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "DIAPARSE.H"
#include "PERTXQ.H"



struct sm_rec {                     /* *sm_cba5 */
    uint8_t  reply_task;    /* +0 */
    uint16_t reply_mask;    /* +1 */
    uint8_t  unk_03[3];
    uint8_t  mode;          /* +6 */
    uint8_t  unk_07;
    uint8_t  asci_cfg;      /* +8 */
    struct sm_cfg *prof;    /* +9 */
    uint16_t pause_ticks;   /* +0xb */
    uint8_t  seq_0d[3];     /* +0d  [1],[2] -> 926a/926b */
    uint8_t  tx_10[3];      /* +10  [1],[2] -> 9262/9263 */
};










/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t msg_prio_compat_check_b51(uint8_t a, uint8_t b);
uint8_t dialstr_parse_prefix(const uint8_t *cur);
uint8_t dialstr_advance_node(const uint8_t **cur, uint8_t *res);
uint8_t dialstr_pop_node(const uint8_t **cur, uint8_t *res);

uint8_t msg_prio_compat_check_b51(uint8_t a, uint8_t b)
{
    if (b == a || a == 0x14 || (b != 0x0b && b != 0x0c && a == 0x11))
        return 1;
    else if (b == 0x0a) {
        if (a == 0x10 || a == 0x13)
            return 1;
    } else if (b == 0x01) {
        if (a == 0x10)
            return 1;
    } else if (b != 0x0b && b != 0x0c) {
        if (a == 0x12 || a == 0x13)
            return 1;
    }
    return 0;
}

uint8_t dialstr_parse_prefix(const uint8_t *cur)
{
    uint8_t r;
    uint8_t res = 2;

    if (dialstr_parse_done_flag != 0) return 1;
    for (;;) {
        if (*cur == 0) break;
        if (dial_match_flags & 8)
            *(route_list.raw + (uint8_t)(route_list_count - 1) * 2 + 1) &= 0xFB;
        if (dial_match_flags & 2) {
            r = dialstr_advance_node(&cur, &res);
            if (r == 1) break;
            if (r == 2) continue;
        } else {
            if (msg_prio_compat_check_b51(line_rec_cur_ptr.route_ent->data[dial_match_pos] & 0x1F, *cur & 0x1F)) {
                r = dialstr_push_node_state(&cur, &res);
                if (r == 1) break;
                if (r == 2) continue;
            }
        }
        r = dialstr_pop_node(&cur, &res);
        if (r == 1) break;
    }
    return res;
}

uint8_t dialstr_advance_node(const uint8_t **cur, uint8_t *res)
{
    uint8_t r = 0;

    if (msg_prio_compat_check_b51(line_rec_cur_ptr.route_ent->data[(uint8_t)(line_rec_cur_ptr.route_ent->len - 1)] & 0x1F, **cur & 0x1F)) {
        if (++dial_match_pos >= line_rec_cur_ptr.route_ent->data[line_rec_cur_ptr.route_ent->len]) {
            *res = 3; r = 1;
        } else {
            *res = 4; (*cur)++; r = 2;
        }
    } else {
        if (++dial_match_pos >= line_rec_cur_ptr.route_ent->data[line_rec_cur_ptr.route_ent->len]) {
            *res = 1; r = 1;
        } else {
            (*cur)++;
        }
    }
    return r;
}

/* dialstr_push_node_state (51:6222): hand-written routine in ASM\DIAPARSE.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
uint8_t dialstr_push_node_state()
{
#asm
	.include	"ASM\DIAPARSE.ASI"
#endasm
}

/* dialstr_push_node_flags (51:62d7): bank 51, logical 62d7-63eb, 277 B) -- hand assembly, ASM\DIAPAR_2.ASI */
#asm
	.cseg
	.include	"ASM\DIAPAR_2.ASI"
#endasm

uint8_t dialstr_pop_node(const uint8_t **cur, uint8_t *res)
{
    uint8_t r = 0;

    *res = 2;
    *cur -= dial_match_pos;
    if (dial_match_flags & 0x0A) route_list_count--;
    dial_match_pos = 0;
    dial_match_flags = 0;
    dial_match_entry_idx = line_rec_cur_ptr.route_ent->prev;
    line_rec_cur_ptr.route_ent  = (route_ent_t *)(route_entry_pool.raw + dial_match_entry_idx);
    if (dial_match_entry_idx >= 0xB4) {
        error_report(0x853);
        *res = 1;
        return 1;
    }
    while (dial_match_entry_idx == 0) {
        if (route_list_count > 0) {
            line_rec_cur_ptr.route_ent  = (route_ent_t *)(route_entry_pool.raw + (dial_match_entry_idx = route_list.raw[--route_list_count * 2]));
            if (*(route_list.raw + route_list_count * 2 + 1) & 1) {
                dial_match_flags |= 1;
            } else {
                *cur -= line_rec_cur_ptr.route_ent->len;
                dial_match_entry_idx = line_rec_cur_ptr.route_ent->prev;
                line_rec_cur_ptr.route_ent  = (route_ent_t *)(route_entry_pool.raw + dial_match_entry_idx);
            }
        } else {
            *res = 1;
            return 1;
        }
    }
    return r;
}
