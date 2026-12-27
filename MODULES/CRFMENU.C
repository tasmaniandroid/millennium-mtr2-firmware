/* CRFMENU.C -- Craft menu tree: node/item access, PIN entry, key wait, maintenance gates and list events. ROM object (pinned, one object); mixed by the original, not split.
 * 37 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint16_t dla_handoff_try_idle_check();
extern void craft_op_cleanup_task_11();
extern uint16_t dla_handoff_try_complete();
extern void craft_tel_number_show(uint8_t a, uint8_t b, uint8_t *c);
extern uint8_t craft_tel_number_write(uint8_t a, uint8_t b, uint16_t c);
extern void alarm_log_status_sync();
extern uint8_t ui_dial_flag1_test();
extern void portc3_release_signal_task();
extern void craft_string_show(uint8_t a, uint8_t b, uint8_t *c);
extern uint8_t craft_string_write(uint8_t a, uint8_t b, uint16_t c);
extern uint8_t craft_ncc_number_write(uint8_t a, uint8_t b, uint8_t *c);
extern uint8_t craft_amp_number_write(uint8_t a, uint8_t b, uint16_t c);
extern void craft_ncc_number_show(uint8_t a, uint8_t b, uint8_t *c);
extern void craft_amp_number_show(uint8_t a, uint8_t b, uint8_t *c);
extern void config_sel_cycle_next_sel0();
extern void config_sel_load_default();
extern void config_sel_refresh_state();
extern void periph_fault_bits_clear();
extern void craft_fw_version_show(void);

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CRAFT.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "ALMLOG.H"
#include "AUXSTAGE.H"
#include "CALDIGCP.H"
#include "CFGSEL.H"
#include "CRFCMD.H"
#include "CRFMENU.H"
#include "DLAHAND.H"
#include "DTMEVT.H"
#include "EEPCFGRW.H"
#include "HWBOOT.H"
#include "HWPORTC3.H"
#include "PRVTAB.H"
#include "RATADJ.H"
#include "SVCMODE.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"
/* prototypes from CRFOPS.H, KIPC.H, KSCHED.H, PERLINK.H, PERTXQ.H, RNGREC.H, SIONCC1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void cur_tcb_clear_all_flags6(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4_all(uint16_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void tcb_clear_bits_ix9_by_id(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */

#include <STRING.H>

#define W4(x) (*(uint16_t *)((uint8_t *)(x) + 1 + 1 + 1 + 1))   /* l0c_qrec.unk_04 */

/* ---- functions this module calls ---- */

extern void context_push(uint16_t a, uint16_t b, uint16_t c);
extern void crc16_table_calc(int a, uint8_t *b, uint8_t *c);
extern void memset_alt(uint8_t *p, int v, int n);
extern l0c_qrec * ncc_queue_find_free_slot();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t ncc_queue_pending_alt(const void *q, uint8_t arg);
extern void  ncc_queue_rebuild_pointers();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void  ncc_queue_slot_finalize();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void  periph_phase_request_push();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void  periph_txq_put_char();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void  ring_reset_desc_state();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags(uint16_t task, uint16_t flags);
extern void task_clear_flags4_locked(int a, int b);

