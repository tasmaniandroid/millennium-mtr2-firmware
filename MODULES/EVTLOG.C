/* EVTLOG.C -- Event log post, BCD timestamp encode and event ring zero fill.
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CALL.H"
#include "CDR.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t bcd_encode_byte(uint8_t v);
void event_ring_zero_fill(void);
void event_timestamp_encode_bcd(uint8_t *out);

#include "CDRSUM.H"
#include "EVTLOG.H"
#include "KTIME.H"
#include "TBLCOPY.H"

/* frm_init @ 3c:7af8-7b18: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t frm_init[0x20] = {0};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

uint8_t bcd_encode_byte(uint8_t v)
{
    uint8_t t;

    if (v > 99)
        return 0xff;
    t = v / 10;
    v = v % 10;
    t = (t << 4) | v;
    return t;
}

void event_ring_zero_fill(void)
{
    uint8_t  buf[0x20];
    uint8_t *p;
    uint8_t  i;

#asm
	ld	hl,_frm_init
	ex	de,hl
	ld	hl,3h
	add	hl,sp
	ex	de,hl
	push	hl
	ld	bc,20h
	ldir
	pop	hl
#endasm
    p = buf;
    for (i = 0; i <= 99; i++)
        dma_block_copy_farmem(event_ring_phys_base_01c5 + (uint32_t)(uint16_t)(((uint16_t)i << 5) + 0x8000u),
                    phys_ram_base + (uint32_t)(uint16_t)p, 0x20);
    event_ring_next_slot = 0;
}

void event_timestamp_encode_bcd(uint8_t *out)
{
    struct rtc6 { uint8_t b[6]; } t;
    uint16_t    tick;
    uint8_t    *p;

    t = *(struct rtc6 *)(void *)rtc_date_time_bytes.raw;
    out[0] = bcd_encode_byte(t.b[0]);
    out[1] = bcd_encode_byte(t.b[1]);
    out[2] = bcd_encode_byte(t.b[2]);
    out[3] = bcd_encode_byte(t.b[3]);
    out[4] = bcd_encode_byte(t.b[4]);
    out[5] = bcd_encode_byte(t.b[5]);
    tick = tick_get();
    p = (uint8_t *)&tick;
    out[7] = *p++;
    out[6] = *p;
}
