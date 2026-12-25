/* EVTLOG.C -- Event log post, BCD timestamp encode and event ring zero fill.
 * Window 3c, logical 7131-7429; 4 C function(s).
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
#include "PERIPH.H"
#include "CDR.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"





#include "CPUZ180.H"
#include "CDRSUM.H"
#include "EVTLOG.H"
#include "KTIME.H"
#include "TBLCOPY.H"













#undef SUB






























/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t bcd_encode_byte(uint8_t v);
void event_ring_zero_fill(void);
void event_timestamp_encode_bcd(uint8_t *out);
uint8_t *event_log_post(uint8_t code, uint8_t subcode, uint16_t payload_len, const void *payload);

/* frm_init @ 3c:7131-7151: typed data at its ROM position (bank CODE) */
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

uint8_t *event_log_post(uint8_t code, uint8_t subcode, uint16_t payload_len, const void *payload) /* non-void: ROM leaves HL (tail-return sites); matches bank_3c_env.h; _void_7301 alias covers discard sites */
{
    uint8_t  rec[0x20];
    uint8_t *pr;
    uint8_t  i;
    uint8_t  n;
    uint8_t *w;
    const uint8_t *p;
    /* (block extern event_timestamp_encode_bcd dropped: defined in this module) */
    extern void dma_block_copy_farmem();

    rec[0] = 1;            /* record tag                     */
    rec[1] = code;
    rec[2] = subcode;
    event_timestamp_encode_bcd(rec + 3);
    if (payload_len > 0x13) {
        rec[0xb] = 1;
        rec[0xc] = 0x13;
    } else {
        rec[0xb] = 0;
        rec[0xc] = (uint8_t)payload_len;
    }
    i = 1;
    n = rec[0xc];
    w = rec + 0xd;
    p = payload;
    while (i <= n) { *w++ = *p++; i++; }          /* copy payload   */
    while (i <= 0x13) { *w++ = 0xff; i++; }       /* pad with 0xff  */

    pr = rec;
    dma_block_copy_farmem((uint32_t)(uint16_t)(((uint16_t)event_ring_next_slot << 5) + 0x8000) + event_ring_phys_base_01c5,
                (uint32_t)(uint16_t)pr + phys_ram_base, 0x20L);
    if (event_ring_next_slot < 99)
        event_ring_next_slot++;
    else
        event_ring_next_slot = 0;
}
