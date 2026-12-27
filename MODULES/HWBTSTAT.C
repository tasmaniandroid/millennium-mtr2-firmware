/* HWBTSTAT.C -- Boot state-variable init (b06_boot_state_init, formerly gap 0x7a53).
 * 1 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void dialstr_clear_state();
void ret_stub_b06_7c4f(void);
void ret_stub_b06_7c50(void);
void board_io_latches_init(void);
void coin_uart_state_init(void);
void modem_regs_init_defaults(void);
extern void periph_link_reset();
void state_vars_init(void);
extern void menu_disarm();
extern void cmd_table_reset();
extern void card_slots_init();
extern void card_buffers_clear();

#include "TCB.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "NCCFRAME.H"
#include "APDUFN.H"
#include "NCC.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "BUFRING.H"
#include "CMDTAB.H"
#include "CRDATR.H"
#include "CRDSLOT.H"
#include "CRFMENU.H"
#include "DIASTR.H"
#include "HWBRDINI.H"
#include "KTIME.H"
#include "MDMREG.H"
#include "PERLINK.H"
#include "VFDDRV.H"

#include <STRING.H>

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

extern void uart1_idle_handlers_on_reset(void);

/* ---- functions defined in this module ---- */
void boot_state_init(void);

void boot_state_init(void)
{
    const uint8_t *src; /* ix-2 */

    ret_stub_b06_7c4f();
    ret_stub_b06_7c50();
    board_io_latches_init();
    modem_probe_variant();
    modem_pulse_reg1();
    coin_uart_state_init();
    state_vars_init();
    modem_regs_init_defaults();
    wdog_strobe();
    memset(task_table, 0, 0x2e * sizeof(Tcb));
    cur_tcb = task_table;
    for (src = (const uint8_t *)task_desc_table; cur_tcb < &task_table[0x2e]; src += 8) {
        memcpy(cur_tcb, src, 6);
        cur_tcb++;
    }
    boot_stage_flags = 0;
    ncc_dla_state_flags.w = 0;
    hw_input3_sense_level = 0;
    timer_hw_input_sense_level = 0;
    terminal_status_phase = 0;
    ncc_call_req_cur.w = 0;
    line_retry_count = 0;
    ram_96fe = 0;
    ram_947b = 0;
    call_tone_state_b = 0;
    craft_session_active = 0;
    slot_any_armed_flag = 0;
    line_event_flag = 0;
    ncc_call_req_pend = 0;
    line_call_state = 0;
    sess_state = 0;
    cdr_pending_flags_983c = 0;
    uart1_idle_handlers_on_reset();
    stream_guard = 0;
    dla_handoff_flags = 0;
    ram_u8_9804 = 0;
    ui_mode_phase_request = 0;
    line_poll_p41_2c_latch = 0;
    call_dial_restart_flag = 0;
    vfd_last_char_reset();
    dla_handoff_pending_a = 0;
    asci1_b03_tx_count.w = asci1_b03_tx_len.w = 0;   /* chain r-to-l: tx_len first then tx_count (ROM) */
    asci1_b03_tx_abort = 0;
    ram_811c = 0;
    asci1_b03_tx_cur = 0;
    dla_handoff_pending_b.b.lo = 0;
    ncc_rx_state = 0;
    ncc_data_frame_buf.ram_854e = 2;
    ncc_ctl_frame_buf.ram_8447 = 2;
    ncc_ctl_frame_buf.ram_8449 = 5;
    call_hold_pending_flag = 0;
    ram_9432 = 0;
    line_current_loss_tick_count = 0;
    line_current_loss_cnt.w = 0;
    ncc_tx_suppress_flag = 0;
    ram_u8_cab6 = 0;
    if (ncc_dla_state_flags.w & 0x2000)
        ncc_call_req_active_flag = 0;
    line_call_step_counter = 0;
    ncc_cdr_pending_bits &= 0xfc;
    periph_link_mode = 0;
    ui_dial_flags &= ~2;
    ram_u8_bf2a = 0;
    ram_u8_bf29 = 0;
    call_aux_stage_flags = 0;
    call_aux_stage = 0;
    call_aux_stage_ticks = 0;
    call_end_keep_acct_flag = 0;
    call_event_hold_flag = 0;
    swipe_rx_enable_alt = 0;
    call_period_timer_armed = 0;
    wdog_strobe();
    dla_handoff_status = 4;
    memset(&startup_state_flags, 0, 7);
    memset(&pm_9297, 0, 6);
    dla_handoff_pending_flag = 1;
    dial_pack_flag_953f = 0;
    periph_link_reset();
    card_buffers_clear();
    card_slots_init();
    ui_task_phase_counter = 0;
    io_port_store_byte(0x40, port40_out_shadow &= 0xf7);
    dialstr_clear_state();
    cmd_table_reset();
    dla_handoff_block_flag = 0;
    menu_disarm();
}
