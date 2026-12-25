/* CRFCMD.C -- Craft command result set, coin-unit check, value compare; craft op cleanup task 11. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 54, logical 7138-7B14; 4 C function(s).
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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "UI.H"
#include "CRAFT.H"


#include <STRING.H>


#include "CPUZ180.H"
#include "CRFCMD.H"
#include "CRFMENU.H"
#include "CRFOPS.H"
#include "PERLINK.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clr_ev_bits_by_id_exit(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void tcb_or_flags4_by_id_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */







#define F4936() timer_slot_start(0x11, 2, 0x108, tmr_w_2f8b, 0, 0)

/* ---- functions this module calls ---- */
extern void cur_tcb_clear_all_flags6(uint16_t a);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_clear_flags4_locked(uint16_t a, uint16_t b);
extern void task_set_flags(uint8_t task, uint16_t val, uint16_t deadline);
extern void tcb_clear_bits_ix9_by_id(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint8_t craft_cmd_result_set(uint8_t op, uint8_t kind, uint8_t val, uint8_t cmd);
uint8_t craft_op_check_coin_unit(uint8_t a, uint8_t b, uint8_t *out);
uint8_t craft_value_cmp_code_62_63(uint8_t a, uint8_t b);
void craft_op_cleanup_task_11(void);

uint8_t craft_cmd_result_set(uint8_t op, uint8_t kind, uint8_t val, uint8_t cmd)
{
    if (op == 4) {
        if (kind == 'I' || kind == 'D') {
            tcb_or_flags4_by_id_locked(0x11, 8);
            craft_op_step = 0x0a;
            craft_digit_entry_prompt(0, 0, 2, kind, craft_op_step == 0x0a);
            return 0;
        }
        craft_op_step = val;
        periph_cmd_arg_dispatch(cmd);
    } else if (op == 3) {
        craft_op_step = val;
        periph_cmd_arg_dispatch(cmd);
        task_set_flags(0x11, 4, 0x3e8);
    }
    return 1;
}

uint8_t craft_op_check_coin_unit(uint8_t a, uint8_t b, uint8_t *out)
{
    uint8_t r;
    uint8_t buf[2];
    switch (a) {
    case 3:
        if (!(b & 1)) return 0;
        break;
    case 1:
        if (b == 0x36) break;
        if (b == 0x38 && craft_op_state_code == 0x3e9) {
            *out = 1;
            return 0;
        }
    case 2:
        return 0;
    default:
        break;
    }
    switch (craft_op_step) {
    case 1:
        if (config_image.install_mode == 1) return 1;
        call_state_post(0x115);
        craft_op_answer_flags.b.craft_op_status_flags |= 9;
        task_clr_ev_bits_by_id_exit(0x11, 8);
        tcb_clear_bits_ix9_by_id(0x11, 8);
        periph_cmd_arg_dispatch(0x67);
        task_set_flags(0x11, 4, 0x64);
        craft_op_step = 2;
        break;
    case 2:
        if (a == 4 && (b == 0x41 || b == 0x44 || b == 0x49)) {
            F4936();
            periph_cmd_arg_dispatch(0x6c);
            task_set_flags(0x11, 4, 0x1f4);
            craft_op_step = 5;
            break;
        }
        if (a == 4 && b == 0x45) {
            F4936();
            periph_cmd_arg_dispatch(0x6b);
            craft_op_step = 3;
            task_set_flags(0x11, 4, 0x19);
            break;
        }
        if (a == 4 || a == 3) {
            F4936();
            craft_digit_entry_prompt(0, 0, 2, 0x61, 1);
            craft_op_step = 4;
            break;
        }
        break;
    case 4:
        if (a != 1) return 0;
        craft_op_answer_flags.b.craft_op_status_flags &= 0xf7;
        F4936();
        if (b != 0x36) break;
        F4936();
        *out = 1;
        if (craft_op_state_code == 0x3e9) {
            craft_op_step = 1;
            return craft_op_check_coin_unit(0, 0, 0);
        }
        periph_phase_request_push(3);
        periph_phase_request_push(7);
        return 1;
    case 3:
        F4936();
        periph_cmd_arg_dispatch(0x6c);
        task_set_flags(0x11, 4, 0x1f4);
        craft_op_step = 5;
        craft_install_pending[0] = 0;
        break;
    case 5:
        if (a != 3) break;
        if (craft_install_pending[0] < 0x10) {
            if (coin_unit_flags_tab[craft_install_pending[0]] & 1) buf[0] = 0x65;
            else buf[0] = 0x64;
            buf[1] = t1e_tab_2f2e[craft_install_pending[0]++];
            periph_tx_bytes(buf, 2);
            task_set_flags(0x11, 4, 6);
            break;
        }
        periph_cmd_arg_dispatch(0x6b);
        task_set_flags(0x11, 4, 6);
        craft_op_step = 7;
        break;
    case 7:
        if (a == 3) {
            periph_cmd_arg_dispatch(0x6b);
            task_set_flags(0x11, 4, 0x19);
            craft_op_step = 8;
            break;
        }
        if (a == 4) {
            F4936();
            craft_op_step = 6;
            F4936();
            break;
        }
        break;
    case 8:
        if (a == 3) {
            periph_cmd_arg_dispatch(0x67);
            task_set_flags(0x11, 4, 0x64);
            craft_op_step = 9;
            break;
        }
        if (a == 4) {
            F4936();
            craft_op_step = 6;
            break;
        }
        break;
    case 6:
        if (a != 3) break;
        craft_digit_entry_prompt(0, 0, 2, 0x61, 1);
        craft_op_step = 4;
        break;
    case 9:
        if (a == 4 && b == 0x41) {
            F4936();
            periph_phase_request_push(6);
            call_state_post(0x134);
            task_set_flags(0x11, 4, 0x3e8);
            craft_op_step = 0x0b;
            break;
        }
        if (a == 4 || a == 3) {
            F4936();
            craft_digit_entry_prompt(0, 0, 2, 0x61, 1);
            craft_op_step = 4;
            break;
        }
        break;
    case 11:
    case 12:
        if (a == 1) return 0;
        if (a == 3) r = 0x65;
        else {
            F4936();
            if (!craft_value_cmp_code_62_63(b, 0x68)) break;
            if (!craft_value_cmp_code_62_63(b, 0x69)) break;
            r = craft_value_cmp_code_62_63(b, 0xff);
        }
        if (r == 0x69) break;
        if (r == 0) {
            vfd_clear_screen();
            task_set_flags(0x11, 4, 0x44c);
            if (craft_op_step == 0x0b) {
                ui_state_post_notify(0x134, 0, 0x64);
                craft_op_step = 0x0c;
                break;
            }
            ui_state_post_notify(0x135, 0, 0x64);
            craft_op_step = 0x0d;
            break;
        }
        craft_digit_entry_prompt(0, 0, 2, r, 1);
        periph_phase_request_push(3);
        task_set_flags(0x11, 4, 0x190);
        tcb_or_flags4_by_id_locked(0x11, 8);
        craft_op_step = 0x0a;
        break;
    case 10:
        if (a == 1) {
            F4936();
            craft_op_answer_flags.b.craft_op_status_flags &= 0xf7;
            vfd_clear_screen();
            if (b == 0x38) {
                tcb_clear_bits_ix9_by_id(0x11, 8);
                craft_op_step = 0x12;
                return 0;
            }
            if (b == 0x36) {
                if (craft_op_state_code == 0x3e9) {
                    tcb_clear_bits_ix9_by_id(0x11, 8);
                    return 0;
                }
                periph_phase_request_push(3);
                periph_phase_request_push(7);
                return 1;
            }
        }
        if (a == 3) {
            if (craft_op_state_code != 0x3e9) break;
            craft_op_answer_flags.b.craft_op_status_flags |= 8;
            periph_cmd_arg_dispatch(0x67);
            task_set_flags(0x11, 4, 0x64);
            craft_op_step = 9;
            break;
        }
        break;
    case 13:
        if (a == 1) return 0;
        if (a == 3) r = 0x65;
        else {
            F4936();
            r = craft_value_cmp_code_62_63(b, 0xff);
        }
        if (r == 0x69) break;
        if (r == 0) {
            craft_op_step = 0x0e;
            periph_phase_request_push(3);
            task_set_flags(0x11, 4, 0x3e8);
            call_state_post(0x148);
            break;
        }
        tcb_or_flags4_by_id_locked(0x11, 8);
        craft_op_step = 0x0a;
        craft_digit_entry_prompt(0, 0, 2, r, craft_op_step == 0x0a);
        periph_phase_request_push(3);
        task_set_flags(0x11, 4, 0x190);
        break;
    case 14:
        craft_cmd_result_set(a, b, 0x0f, 0x72);
        break;
    case 15:
        if (craft_cmd_result_set(a, b, 0x10, 0x63))
            call_state_post(0x149);
        break;
    case 16:
        craft_cmd_result_set(a, b, 0x11, 0x72);
        break;
    case 17:
        craft_cmd_result_set(a, b, 0x12, 0x0b);
        if (a == 4 && b != 0x49 && b != 0x44) {
            vfd_clear_screen();
            craft_op_answer_flags.b.craft_op_status_flags &= 0xf7;
            craft_digit_entry_prompt(0, 0, 2, 0, 0);
        }
        break;
    case 18:
        if (a == 3) return 1;
        break;
    }
    return 0;
}

uint8_t craft_value_cmp_code_62_63(uint8_t a, uint8_t b)
{
    if (a == 0x30) return 0x63;
    if (a >= 0 && a <= 0x0f) {
        if (b == 0xff) return 0;
        if (a == b) return 0;
        return 0x62;
    }
    if (a == 0x68) return 0;
    if (a == 0x69) return 0;
    if (a == 0x44) return 0x68;
    if (a == 0x49) return 0x67;
    if (a == 0x4a) return 0x67;
    if (a == 0x47) return 0x64;
    return 0x69;
}

void craft_op_cleanup_task_11(void)
{
    swipe_disable();
    swipe_state_clear();
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfb;
    task_clear_flags(0x11, 4);
    task_clear_flags4_locked(0x11, 0xff00);
    cur_tcb_clear_all_flags6(0x11);
}