/* ---- functions defined in this module ---- */
uint16_t menu_cur_item_id_get(void);
unsigned int menu_cur_node_get(void);
void menu_disarm(void);
uint8_t menu_group_done_hook(uint8_t op, uint8_t key);
uint8_t menu_node_access_code(uint8_t op, uint8_t key, uint8_t *out);
void menu_access_code_reset(void);
uint8_t menu_node_pin_entry(uint8_t op, uint8_t key, uint8_t *out);
uint8_t menu_node_keywait(uint8_t op, uint8_t key, uint8_t *out);
uint8_t menu_node_opcode_number(uint8_t op, uint8_t key, uint8_t *out);
void call_state_reset_post_103(void);
uint8_t menu_gate_maint_list(void);
void menu_gate_maint_key(uint8_t key);
uint8_t menu_node_home(uint8_t op, uint8_t key, uint8_t *out);
uint8_t menu_gate_install(void);
uint8_t maint_queue_is_full(void);
uint8_t maint_queue_has_alert_req(void);
void task11_reinit_status(uint8_t arg);
void task11_clear_lo4_flags(uint8_t mask);
void maint_state_regs_setup(uint8_t flag);
uint8_t menu_leave_hook_install_maint(void);
void task11_post_state_arm_tmo(int msg);
void call_state_post(uint16_t msg);
uint8_t ncc_maint_queue_scan(uint16_t id);
uint8_t craft_op_fix_tel_number(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_fix_ncc_number(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_fix_string(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_fix_amp(uint8_t op, uint8_t key, uint8_t *out);
void list_cursor_step_11b(uint8_t dir);
uint8_t config_table_find_by_id(uint16_t id, uint8_t flag);
void list_item_action(uint8_t a, uint8_t b);
void menu_list_event(uint8_t ev, uint8_t key);
void dispatch_menu_or_list_event(uint8_t ev, uint8_t key);
int menu_task_handler(void);
void key_event_disp_by_code(uint8_t code);
void dispatch_9032_if_c033_bit4(uint8_t a, uint8_t b);
void line_event_menu_notify(uint8_t flag);
uint8_t menu_digit_key_offer(uint8_t code);

uint16_t menu_cur_item_id_get(void) { return craft_ncc_number_msg_code; }

unsigned int menu_cur_node_get(void) { return craft_op_state_code; }

void menu_disarm(void)
{
    menu_flags &= 0xfe;
}

uint8_t menu_group_done_hook(uint8_t op, uint8_t key)
{
    uint8_t r = 0;
    switch (op) {
    case 1:
        switch (key) {
        case 0x5a:
            if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                if (!(ui_cardslot_flags.b.lo & 8)) {
                    service_msg_language_cycle();
                } else {
                    config_sel_cycle_next_sel0();
                    config_sel_refresh_state();
                    if (craft_display_copy != craft_display_src)
                        call_state_post(craft_display_src);
                }
            }
            break;
        case 0x38:
            menu_item_active = 0;
            if (menu_group_mode == 1) r = 1;
            break;
        }
        break;
    case 6:
        switch (key) {
        case 2:
            task11_reinit_status(0);
            break;
        case 1:
            craft_install_pending[0] = 1;
            config_table_find_by_id(0x3ee, 0);
            break;
        case 3:
            key += 2;
            break;
        }
        break;
    case 5:
        task11_reinit_status(0);
        break;
    }
    return r;
}

uint8_t menu_node_access_code(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t r = 0;
    switch (op) {
    case 0:
        if (ram_u8_9804 == 0x40) ram_u8_9804 = 0;
        craft_display_index = 0;
        memset_alt(access_digit_buf, 0xee, 4);
        if (((int16_t)ui_menu_timeout_b_ticks) < 0xbb8)
            craft_task11_flag_arg = 0xbb8;
        else
            craft_task11_flag_arg = ((int16_t)ui_menu_timeout_b_ticks);
        task11_clear_lo4_flags(6);
        break;
    case 6:
        switch (key) {
        case 1:
            craft_install_pending[0] = 1;
            config_table_find_by_id(0x3ee, 0);
            *out = 1;
            break;
        case 2:
            break;
        default:
            break;
        }
        break;
    case 5:
        config_table_find_by_id(0x3ed, 0);
        *out = 1;
        break;
    case 1:
        if (!(craft_op_answer_flags.b.lo & 8)) {
            switch (key) {
            case 0x60:
                menu_node_access_code(0, 0, 0);
                break;
            case 0x5a:
                config_table_find_by_id(0x3ed, 0);
                break;
            case 0x58:
                config_table_find_by_id(0x3ed, 0);
            case 0x38:
                *out = 1;
                break;
            case 0x34:
                key = 0x20;
            case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a:
            case 0x2c: case 0x2e: case 0x30: case 0x32:
                if (ram_u8_9804 == 0) {
                    menu_node_access_code(0, 0, 0);
                    ram_u8_9804 = 0x40;
                }
                if (ram_u8_9804 == 0x40 && craft_display_index < 7) {
                    task_set_flags(TASK_MENU, 2, 0x4b0);
                    nibble_array_put_next(access_digit_buf, &craft_display_index, (uint8_t)((uint8_t)(key + 0xe0) >> 1));
                    if (craft_display_index == 7) {
                        task_clear_flags(TASK_MENU, 2);
                        if (!memcmp(access_digit_buf, access_code_stored, 4)) {
                            task11_clear_lo4_flags(0x0f);
                            ram_u8_9804 = 0;
                            r = 1;
                        } else {
                            config_table_find_by_id(0x3ed, 0);
                        }
                    }
                }
                *out = 1;
                break;
            case 0x62:
                break;
            default:
                break;
            }
        } else {
            if (key != 0x5a)
                *out = 1;
        }
        break;
    case 3:
        break;
    }
    return r;
}

void menu_access_code_reset(void)
{
    menu_node_access_code(0, 0, 0);
}

uint8_t menu_node_pin_entry(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t t, m, r;
    uint16_t alerts;

    t = 0;
    m = *menu_aux_raw.p;
    r = 0;
    switch (op) {
    case 0:
        craft_display_index = 0;
        memset_alt(menu_pin_nibbles, 0xee, 3);
        craft_op_step = 2;
        dtmf_sess_event_flags_hdlr(9);
        switch (m) {
        case 0:
            config_sel_load_default();
            ui_cardslot_flags.b.lo |= 8;
            call_state_post(0x100);
            vfd_set_cursor(0x0f);
            context_push(TASK_TERMINAL_STATUS, 0x40, 0);
            break;
        case 1:
            break;
        case 2:
            break;
        }
        break;
    case 6:
        if (m == 0 && key == 3) {
            task_signal(TASK_CALL_INPUT_FLAGS, 4);
            craft_op_answer_flags.b.lo |= 8;
            r = 1;
        } else if ((key == 1 && m != 2) || key == 2) {
            task11_reinit_status(0);
        }
        *out = 1;
        break;
    case 1:
        if (craft_op_step != 2) break;
        switch (key) {
        case 0x34:
            key = 0x20;
        case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a:
        case 0x2c: case 0x2e: case 0x30: case 0x32:
            if (craft_display_index != 5) {
                key = (uint8_t)(key + 0xe0) >> 1;
                nibble_array_put_next(menu_pin_nibbles, &craft_display_index, key);
                if (m == 0 || m == 0)
                    vfd_put_char(key + 0x30);
            }
            *out = 1;
            break;
        case 0x36:
            if (craft_display_index == 5) {
                nibble_array_put_next(menu_pin_nibbles, &craft_display_index, 0x0e);
                task_clear_flags(TASK_MENU, 2);
                key = (uint16_t)menu_pin_nibbles[0] >> 4;
                if (key < 4) {
                    if (m != 0) {
                        task11_reinit_status(1);
                    } else if (!(terminal_status & 0x80) && !(craft_op_answer_flags.b.lo & 8)) {
                        config_table_find_by_id(0x3ea, 0);
                    } else {
                        t = 1;
                    }
                } else if (key < 8) {
                    ui_cardslot_flags.b.lo |= 8;
                    context_push(TASK_TERMINAL_STATUS, 0x40, 0);
                    if (m != 0) {
                        craft_op_answer_flags.b.lo |= 1;
                        config_sel_load_default();
                        ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
                        dla_handoff_try_complete(7);
                    }
                    r = 1;
                } else {
                    t = 1;
                }
                if (t) {
                    if (m == 0) {
                        task11_post_state_arm_tmo(0x137);
                        craft_op_step = 4;
                    }
                }
            }
            *out = 1;
            break;
        case 0x5a:
            if (m != 0) break;
            config_sel_cycle_next_sel0();
            config_sel_refresh_state();
            craft_display_index = 0;
            memset_alt(menu_pin_nibbles, 0xee, 3);
            craft_op_step = 2;
            call_state_post(0x100);
            vfd_set_cursor(0x0f);
            *out = 1;
            break;
        case 0x58:
            if (m != 0) break;
            call_state_post(0x100);
            vfd_set_cursor(0x0f);
            craft_display_index = 0;
            memset_alt(menu_pin_nibbles, 0xee, 3);
            *out = 1;
            break;
        case 0x38:
            if (m == 0) {
                ui_cardslot_flags.b.lo &= 0xf7;
                config_sel_init_b();
                alerts = 0;
                if (ncc_queue_pending_alt(ncc_alarm_queue.raw, 0)) alerts |= 0x0800;
                if (ncc_queue_pending_alt(ncc_maint_queue.raw, 0)) alerts |= 0x0040;
                if (ncc_call_req_pend) alerts |= 0x8000;
                if (term_fault_word_b.b.lo & 3) { alerts |= 0x1000; craft_status_flags_9845 |= 8; }
                if (config_image.sig2 == 0x1f2e && alerts != 0)
                    task_signal(TASK_DLA, alerts);
                stat_flags_update_by_op(0, 0);
                config_table_find_by_id(0x3ed, 0);
            }
            *out = 1;
            break;
        }
        break;
    case 5:
        if (m == 3) *out = 1;
        break;
    case 2:
        menu_node_pin_entry(0, 0, out);
        break;
    case 3:
        break;
    }
    return r;
}

uint8_t menu_node_keywait(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t r = 0;
    switch (op) {
    case 0:
        if (craft_op_answer_flags.b.lo & 8) {
            craft_op_answer_flags.b.lo |= 1;
            if (dla_handoff_status == 2 || stream_guard != 0) {
                call_state_post(0x102);
                craft_op_answer_flags.b.craft_op_status_flags |= 1;
                craft_op_step = 3;
            } else {
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
                task_clear_flags4_locked(TASK_MENU, 0xe000);
                r = 1;
            }
            task11_clear_lo4_flags(6);
        } else {
            call_state_post(0x101);
            task_clear_flags_lo4(TASK_MENU, 6);
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_mid, 0, 0);
            craft_op_step = 2;
        }
        break;
    case 6:
        if (key == 1) {
            craft_op_answer_flags.b.lo |= 1;
            if (dla_handoff_status == 2 || stream_guard != 0) {
                if (dla_handoff_try_idle_check(1)) {
                    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
                    task_clear_flags4_locked(TASK_MENU, 0xe000);
                    r = 1;
                } else {
                    call_state_post(0x102);
                    craft_op_answer_flags.b.craft_op_status_flags |= 1;
                    craft_op_step = 3;
                }
            } else {
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
                task_clear_flags4_locked(TASK_MENU, 0xe000);
                r = 1;
            }
            task11_clear_lo4_flags(6);
            *out = 1;
        }
        break;
    case 1:
        switch (key) {
        case 0x38:
            if (craft_op_step == 2) task11_reinit_status(1);
            *out = 1;
            break;
        }
        break;
    case 5:
        task11_reinit_status(0);
        break;
    case 3:
        if (craft_op_step == 3) {
            if ((int)key & 0xe0) {
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
                r = 1;
            }
        }
        break;
    }
    return r;
}

uint8_t menu_node_opcode_number(uint8_t op, uint8_t key, uint8_t *out)
{
    if (op == 6 && key == 1 && craft_op_state_code == 0x3ea) {
        task11_reinit_status(1);
        return 0;
    }
    if (op == 1 && craft_op_step == 3)
        return 0;
    if (craft_op_state_code == 0x3ea)
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_short, 0, 0);
    else
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
    switch (key) {
    case 0x34:
        key = 0x20;
    case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a:
    case 0x2c: case 0x2e: case 0x30: case 0x32:
        if (craft_display_index == 3) return 0;
        if (craft_op_step == 4) call_state_reset_post_103();
        key = (uint8_t)(key + 0xe0) >> 1;
        craft_op_out_of_service_msg = craft_op_out_of_service_msg * 10 + key;
        vfd_put_char(key + 0x30);
        craft_display_index = craft_display_index + 1;
        return 0;
    case 0x38:
        if (craft_display_index == 0) break;
    case 0x36:
        if (craft_display_index == 0) return 0;
        if (craft_op_out_of_service_msg >= 0x384) {
            if (craft_op_state_code == 0x3ea) {
                craft_op_step = 4;
                task11_post_state_arm_tmo(0x104);
                craft_display_index = 0;
                return 0;
            }
        }
        if (ncc_maint_queue_scan(craft_op_out_of_service_msg)) {
            task11_post_state_arm_tmo(0x105);
            craft_op_step = 3;
            return 0;
        }
        if (key == 0x38) break;
    case 0: case 0x58:
        call_state_reset_post_103();
        return 0;
    case 2:
        if (craft_op_step == 3) break;
        call_state_reset_post_103();
        return 0;
    case 0x5a:
        *out = 1;
        return 0;
    default:
        return 0;
    }
    return 1;
}

