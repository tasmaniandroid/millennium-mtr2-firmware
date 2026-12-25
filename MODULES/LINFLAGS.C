/* LINFLAGS.C -- Line flags 011 and call mode 9465 select.
 * Window 63, logical 550D-57C7; 2 C function(s).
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
#include "PROMPT.H"
#include "GLOBALS.H"
#include "CALL.H"



#include "CPUZ180.H"
#include "CALCLTBL.H"
#include "CALDIAL.H"
#include "CALREC.H"
#include "LINFLAGS.H"
#include "RATTARIF.H"
/* prototypes from CALROUTE.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void call_route_finalize(void);
extern uint8_t call_route_select_index(uint8_t k);




/* ---- functions this module calls ---- */
extern uint8_t route_select_by_rate_mode(uint16_t v);

/* ---- functions defined in this module ---- */
uint8_t line_flags_bits_011(void);
uint8_t call_mode_9465_select(void);

uint8_t line_flags_bits_011(void)
{
    if ((call_msg_digit_buf.line_flags_93cc & 1) && (call_msg_digit_buf.line_flags_93cc & 2) && !(call_msg_digit_buf.line_flags_93cc & 4))
        return 1;
    return 0;
}

uint8_t call_mode_9465_select(void)
{
    uint8_t mode;
    uint8_t rv;
    uint8_t r3;
    uint8_t r4;

    rv = 0;
    if ((call_input_mode == 1 || (call_mode_flags_985c & 1) || (call_input_mode == 2 && !(ncc_dla_state_flags.b.craft_call_mode_flags & 4)))
        && !(((call_mode_flags_985c & 1) || (call_input_mode == 2 && !(ncc_dla_state_flags.b.craft_call_mode_flags & 4))) && (call_class_a.type & 0x0f) == 8)) {
        call_mode_9465 = (call_mode_9465 & 0xf0) | 0x0b;
        return 0;
    }
    call_record_publish();
    if (call_class_a.status == 1 && !(call_class_a.flags & 1))
        mode = 6;
    else
        mode = 1;
    if ((call_mode_flags_9464 & 2) && mode != 6 && (call_mode_flags_aabe & 2)) {
        mode = 9;
        call_mode_flags_9464 |= 4;
    }
    if ((call_mode_flags_9464 & 4) || mode == 6) {
        r3 = tariff_load_by_mode(mode, route_triple_a);
        switch (r3) {
        case 0:
            if (call_class_a.type == 0x2f)
                call_class_a.type = call_mode_value_tbl[v_2f3e[tariff_mode & 0x0f]];
            if (tariff_mode == 5)
                dial_class_variant = 1;
            if (tariff_mode == 6)
                dial_class_variant = 2;
            if ((call_class_a.type & 0xf0) == 0x40) {
                switch (tariff_mode) {
                case 5:
                    call_class_a.type = 0x44;
                    break;
                case 6:
                    call_class_a.type = 0x45;
                    break;
                }
            }
            call_route_finalize();
            if (call_mode_sel_code != 0xff || (call_flags_a & 8)) {
                r4 = call_route_select_index(call_mode_param_b49d[0]);
                if (r4 != 0 && r4 != 0xff && !call_mode_busy_flag) {
                    if (!(call_flags_a & 8)) {
                        call_mode_sel_code = r4;
                        call_class_table_lookup(call_mode_sel_code);
                    }
                    r4 = route_select_by_rate_mode(call_mode_param_b49d[0]);
                    if (call_mode_sel_code != r4) {
                        if (!call_gate_by_cls_rate_mode(call_mode_arg_942b, call_mode_param_b49d[0]))
                            ui_prompt_mode_flags |= 2;
                    }
                    call_flags_a |= 2;
                }
            }
            rv = 1;
            break;
        case 1:
        case 3:
        case 6:
            if (r3 != 6 && line_flags_bits_011()) {
                rv = 0;
                break;
            }
            ui_prompt_mode_flags |= 2;
            if (tariff_mode == 0)
                dial_class_variant = 1;
            else if (tariff_mode == 7)
                dial_class_variant = 2;
            else if (tariff_mode == 8)
                dial_class_variant = 0;
            else if (call_mode_flag_a5a2)
                dial_class_variant = 2;
            else
                dial_class_variant = 1;
            if ((call_class_a.type & 0xf0) == 0x40) {
                switch (tariff_mode) {
                case 5:
                    call_class_a.type = 0x44;
                    break;
                case 6:
                    call_class_a.type = 0x45;
                    break;
                }
            }
            if (tariff_mode == 8 || tariff_mode == 0)
                call_route_finalize();
            rv = 1;
            break;
        case 2:
        case 5:
            rv = 0;
            break;
        case 4:
            ui_prompt_mode_flags |= 2;
            if (call_mode_flag_a5a2)
                dial_class_variant = 2;
            else
                dial_class_variant = 1;
            rv = 1;
            break;
        }
    } else {
        ui_prompt_mode_flags |= 2;
        rv = 1;
    }
    return rv;
}
