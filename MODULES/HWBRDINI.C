/* HWBRDINI.C -- Board init: IO latches, card power lines off.
 * 5 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXDEV.H"
#include "HWBRDINI.H"

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void ret_stub_b06_7c4f(void);
void ret_stub_b06_7c50(void);
void card_power_lines_off(void);
void board_io_latches_init(void);
void state_vars_init(void);

void ret_stub_b06_7c4f(void) { }

void ret_stub_b06_7c50(void) { }

void card_power_lines_off(void)
{
    /* fold the mask into the OUT (reuse the masked value in A; no reload) -- see port40_clear_bits_0_2 */
    outp(0x43, ctrl43_out_shadow &= 0xf7);
    outp(0x63, port63_out_shadow &= 0xf9);
}

void board_io_latches_init(void)
{
    /* outp(port, shadow = val): the shadow store leaves val in A and outp reuses it (no reload) */
    outp(0x41, port41_out_shadow = 0xbf);
    aux_dev_latch43_reset();
    outp(0x63, port63_out_shadow = 0x06);
    outp(0x42, eeprom_ctrl_shadow = 0xbf);     /* b9f7 */
    outp(0x43, ctrl43_out_shadow = 0x08);
    card_slot_select_index = 0;
    card_power_lines_off();
    outp(0xc2, card_power_status_flags = 0);
    outp(0xc3, card_c3_shadow = 0);
    outp(0xc0, port_c0_shadow = 0x07);
}

void state_vars_init(void)
{
    call_input_ringbuf[0] = call_input_ringbuf[1] = 0;
    call_input_ringbuf[2] = 0;
    periph_txq_count = 0x20;
    call_input_pending_cnt = 0;
    ram_u8_92c2 = ram_u8_92c3 = 0;
    periph_txq_used_count = 0;
    periph_txq_capacity = 0xa0;
    periph_txq_empty_flag = 0;
    ram_u8_9370 = 0;
    ram_u8_936f = 0;
    ram_u8_9366 = 8;
    ram_u8_936c = 0;
    ram_u8_936d = 0;
    periph_main_cmd_flags = 0;
}