/* call_state_reset_post_103: a call routine between menu routines -- the ROM places it here (link order kept) */

void call_state_reset_post_103(void)
{
    craft_op_step = 0;
    call_state_post(0x103);
    vfd_set_cursor(0x11);
    craft_op_out_of_service_msg = 0;
    craft_display_index = 0;
}

uint8_t menu_gate_maint_list(void)
{
    uint8_t t;
    craft_op_answer_flags.b.craft_op_status_flags |= 2;
    t = terminal_status;
    maint_state_regs_setup(0);   /* portable literal across 0a/0c overlap */
    if (!(t & 0x80)) {
        craft_op_answer_flags.b.lo |= 0x80;
        dtmf_sess_event_flags_hdlr(4);
        return 1;
    }
    task11_post_state_arm_tmo(0x138);
    return 0;
}

void menu_gate_maint_key(uint8_t key)
{
    timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
    switch (key) {
    case 0x36:
        if (craft_op_state_code == 0x3e9)
            config_table_find_by_id(0x3eb, 0);
        break;
    case 0x5a:
        config_sel_cycle_next_sel0();
        config_sel_refresh_state();
        call_state_post(craft_display_src);
        break;
    case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a: case 0x2c:
    case 0x2e: case 0x30: case 0x32: case 0x34:
        break;
    }
}

