/* HWBRDINI.C -- Board init: IO latches, card power lines off.
 * 7 C function(s).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
CNTLA0	.equ	000h
CNTLB0	.equ	002h
#endasm

#include "TYPES.H"

/* far-call stub order: declared before the other headers (SC180 emits externs in reverse order of first declaration; this reproduces the ROM table -- do not reorder) */
void coin_uart_init_16550(void);
extern void aux_dev_latch43_reset(void);

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "COINUART.H"
#include "APDUFN.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "Z180.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXIO.H"
#include "HWBRDINI.H"
#include "MDMREG.H"

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void modem_regs_init_defaults(void);
void ret_stub_b06_7c4f(void);
void ret_stub_b06_7c50(void);
void card_power_lines_off(void);
void board_io_latches_init(void);
void state_vars_init(void);
void coin_uart_state_init(void);

void modem_regs_init_defaults(void)
{
    b03_gap_64af(0, 0x19);
    b03_gap_64af(1, 0x08);
    b03_gap_64af(3, 0x80);
}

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

void coin_uart_state_init(void)
{
#define CB(a) ((uint8_t *)&coin_uart_soft_state)[(a) - 0x8fd0]
    /* each group's first pair is CHAINED (shares one xor a; R7 right-to-left -> higher addr stores
     * first), then a separate zero store (own xor a), then the non-zero seed. */
    CB(0x8fef) = CB(0x8ff0) = 0; CB(0x8ff1) = 0; CB(0x8ff2) = 0x08;
    CB(0x8ffb) = CB(0x8ffc) = 0; CB(0x8ffd) = 0; CB(0x8ffe) = 0x28;
    CB(0x8fdb) = CB(0x8fdc) = 0; CB(0x8fdd) = 0; CB(0x8fde) = 0x10;
    CB(0x8fd1) = 0; CB(0x8fd0) = 0;
#undef CB
    outp(CNTLA0, 0x64);
    outp(CNTLB0, 0x0d);
    coin_uart_init_16550();
    coin_task_flag &= 0xf0;
    coin_link_ack_flag = 0;
}
