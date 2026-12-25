/* CALALLOC.C -- Call alloc wrapper and class-prefix redecode.
 * Window 27, logical 76D0-78C1; 2 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_call_class_prefix_redecode
	.public	_call_alloc_wrapper
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_route_copy_digits();
extern void call_route_rebuild_string();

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
#include "UI.H"
#include "CALL.H"
#include "CALALLOC.H"
#include "CALDIAL.H"
#include "CALROUTE.H"
#include "DLAHAND.H"
#include "LRCSTATE.H"
#include "UIMODE.H"





/* ---- functions this module calls ---- */

extern void dial_class_match_route(uint8_t *a, uint8_t *b);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t call_alloc_wrapper(uint8_t a);
void call_class_prefix_redecode(void);

uint8_t call_alloc_wrapper(uint8_t a)
{
    uint8_t r = 0;
    (void)a;
    if (call_alloc_route_code_gate() == 0) {
        if (dial_pack_state_9582 == 2 && lrec_cur_id_if_source_is_1() == 0) {
            if (!(call_flags_9540 & 2)) {
                if (call_cond_line_flg_bit3_set() && !(call_alloc_suppress_flags & 2))
                    r = 1;
                else if (call_cond_line_flg_bit3_clr() && !(call_alloc_suppress_flags & 8))
                    r = 1;
            }
        } else {
            if (!(call_alloc_suppress_flags & 1) && ((ui_prompt_mode_flags & 1) || (event_grp0.b.line_call_status_flags & 0x20)))
                r = 1;
            else if (lrec_cur_id_if_source_is_1() && !(call_alloc_suppress_flags & 4))
                r = 1;
        }
        if (r) {
            dla_handoff_try_idle_check(1);
            call_mode_9465 = (call_mode_9465 & 0xf0) | 0x0b;
            if (dial_pack_state_9582 == 2)
                ui_post_result_to_task10(0);
            else
                ui_post_result_to_task10(1);
            call_state = 0x11;
        } else if (call_rate_not2_or_flag_chk()) {
            call_route_rebuild_string(call_route_index_sel);
        }
    }
    return r;
}

void call_class_prefix_redecode(void)
{
    uint8_t B[8];
    uint8_t *q;
    uint8_t v;
    uint8_t A[0x34];
    uint8_t saved;

    call_route_copy_digits();
    if ((rec33_table.rows[call_mode_arg_942b][0x1b] & 2) || (rec33_table.rows[call_mode_arg_942b][0x1b] & 4)) {
        memset(A, 0, 0x34);
        memset(B, 0, 8);
        if (call_dial_record_type_flag == 1)
            v = 7;
        else
            v = 5;
        q = A;
        dial_digit_cursor = (uint8_t *)(v + 0x94ba);
        saved = call_digits_fed_count;
        call_digits_fed_count = 0;
        while (*dial_digit_cursor != 0) {
            *q++ = *dial_digit_cursor++;
            call_digits_fed_count++;
        }
        call_route_hdr.dial_state_clear_flag = 0;
        dial_class_match_route(A, B);
        if (B[0] == 1) {
            memcpy(&call_class_a.status, B, 8);
            memcpy(dial_digit_buf, A, 0x34);
            call_flags_a &= 0xf7;
            call_route_index_sel = 0xff;
        } else
            call_digits_fed_count = saved;
    }
}