uint8_t menu_node_home(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t i;

    switch (op) {
    case 0:
        task11_clear_lo4_flags(6);
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        menu_aux_raw.p = &craft_install_pending[0];
        if (!(craft_op_answer_flags.b.lo & 8)) {
            call_state_post(0x101);
            if (!(boot_state_tab_master.ev_latched.svc_ui_status_flags & 1))
                craft_op_answer_flags.b.lo |= 0x40;
        } else {
            if ((terminal_status & 0x80) || (!(input_status_b4c3 & 0x20) && config_image.sig2 == 0x1f2e)) {
                call_state_post(0x106);
            } else {
                call_state_post(0x107);
                for (i = 0; i < 2; i++)
                    vfd_put_char(0x20);
                craft_fw_version_show();
                craft_install_pending[0] = 1;
            }
        }
        break;
    case 1:
        switch (key) {
        case 0x24: case 0x26: case 0x28: case 0x2a: case 0x2c:
        case 0x2e: case 0x30: case 0x32:
            if (!craft_install_pending[0]) {
                *out = 1;
                config_table_find_by_id(0x3eb, 0);
                menu_list_event(1, key);
            }
            break;
        case 0x36:
            *out = 1;
            if (!craft_install_pending[0])
                config_table_find_by_id(0x3eb, 0);
            break;
        case 0x38:
            *out = 1;
            config_table_find_by_id(0x3e9, 0);
            break;
        case 0x22: case 0x34:
            break;
        }
        break;
    case 6:
        if (key == 1) *out = 1;
        break;
    }
    return 0;
}

uint8_t menu_gate_install(void)
{
    uint8_t r = 1;
    if (menu_gate_maint_list()) {
        call_teardown_clr_tsk_slots();
        ncc_provision_flags |= 1;
        craft_install_param.w = 0;
        if (!config_block_rw((uint8_t *)&craft_install_param.w, 0x18, 2))
            term_fault_word_b.b.craft_change_flags |= 0x800;
        config_apply_default_sel();
        periph_txq_put_char(0x3d);
        provision_tables_load_all();
        menu_gate_cfg_block_cmd = 2;
        crc16_table_calc(0x48, &menu_gate_crc_in_a, &menu_gate_crc_in_b);
        r = config_block_rw(&menu_gate_cfg_block_cmd, 2, 1);
        r &= config_block_rw(&config_image.sel_count, 3, 1);
        r &= config_block_rw(&config_image.config_sel_lo_byte, 0x7c, 1);
        r &= config_block_rw(&config_image.config_sel_hi_byte, 0x75, 1);
        if (r != 1)
            term_fault_word_b.b.craft_change_flags |= 0x800;
        periph_txq_put_char(0x34);
        periph_phase_request_push(0xb);
        return 1;
    }
    return 0;
}

uint8_t maint_queue_is_full(void)
{
    if (ncc_maint_queue.f.unacked == *(uint16_t *)ncc_maint_queue.f._r1) return 1;
    return 0;
}

uint8_t maint_queue_has_alert_req(void)
{
    l0c_qrec *p;

    if (ncc_maint_queue.f.unacked == 0) return 0;
    for (p = (l0c_qrec *)ncc_maint_queue.f.base; p < (l0c_qrec *)ncc_maint_queue.f.end; p = (l0c_qrec *)(ncc_maint_queue.f.stride + (uint16_t)p)) {
        if (p->tag == 0x80 && W4(p) >= 0x384 && W4(p) != 0x3e4) return 1;
    }
    return 0;
}

void task11_reinit_status(uint8_t arg)
{
    uint16_t alerts;

    task11_clear_lo4_flags(0x0f);
    cur_tcb_clear_all_flags6(TASK_MENU);
    tcb_clear_bits_ix9_by_id(TASK_MENU, 8);
    task_evt_clear_locked(TASK_MENU);
    ncc_dla_state_flags.b.craft_call_mode_flags |= 0x40;
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfe;
    config_sel_init_b();
    ui_cardslot_flags.b.lo &= 0xf7;

    if (craft_op_answer_flags.b.lo & 0x01) ncc_maint_queue_scan(0x3e4);
    if (craft_op_answer_flags.b.craft_op_status_flags & 0x02) maint_state_regs_setup(1);

    alerts = 0;
    if ((maint_queue_opt_flags & 1) && !(event_grp23.w & 2)) {
        if (maint_queue_has_alert_req() || maint_queue_is_full())
            alerts |= 0x0040;
    } else if (ncc_queue_pending_alt(ncc_maint_queue.raw, 0))
        alerts |= 0x0040;
    if (ncc_queue_pending_alt(ncc_alarm_queue.raw, 0)) alerts |= 0x0800;
    if (ncc_call_req_pend) alerts |= 0x8000;
    if (term_fault_word_b.b.lo & 3) { alerts |= 0x1000; craft_status_flags_9845 |= 8; }

    if (config_image.sig2 == 0x1f2e && alerts != 0)
        task_signal(TASK_DLA, alerts);

    if (craft_op_answer_flags.b.lo & 0x40) boot_state_tab_copy_c.ev_reported.ui_craft_answer_flag |= 1;
    craft_op_answer_flags.w &= 0x0008;

    if (arg != 0 || !(craft_op_answer_flags.w & 8) || config_image.sig2 != 0x1f2e)
        stat_flags_update_by_op(0, 0);
    else if (craft_op_answer_flags.w & 8)
        service_msg_display(service_msg_code);

    config_table_find_by_id(0x3e8, 0);
}

void task11_clear_lo4_flags(uint8_t mask)
{
    task_clear_flags_lo4(TASK_MENU, mask & 0x0f);
    if (mask & 0x06) timer_cancel(TASK_MENU, 6, 0xc000);
    if (mask & 0x02) timer_cancel(TASK_MENU, 2, 0xc000);
    if (mask & 0x04) timer_cancel(TASK_MENU, 4, 0xc000);
    if (mask & 0x01) timer_cancel(TASK_MENU, 1, 0xc000);
    if (mask & 0x08) timer_cancel(TASK_MENU, 8, 0xc000);
    if (mask & 0x100) timer_cancel(TASK_MENU, 0x100, 0xc000);
}

