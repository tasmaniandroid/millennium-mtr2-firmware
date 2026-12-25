/* HWBTSTAT.C -- Boot state-variable init (b06_boot_state_init, formerly gap 0x7a53).
 * Window 06, logical 7A53-7C21; 1 C function(s).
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
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "UI.H"
#include "Z180.H"
#include "DIASTR.H"
#include "CMDTAB.H"
#include "HWBRDINI.H"
#include "HWBRDRET.H"
#include "MDMDEF.H"
#include "PERLINK.H"
#include "CNUINIT.H"
#include "CRDATR.H"
#include "CRDSLOT.H"
#include "SVMUI.H"
#include "CRFMENU.H"
#include "KTIME.H"
#include "MDMREG.H"
#include "VFDDRV.H"






#include <STRING.H>

struct ptab;








struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };




/* ---- functions this module calls ---- */

extern void io_port_store_byte(int, int);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void boot_state_init(void);

void boot_state_init(void)
{
    uint8_t *src; /* ix-2 */

    ret_stub_b06_7c4f();
    ret_stub_b06_7c50();
    board_io_latches_init();
    modem_probe_variant();
    modem_pulse_reg1();
    coin_uart_state_init();
    state_vars_init();
    modem_regs_init_defaults();
    wdog_strobe();
    memset((void *)0xbaea, 0, 0x510);
    *(uint16_t *)0xb9fd = 0xbaea;
    for (src = rom_u8_29ac; *(uint16_t *)0xb9fd < 0xbffa; src += 8) {
        memcpy((void *)*(uint16_t *)0xb9fd, src, 6);
        *(uint16_t *)0xb9fd += 0x18;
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
    ui_mode_phase_request = 0;
    line_poll_p41_2c_latch = 0;
    call_dial_restart_flag = 0;
    vfd_last_char_reset();
    dla_handoff_pending_a = 0;
    asci1_b03_tx_count.w = asci1_b03_tx_len.w = 0;   /* chain r-to-l: 8439 first then 8650 (ROM) */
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
    call_state_m_9431_clear = 0;
    line_current_loss_tick_count = 0;
    line_current_loss_cnt.w = 0;
    ncc_tx_suppress_flag = 0;
    if (ncc_dla_state_flags.w & 0x2000)
        ncc_call_req_active_flag = 0;
    line_call_step_counter = 0;
    ncc_cdr_pending_bits &= 0xfc;
    periph_link_mode = 0;
    ui_dial_flags &= ~2;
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
    all_clear_pending_clear();
    cmd_table_reset();
    dla_handoff_block_flag = 0;
    menu_disarm();
}
