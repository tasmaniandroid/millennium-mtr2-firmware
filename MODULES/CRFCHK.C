/* CRFCHK.C -- Craft op checks: 9035 and card reader; craft op task-11 flag set. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 54, logical 7B15-7FCC; 3 C function(s).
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
#include "UI.H"
#include "CRAFT.H"
#include "EEPROM.H"


#include <STRING.H>


#include "CPUZ180.H"
#include "CFGSEL.H"
#include "CRFCHK.H"
#include "CRFCMD.H"
#include "CRFMENU.H"
#include "CRFOPS.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "TMRSLOT.H"
#include "VFDDRV.H"
/* prototypes from KIPC.H, KSCHED.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */







/* ---- functions this module calls ---- */
extern void context_push(uint16_t a, uint16_t b, uint16_t c);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void task_set_flags(uint8_t task, uint16_t val, uint16_t deadline);

/* ---- functions defined in this module ---- */
void craft_op_msg_or_task11_flag(uint16_t x);
uint8_t craft_op_check_cardreader(uint8_t op, uint8_t fl, uint8_t *out);
void craft_op_task11_flag_set(uint16_t a, uint16_t b, uint16_t c);

void craft_op_msg_or_task11_flag(uint16_t x)
{
    if (craft_op_state_code == 0x3e9)
        call_state_post(x);
    else
        craft_op_task11_flag_set(x, 7, 1);
}

uint8_t craft_op_check_cardreader(uint8_t op, uint8_t fl, uint8_t *out)
{
    uint16_t v;

    switch (op) {
    case 0:
        if (config_image.install_mode == 3)
            return 1;
        craft_op_answer_flags.b.craft_op_status_flags |= 1;
        config_sel_refresh_state();
        craft_cardreader_check_flag = 0;
        swipe_sensors_read();
        ui_input_sub_a = 0;
        ui_input_count = 0;
        craft_op_step = 2;
        if (swipe_sensor_p40b1 || card_cmd_enable_flag) {
            craft_op_task11_flag_set(0x119, 2, 0);
            return 0;
        }
    case 2:
        switch (craft_op_step) {
        case 2:
            ncc_dla_state_flags.b.craft_call_mode_flags |= 4;
            task_or_byte6(0x11, 0x40);
            context_push(0x16, 0x80, 0);
            swipe_rx_set_enable();
            swipe_reset_restart_dma();
        case 8:
            craft_op_task11_flag_set(2, 9, 0);
            craft_op_answer_flags.b.craft_op_status_flags |= 0x20;
            break;
        case 9:
            craft_op_task11_flag_set(4, 8, 0);
            craft_op_answer_flags.b.craft_op_status_flags |= 0x20;
            break;
        case 7:
            craft_op_cleanup_task_11();
            if (craft_op_state_code == 0x3e9) {
                craft_op_check_cardreader(0, 0, 0);
            } else {
                return 1;
            }
        case 4:
        case 5:
            craft_op_step = 8;
            craft_op_msg_or_task11_flag(0x119);
            break;
        }
        break;
    case 1:
        if (fl == 0x38) {
            if (craft_op_state_code == 0x3e9) {
                *out = 1;
                break;
            }
        }
        if ((craft_op_step == 6 && fl == 0x36) || fl == 0x38) {
            timer_slot_start(0x11, 2, 0x108, tmr_w_2f8b, 0, 0);
            craft_op_cleanup_task_11();
            return 1;
        }
        break;
    case 3:
        if (fl & 0x40) {
            timer_slot_start(0x11, 2, 0x108, tmr_w_2f8b, 0, 0);
            fl = fl & 0xfe;
            task_clear_flags(0x11, 4);
            switch (swipe_rx_status_code) {
            case 0:
                if (craft_op_step == 4 || craft_op_step == 5) {
                    craft_op_step = 3;
                    task_set_flags(0x11, 4, 0x1f4);
                }
                break;
            case 1:
                task_set_flags(0x11, 4, ui_input_timeout_ticks);
                craft_op_step = 4;
                task_clear_flags(0x11, 1);
                return 0;
            case 2:
                craft_cardreader_check_flag = 1;
                vfd_clear_screen();
                task_set_flags(0x11, 4, ui_task_flags_arg);
                craft_op_step = 5;
                task_clear_flags(0x11, 1);
                return 0;
            case 4:
                craft_op_step = 8;
                ui_input_sub_a = 0;
                ui_input_count = 0;
                craft_cardreader_check_flag = 0;
                craft_op_msg_or_task11_flag(7);
                break;
            case 5:
                craft_op_step = 8;
                ui_input_sub_a = 0;
                ui_input_count = 0;
                craft_cardreader_check_flag = 0;
                craft_op_msg_or_task11_flag(8);
                break;
            case 6:
                craft_op_step = 8;
                v = 9;
                switch (++ui_input_sub_a) {
                case 1:
                    craft_op_task11_flag_set(5, 0, 1);
                    break;
                default:
                    ui_input_sub_a = 0;
                    if (craft_cardreader_check_flag)
                        craft_op_msg_or_task11_flag(9);
                    else
                        craft_op_msg_or_task11_flag(0x11a);
                    break;
                }
                craft_cardreader_check_flag = 0;
                break;
            case 10:
            case 11:
                swipe_rx_set_enable();
            case 3:
                craft_cardreader_check_flag = 0;
                craft_op_step = 8;
                v = 9;
                switch (++ui_input_count) {
                case 1:
                    v = 6;
                case 2:
                    craft_op_task11_flag_set(v, 0, 1);
                    break;
                default:
                    ui_input_count = 0;
                    craft_op_msg_or_task11_flag(0x11b);
                    break;
                }
                break;
            case 7:
                swipe_disable();
                call_state_post(0x123);
                vfd_set_cursor(0);
                if (!(dial_pack_flags_9586 & 1))
                    craft_digit_entry_handler(0, 0, 0x14, 4, card_digits, out);
                else
                    craft_digit_entry_handler(0, 0, 0x14, 5, card_swipe_field_buf, out);
                craft_op_cleanup_task_11();
                craft_op_step = 6;
                break;
            case 16:
                craft_op_step = 8;
                craft_op_msg_or_task11_flag(0x11a);
                craft_cardreader_check_flag = 0;
                break;
            }
        }
        if (fl & 1) {
            switch (craft_op_step) {
            case 3:
                craft_op_task11_flag_set(2, 9, 0);
                break;
            case 4:
                craft_op_task11_flag_set(5, 0, 1);
                break;
            case 5:
                craft_op_task11_flag_set(3, 0, 1);
                break;
            }
        }
        break;
    }
    return 0;
}

void craft_op_task11_flag_set(uint16_t a, uint16_t b, uint16_t c)
{
    task11_post_state_arm_tmo(a);
    if ((uint8_t)c)
        task_set_flags(0x11, 1, craft_task11_flag_arg);
    if ((uint8_t)b)
        craft_op_step = (uint8_t)b;
}