void maint_state_regs_setup(uint8_t flag)
{
    uint8_t r;
    alarm_log_status_sync();
    event_flag_tables_update(0, 3, 0);
    event_flag_tables_update(1, 0x16, 0);
    r = 0;
    if (!(terminal_status & 0x80)) {
        cdr_list_ring.f.err = 1;
        ring_reset_desc_state(cdr_list_ring.raw);
        if (cdr_list_ring.f.stored.u == cdr_list_ring.f.capacity.u) r = 0x10;
    }
    if (flag) r |= 0x20;
    event_flag_tables_update(2, (uint8_t)~r, 0);
    event_flag_tables_update(3, 0x82, 0);
    event_flag_tables_update(4, 0xdf, 0);
    terminal_status &= 0x1f;
    if (!flag) {
        craft_install_done_flag = 0;
        term_fault_word_b.w &= 0x0603;
        term_fault_word_a.w &= 0x01f1;
    } else {
        term_fault_word_b.w &= 0x0f03;
        term_fault_word_a.w &= 0x03f3;
    }
}

uint8_t menu_leave_hook_install_maint(void)
{
    maint_state_regs_setup(1);
    periph_fault_bits_clear();
    if (ncc_dla_state_flags.b.craft_call_mode_flags & 4)
        craft_op_cleanup_task_11();
    return 1;
}

void task11_post_state_arm_tmo(int msg)
{
    uint16_t t;
    if (msg != 0) {
        craft_display_copy = msg;
        call_state_post(msg);
    }
    if ((int)ui_menu_timeout_ticks < 200)
        t = 200;
    else
        t = ui_menu_timeout_ticks;
    task_set_flags(TASK_MENU, 1, t);
}

void call_state_post(uint16_t msg)
{
    craft_display_src = msg;
    ui_state_set(msg);
}

uint8_t ncc_maint_queue_scan(uint16_t id)
{
    l0c_qrec *fr;
    l0c_qrec *p;

    if ((fr = ncc_queue_find_free_slot(ncc_maint_queue.raw)) == 0) {
        if (id < 0x384) return 1;
        ncc_queue_rebuild_pointers(ncc_maint_queue.raw);
        for (p = (l0c_qrec *)ncc_maint_queue.f.base; p < (l0c_qrec *)ncc_maint_queue.f.end; p = (l0c_qrec *)(ncc_maint_queue.f.stride + (uint16_t)p)) {
            if (p->tag == 0 || (p->tag == 0x80 && W4(p) < 0x384)) {
                fr = p;
                break;
            }
            if (p->tag == 0x80 && W4(p) < id) {
                if (fr == 0 || W4(fr) > W4(p))
                    fr = p;
            }
        }
        if (fr == 0) return 1;
        ncc_maint_queue.f.err = 1;
        fr->tag = 0;
        ncc_maint_queue.f.unacked--;
        ncc_maint_queue.f.free_slots--;
    }
    craft_op_answer_flags.b.lo |= 0x10;
    W4(fr) = id;
    memcpy(((uint8_t *)fr + 1 + 1 + 1 + 1 + 1 + 1), menu_pin_nibbles, 3);
    ncc_queue_slot_finalize(ncc_maint_queue.raw, fr, 0);
    ncc_queue_rebuild_pointers(ncc_maint_queue.raw);
    return 0;
}

uint8_t craft_op_fix_tel_number(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t r = 0;
    switch (op) {
    case 0:
        craft_tel_number_show(op,key,out);
        craft_op_step = 2;
        break;
    case 1:
        *out = 1;
        switch (craft_op_step) {
        case 2:
            if (key == 0x36) r = 1;
            else if (key == 0x58) { craft_tel_number_write(0, 0, 0); craft_op_step = 4; }
            break;
        case 3:
        case 4:
            if (craft_tel_number_write(op, key, out)) r = 1;
            else if (key == 0x58) craft_op_step = 4;
            break;
        }
        break;
    }
    return r;
}

uint8_t craft_op_fix_ncc_number(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t r = 0;
    switch (op) {
    case 0:
        craft_ncc_number_show(0,0,0);
        craft_op_step = 2;
        break;
    case 1:
        *out = 1;
        switch (craft_op_step) {
        case 2:
            if (key == 0x36) r = 1;
            else if (key == 0x58) { craft_ncc_number_write(0, 0, 0); craft_op_step = 4; }
            break;
        case 3:
        case 4:
            if (craft_ncc_number_write(op, key, out)) r = 1;
            else if (key == 0x58) craft_op_step = 4;
            break;
        }
        break;
    }
    return r;
}

uint8_t craft_op_fix_string(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t r = 0;
    switch (op) {
    case 0:
        craft_string_show(0,0,0);
        craft_op_step = 2;
        break;
    case 1:
        *out = 1;
        switch (craft_op_step) {
        case 2:
            if (key == 0x36) r = 1;
            else if (key == 0x58) { craft_string_write(0, 0, 0); craft_op_step = 4; }
            break;
        case 3:
        case 4:
            if (craft_string_write(op, key, out)) r = 1;
            else if (key == 0x58) craft_op_step = 4;
            break;
        }
        break;
    }
    return r;
}

uint8_t craft_op_fix_amp(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t r = 0;
    switch (op) {
    case 0:
        craft_amp_number_show(0,0,0);
        craft_op_step = 2;
        break;
    case 1:
        *out = 1;
        switch (craft_op_step) {
        case 2:
            if (key == 0x36) r = 1;
            else if (key == 0x58) { craft_amp_number_write(0, 0, 0); craft_op_step = 4; }
            break;
        case 3:
        case 4:
            if (craft_amp_number_write(op, key, out)) r = 1;
            else if (key == 0x58) craft_op_step = 4;
            break;
        }
        break;
    }
    return r;
}

