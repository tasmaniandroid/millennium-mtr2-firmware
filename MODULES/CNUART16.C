/* CNUART16.C -- Coin-validator 16550 UART init (coin_uart_init_16550).
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CPUZ180.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CRT0.H"

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void coin_uart_init_16550(void);

void coin_uart_init_16550(void)
{
    outp(0xe3, 0x80);
    outp(0xe0, 0x80);
    outp(0xe1, 0x02);
    outp(0xe3, 0x00);
    outp(0xe3, 0x03);
    outp(0xe4, 0x00);
    (void)inp(0xe0);
    (void)inp(0xe5);
    outp(0xe1, 0x01);
    itc_enable_int1();
}