void list_cursor_step_11b(uint8_t dir)
{
    uint8_t again, moved;
    do {
        again = 0;
        moved = 0;
        if ((menu_list_cursor < menu_list_count - 1 && dir) || (menu_list_cursor > 0 && !dir)) {
            if (dir) {
                menu_cur_raw.l0c_item_v = (l0c_item *)((uint16_t)menu_cur_raw.l0c_item_v + 0x0b);
                menu_list_cursor++;
            } else {
                menu_cur_raw.l0c_item_v = (l0c_item *)((uint16_t)menu_cur_raw.l0c_item_v - 0x0b);
                menu_list_cursor--;
            }
            moved = 1;
        } else if (menu_group_mode == 1) {
            if (dir) {
                menu_cur_raw.l0c_item_v = (l0c_item *)menu_list_items_base.w;
                menu_list_cursor = 0;
            } else {
                menu_cur_raw.l0c_item_v = (l0c_item *)((uint16_t)menu_list_count * 0x0b + menu_list_items_base.w - 0x0b);
                menu_list_cursor = menu_list_count - 1;
            }
            moved = 1;
        } else {
            task11_reinit_status(0);
        }
        if (moved) {
            craft_op_step = 1;
            menu_list_item_id = craft_ncc_number_msg_code;
            craft_ncc_number_msg_code = menu_cur_raw.l0c_item_v->id;
            if (menu_cur_raw.l0c_item_v->aux) {
                menu_aux_raw.p = menu_cur_raw.l0c_item_v->aux;
            } else {
                memset_alt(craft_install_pending, 0, 8);
                menu_aux_raw.p = craft_install_pending;
            }
            if (menu_group_mode == 2) {
                if (menu_cur_raw.l0c_item_v->msg_b)
                    call_state_post(menu_cur_raw.l0c_item_v->msg_b);
                task11_clear_lo4_flags(0x0f);
                menu_item_active = 1;
                if (menu_cur_group_l0c_grp->flags & 1)
                    timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, *menu_cur_group_l0c_grp->timeout_p, 0, 0);
                else
                    task_set_flags(TASK_MENU, 2, *menu_cur_group_l0c_grp->timeout_p);
                again = menu_cur_raw.l0c_item_v->handler(0, 0, 0);
                if (again)
                    menu_item_active = 0;
            } else {
                if (!(menu_cur_raw.l0c_item_v->flags & 1)) {
                    if (craft_ncc_number_msg_code == 0xde && !(craft_menu_opt_flags & 2))
                        again = 1;      /* skip item 0xde unless the option bit is set */
                    else
                        call_state_post(menu_cur_raw.l0c_item_v->msg_a);
                } else
                    again = 1;
            }
        }
    } while (again);
}

/* config_table_find_by_id: a config routine between list routines -- the ROM places it here (link order kept) */

uint8_t config_table_find_by_id(uint16_t id, uint8_t flag)
{
    uint8_t found, i, j, cnt, mode, ok, idx;
    l0c_item *it;
    l0c_grp *g;

    found = 0;
    i = 0;
    g = (l0c_grp *)menu_groups_raw;
    for (; i < menu_group_count && !found; i++) {
        mode = g->mode;
        it = g->items;
        if (g->id == id) {
            idx = 0;
            found = 1;
        } else {
            cnt = g->count;
            for (j = 0; j < cnt && !found; j++) {
                if (it->id == id) {
                    found = 1;
                    idx = j;
                } else {
                    it = (l0c_item *)((uint16_t)it + 0x0b);
                }
            }
            if (!found)
                g = (l0c_grp *)((uint16_t)g + 0x0f);
        }
    }
    if (found) {
        if (flag != 0 || craft_op_state_code == g->id) {
            ok = 1;
        } else {
            menu_cur_group_l0c_grp->leave_fn();
            if (g->gate_fn()) ok = 1;
            else ok = 0;
        }
        if (ok) {
            menu_list_prev_cursor = menu_list_cursor = idx;
            craft_display_copy = 0;
            craft_display_src = 0xff;
            craft_op_answer_flags.b.craft_op_status_flags &= 0xe6;
            menu_group_mode = g->mode;
            menu_list_count = g->count;
            menu_item_active = 0;
            menu_list_items_base.w = (uint16_t)g->items;
            menu_cur_raw.l0c_item_v = it;
            menu_cur_group_l0c_grp = g;
            craft_op_state_code = g->id;
            craft_ncc_number_msg_code = menu_list_item_id = it->id;
            if (!menu_cur_raw.l0c_item_v->aux)
                menu_aux_raw.p = craft_install_pending;
            else
                menu_aux_raw.p = menu_cur_raw.l0c_item_v->aux;
            task11_clear_lo4_flags(0x0f);
            if (menu_cur_group_l0c_grp->flags & 1)
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, *menu_cur_group_l0c_grp->timeout_p, 0, 0);
            else
                task_set_flags(TASK_MENU, 2, *menu_cur_group_l0c_grp->timeout_p);
            if (mode == 2) {
                menu_item_active = 1;
                craft_op_step = 1;
                if (menu_cur_raw.l0c_item_v->handler(0, 0, 0))
                    list_cursor_step_11b(1);
            } else {
                menu_list_key_entry = 0;
                craft_display_index = 0;
                menu_list_flags = 0;
                call_state_post(menu_cur_raw.l0c_item_v->msg_a);
            }
        }
    }
    return found;
}

void list_item_action(uint8_t a, uint8_t b)
{
    uint8_t flag = 0;
    if (menu_cur_raw.l0c_item_v->handler(a, b, (int)&flag) == 0) {
        if (flag != 0)
            return;
        if (menu_cur_group_l0c_grp->done_fn(a, b) == 0)
            return;
        menu_item_active = 0;
        list_cursor_step_11b(1);
    } else {
        menu_item_active = 0;
        if (flag == 0)
            menu_cur_group_l0c_grp->done_fn(a, b);
        list_cursor_step_11b(1);
    }
}

void menu_list_event(uint8_t ev, uint8_t key)
{
    l0c_item *p;
    uint8_t i, found, out;
    switch (ev) {
    case 6:
        if (menu_item_active) {
            out = 0;
            if (!menu_cur_raw.l0c_item_v->handler(6, key, (int)&out))
                menu_item_active = 0;
            if (out)
                break;
            if (!menu_cur_group_l0c_grp->done_fn(ev, key))
                break;
            menu_item_active = 0;
        } else {
            if (key == 2)
                task11_reinit_status(0);
        }
        break;
    case 2:
        if (menu_list_flags & 2)
            menu_list_flags &= 0xfd;
        if (!menu_item_active) {
            call_state_post(menu_cur_raw.l0c_item_v->msg_a);
            break;
        }
        if (menu_cur_raw.l0c_item_v->handler(2, 2, (int)&out)) {
            menu_item_active = 0;
            call_state_post(menu_cur_raw.l0c_item_v->msg_a);
        }
        break;
    case 5:
        task11_reinit_status(0);
        break;
    case 3:
    case 4:
        if (!menu_item_active)
            break;
        out = 0;
        if (menu_cur_raw.l0c_item_v->handler(ev, key, (int)&out)) {
            menu_item_active = 0;
            call_state_post(menu_cur_raw.l0c_item_v->msg_a);
        }
        break;
    case 1:
        if (menu_item_active) {
            out = 0;
            if (menu_cur_raw.l0c_item_v->handler(1, key, (int)&out)) {
                menu_item_active = 0;
                call_state_post(menu_cur_raw.l0c_item_v->msg_a);
            }
            if (out)
                break;
            if (!menu_cur_group_l0c_grp->done_fn(ev, key))
                break;
            menu_item_active = 0;
            call_state_post(menu_cur_raw.l0c_item_v->msg_a);
            break;
        }
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        switch (key) {
        case 0x22:
            if (menu_list_flags & 2)
                break;
            if (!(menu_list_flags & 1)) {
                if (menu_cur_raw.l0c_item_v->msg_b)
                    call_state_post(menu_cur_raw.l0c_item_v->msg_b);
                craft_op_step = 1;
                menu_item_active = 1;
                if (menu_cur_group_l0c_grp->flags & 1)
                    timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, *menu_cur_group_l0c_grp->timeout_p, 0, 0);
                else
                    task_set_flags(TASK_MENU, 2, *menu_cur_group_l0c_grp->timeout_p);
                if (menu_cur_raw.l0c_item_v->handler(0, 0, 0)) {
                    menu_item_active = 0;
                    call_state_post(menu_cur_raw.l0c_item_v->msg_a);
                }
                break;
            }
        case 0x34:
            if (!(menu_list_flags & 3))
                break;
        case 0x24: case 0x26: case 0x28: case 0x2a: case 0x2c: case 0x2e: case 0x30: case 0x32:
            if (key == 0x34)
                key = 0;
            else
                key = (uint8_t)(key + 0xe0) >> 1;
            if (!(menu_list_flags & 1)) {
                menu_list_key_entry = key;
                craft_display_index = 1;
                call_state_post(0x108);
                vfd_set_cursor(0x11);
                menu_list_flags |= 1;
                menu_list_flags &= 0xfd;
            } else {
                menu_list_key_entry = menu_list_key_entry * 10 + key;
                craft_display_index++;
            }
            vfd_put_char(key + 0x30);
            if (craft_display_index == 3) {
                found = 0;
                if (menu_list_key_entry == 0xde && !(craft_menu_opt_flags & 2)) {
                    found = 0;          /* item 0xde is not selectable unless the option bit is set */
                } else {
                i = 0;
                p = (l0c_item *)menu_list_items_base.w;
                for (; i < menu_list_count; p++, i++) {
                    if (p->id == menu_list_key_entry) {
                        if ((p->flags & 1) && !(menu_cur_raw.l0c_item_v->flags & 1)) {
                            menu_list_item_id = craft_ncc_number_msg_code;
                            menu_list_prev_cursor = menu_list_cursor;
                        }
                        craft_ncc_number_msg_code = p->id;
                        menu_list_cursor = i;
                        menu_item_active = 0;
                        menu_cur_raw.l0c_item_v = p;
                        if (!menu_cur_raw.l0c_item_v->aux)
                            menu_aux_raw.p = craft_install_pending;
                        else
                            menu_aux_raw.p = menu_cur_raw.l0c_item_v->aux;
                        found = 1;
                        call_state_post(menu_cur_raw.l0c_item_v->msg_a);
                        break;
                    }
                }
                }
                if (!found) {
                    task11_post_state_arm_tmo(0x109);
                    menu_list_flags |= 2;
                }
                menu_list_flags &= 0xfe;
            }
            break;
        case 0x54:
            if (!(menu_list_flags & 3))
                list_cursor_step_11b(0);
            break;
        case 0x36: case 0x56:
            if (!(menu_list_flags & 3))
                list_cursor_step_11b(1);
            break;
        case 0x5a:
            if (!(menu_list_flags & 2)) {
                config_sel_cycle_next_sel0();
                config_sel_refresh_state();
            }
        case 0x58:
            if (menu_list_flags & 3) {
                craft_display_index = 0;
                menu_list_key_entry = 0;
                call_state_post(0x108);
                vfd_set_cursor(0x11);
                break;
            }
        case 2:
            call_state_post(menu_cur_raw.l0c_item_v->msg_a);
            break;
        case 0x38:
            if (menu_list_flags & 2)
                break;
            if (!(menu_cur_raw.l0c_item_v->flags & 1))
                break;
            craft_ncc_number_msg_code = menu_list_item_id;
            menu_list_cursor = menu_list_prev_cursor;
            menu_cur_raw.l0c_item_v = (l0c_item *)((uint16_t)menu_list_prev_cursor * 0x0b + menu_list_items_base.w);
            if (!menu_cur_raw.l0c_item_v->aux)
                menu_aux_raw.p = craft_install_pending;
            else
                menu_aux_raw.p = menu_cur_raw.l0c_item_v->aux;
            call_state_post(menu_cur_raw.l0c_item_v->msg_a);
            break;
        }
        break;
    }
}

/* dispatch_menu_or_list_event: a dispatch routine between menu routines -- the ROM places it here (link order kept) */

void dispatch_menu_or_list_event(uint8_t ev, uint8_t key)
{
    if (menu_group_mode == 1)
        menu_list_event(ev, key);
    else
        list_item_action(ev, key);
}

int menu_task_handler(void)
{
    uint8_t k;

    event_grp23.w |= event_grp0.w & 0xff0f;
    if (event_grp23.b.queue_events & 0x10) {
        ui_state_set(0x22);
        task11_reinit_status(1);
    }
    if (event_grp23.b.queue_events & 0x20) {
        config_table_find_by_id(0x3ee, 1);
        task11_reinit_status(1);
    }
    if (!(ring_flags.b.lo & 0x10)) return 0;
    if (event_grp23.b.queue_events & 0x40) {
        if (craft_install_check_code == 0x15) craft_install_done_flag = 1;
    }
    if (event_grp23.b.queue_events & 0x80) {
        menu_flags |= 1;
        if (hw_input_sense(0))
            craft_op_answer_flags.b.lo |= 8;
        else
            craft_op_answer_flags.b.lo &= 0xf7;
        if (ui_cardslot_flags.b.lo & 8) {
            config_sel_init_default();
            if (craft_ncc_number_msg_code == 0x3fc || !(craft_op_answer_flags.b.lo & 8)) {
                task11_reinit_status(1);
            } else {
                if ((craft_op_state_code == 0x3e8 && craft_ncc_number_msg_code == 0x3f1) || craft_op_state_code == 0x3eb || craft_op_state_code == 0x3e9) {
                    if (config_image.sig2 == 0x1f2e) craft_install_pending[0] = 0;
                    else craft_install_pending[0] = 1;
                    config_table_find_by_id(0x3f1, 1);
                } else if (config_image.sig2 == 0x1f2e) {
                    craft_install_pending[0] = 2;
                    config_table_find_by_id(0x3ee, 1);
                } else {
                    craft_install_pending[0] = 1;
                    config_table_find_by_id(0x3f1, 1);
                }
                if (!(ncc_dla_state_flags.b.lo & 1)) {
                    task11_reinit_status(1);
                    ui_state_set(0x22);
                }
            }
        } else {
            config_table_find_by_id(0x3ed, 1);
            if (!(ncc_dla_state_flags.b.lo & 1)) ui_state_set(0x22);
        }
        return 0;
    } else {
        if (event_grp23.b.queue_events & 8) event_grp23.b.menu_event_flags |= 1;
        if ((int)event_grp23.b.menu_event_flags & 0xff) {
            if (craft_op_answer_flags.b.craft_op_status_flags & 1) {
                k = (int)event_grp23.b.menu_event_flags & 0xff;
                dispatch_menu_or_list_event(3, k);
            }
        }
        if (event_grp23.b.queue_events & 1) {
            if (craft_display_copy == craft_display_src)
                dispatch_menu_or_list_event(2, 2);
        }
        if (event_grp23.b.queue_events & 6)
            dispatch_menu_or_list_event(5, 5);
    }
    return 0;
}

void key_event_disp_by_code(uint8_t code)
{
    if (!(ring_flags.b.lo & 0x10)) return;
    if (!(menu_flags & 1)) return;
    if (ui_dial_flag1_test()) {
        if (dla_handoff_flags & 1) {
            if (config_image.sig2 == 0x1f2e) {
                if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) return;
            }
        }
    }
    if (!(craft_op_answer_flags.b.craft_op_status_flags & 0x10)) {
        if (code > 0x62) return;
    }
    if (code == 0x60) {
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x1a) {
            ncc_dla_state_flags.b.craft_call_mode_flags &= 0xe5;
            if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
                stat_flags_update_by_op(0, 0);
        }
    }
    if (!(((uint8_t *)menu_cur_raw.p)[2] & 4)) {
        task11_clear_lo4_flags(2);
        if (((uint8_t *)menu_cur_group_l0c_grp)[3] & 1)
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE,
                   *(uint16_t *)(*(uint16_t **)((uint8_t *)(uint8_t *)menu_cur_group_l0c_grp + 4)), 0, 0);
        else
            task_set_flags(TASK_MENU, 2,
                   *(uint16_t *)(*(uint16_t **)((uint8_t *)(uint8_t *)menu_cur_group_l0c_grp + 4)));
    }
    if (code == 0x62)
        vfd_ctrl_cmd(0x14, 0);
    dispatch_menu_or_list_event(1, code);
}

void dispatch_9032_if_c033_bit4(uint8_t a, uint8_t b)
{
    if ((ring_flags.b.lo & 0x10) && (menu_flags & 1) && (craft_op_answer_flags.b.craft_op_status_flags & 8))
        dispatch_menu_or_list_event(4, b);
}

void line_event_menu_notify(uint8_t flag)
{
    uint8_t ev;
    if ((ring_flags.b.lo & 0x10) != 0 && (menu_flags & 1) != 0) {
        task_signal(TASK_CALL_INPUT_FLAGS, 4);
        if (card_async_timeout_c > 0 && flag != 0) {
            task_clear_flags_lo4_all(TASK_CARD_ASYNC_SESS);
            portc3_release_signal_task();
        }
        if (flag != 0) {
            ev = 1;
            craft_op_answer_flags.b.lo |= 8;
        } else {
            ev = 2;
            craft_op_answer_flags.b.lo &= 0xf7;
        }
        dispatch_menu_or_list_event(6, ev);     /* 2.12: no ncc_dla_state_flags bit0 condition */
    }
}

uint8_t menu_digit_key_offer(uint8_t code)
{
    uint8_t r = 0;
    if (!(dla_handoff_flags & 1)) {
        if ((ui_cardslot_flags.b.lo & 8) || ram_u8_9804 == 0x40 || ram_u8_9804 == 0) {
            key_event_disp_by_code(code);
            r = 1;
        }
    }
    return r;
}
