/* CRDATR.C -- Card protocol T0/T1 test, ATR historical bytes, rate table, power probe, event mask.
 * Window 5d, logical 6C1A-73F3; 16 C function(s), 1 assembly routine(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct card_slot;
extern uint8_t card_slot_ready(struct card_slot *slot);
extern void card_line_release();
extern void card_power_prepare();
extern void card_slot_report(uint8_t kind, void *data, uint8_t val);
uint8_t card_call_op_cb_27c_c(struct card_slot *s, uint16_t other);
uint8_t card_call_op_cb_27c_b(struct card_slot *s, uint16_t other);
extern void card_call_op_cb_27c_b_b6c();
extern uint8_t card_call_op_cb_27c_d();

#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDTYPS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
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
#include "GLOBALS.H"
#include "CRAFT.H"
#include "Z180.H"
#include "CRDATR.H"
#include "CRDCALL.H"
#include "CRDCMD.H"
#include "CRDOP5D.H"
#include "CRDOP6F.H"
#include "CRDREPLY.H"
#include "CRFSCARD.H"
#include "KIPC.H"
#include "SLE4406.H"











#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)




/* ---- functions this module calls ---- */

extern uint16_t  memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t card_protocol_is_t0_or_t1(uint8_t t);
uint8_t asci0_baud_rate_valid(uint16_t v);
void card_atr_historical_bytes_copy(uint8_t *dst, uint8_t *len_out);
void card_set_rate_table_ptr(struct card_slot *s, uint8_t idx);
uint8_t card_power_probe_clear_c2_bit3(void);
uint8_t card_event_mask_handler_start(struct card_slot *s, uint16_t mask);
uint8_t card_call_op_cb_27c_a(struct card_slot *s, uint16_t other);
uint8_t card_slot_activate_a0_13_a(struct card_slot *s, uint16_t mask);
uint8_t card_slot_activate_a0_13_b(struct card_slot *s, uint16_t mask);
uint16_t card_reset_state_signal_25(uint16_t unused);
uint16_t card_power_probe_clear_c2(void);
uint16_t card_op_return_zero(uint16_t arg);
uint8_t card_event_post(struct card_slot *s, uint16_t ev);
void card_task_signal_0x23(void);
void card_op_status_post_event_8(void);
void card_slots_init(void);

uint8_t card_protocol_is_t0_or_t1(uint8_t t)
{
    switch (t) {
    case 0: return 1;
    case 1: return 1;
    }
    return 0;
}

/* asci0_baud_rate_valid: a asci0 routine between card routines -- the ROM places it here (link order kept) */

uint8_t asci0_baud_rate_valid(uint16_t v)
{
    switch (v) {
    case 0x12c: case 0x258: case 0x4b0: case 0x960:
    case 0x12c0: case 0x2580: case 0x4b00: case 0x9600:
        return 1;
    }
    return 0;
}

void card_atr_historical_bytes_copy(uint8_t *dst, uint8_t *len_out)
{
    *len_out = card_cur_slot.p->atr[1] & 0x0f;
    memcpy(dst, &card_cur_slot.p->atr[0x42], *len_out);
}

void card_set_rate_table_ptr(struct card_slot *s, uint8_t idx)
{
    s->handler = (uint16_t)(0x321c + 2u * idx);   /* 0x321c = &card_handler_table; no (void) ref (emits a spurious ld hl) */
}

/* slot_activate (5d:6cf9) -- hand assembly, ASM\CRDATR.ASI */
#asm
	.cseg
	.include	"ASM\CRDATR.ASI"
#endasm

uint8_t card_power_probe_clear_c2_bit3(void)
{
    uint8_t b;
    card_line_release();
    card_power_prepare();
    card_line_reset();
    b = ReadSle4406Byte();
    if (b != 0x00 && b != 0xff) return 1;
    card_c2_clear_bit3();
    return 0;
}

uint8_t card_event_mask_handler_start(struct card_slot *s, uint16_t mask)
{
    struct card_slot *p = s;                      /* ROM spills s to ix-2 */
    if (mask & 2) {
        if (!slot_activate(p)) goto ret0;         /* shares the trailing return 0 (ROM jr z 7187) */
        card_slot_report(1, p->atr + 0x42, p->atr[1] & 0x0f);
        return 0;                                  /* separate xor a (7144) */
    }
    if (mask & 0x34) {
        if (card_power_probe_clear_c2_bit3())
            card_slot_report(2, 0, 0);
        else
            card_slot_report(0, 0, 0);
        return 1;
    }
ret0:
    return 0;
}

uint8_t card_call_op_cb_27c_a(struct card_slot *s, uint16_t other)
{
    struct card_slot *p = s;      /* ROM spills s to a local (ix-2) -> __fent 2-byte frame */
    if (p->op_cb.w != 0)
        ((void (*)(struct card_slot *, uint16_t))(uintptr_t)p->op_cb.w)(s, other);
    else
        return 1;
}

uint8_t card_slot_activate_a0_13_a(struct card_slot *s, uint16_t mask)
{
    uint16_t code = 0xa014;
    uint8_t fail = 1;
    if (mask & 2) {
        if (slot_activate(s)) {
            if (card_slot_ready(s)) {
                code = 0xa013;
                fail = 0;
            }
        }
    }
    craft_smartcard_result_sig(code);
    card_set_rate_table_ptr(card_cur_slot.p, 0);
    *(uint16_t *)((uint8_t *)card_cur_slot.p + 0x27c) = 0;
    return fail;
}

uint8_t card_slot_activate_a0_13_b(struct card_slot *s, uint16_t mask)
{
    uint16_t code = 0xa014;
    uint8_t fail = 1;
    if (mask & 2) {
        if (slot_activate(s)) {
            if (card_slot_ready(s)) {
                code = 0xa013;
                fail = 0;
            }
        }
    }
    craft_smartcard_result_sig(code);
    card_set_rate_table_ptr(&card_op_status_slot.f, 4);
    card_op_status_slot.f.op_cb.fn = card_event_mask_handler_start;
    return fail;
}

uint16_t card_reset_state_signal_25(uint16_t unused)
{
    task_signal(0x25, 0x100);
    card_set_rate_table_ptr(card_cur_slot.p, 5);
    card_cur_slot.p->op_cb.w = 0;
    return 0xa100;
}

uint16_t card_power_probe_clear_c2(void)
{
    card_c2_clear_bit3();
    if (card_power_probe_clear_c2_bit3()) { card_c2_clear_bit3(); return 0xa013; }
    return 0xa014;
}

uint16_t card_op_return_zero(uint16_t arg) { return 0; }

uint8_t card_event_post(struct card_slot *s, uint16_t ev)
{
    uint8_t r = 0;
    if (s->handler != 0)
        r = ((uint8_t (*)(struct card_slot *, uint16_t))*(uint16_t *)s->handler)(s, ev);
    if (ev & 8) {
        card_set_rate_table_ptr(s, 4);
        s->op_cb.w = (uint16_t)card_event_mask_handler_start;
    }
    return r;
}

void card_task_signal_0x23(void) { task_signal(0x23, 0x100); }

void card_op_status_post_event_8(void)
{
    card_slot_fin_reset_state(&card_op_status_slot.f);            /* card_slot_fin_reset_state, 1-arg view */
    card_event_post(&card_op_status_slot.f, 8);
}

void card_slots_init(void)
{
    card_slot2_init();                                   /* stub 359e -> bank_5a:5fc1 */
    card_cur_slot.p = &card_slot_a;              /* 8a45 := 8a47 */
    card_set_rate_table_ptr(&card_op_status_slot.f, 4);
    card_op_status_slot.f.op_cb.fn = card_event_mask_handler_start;              /* 8f45 := 70e9 */
    card_set_rate_table_ptr(&card_slot_a, 0);
    card_slot_a.op_cb.w = 0;
}

/* ---- CONST-pool tables owned by this module (CONSTPL plan B, step4_link.md): segment CONST, pool order =
 * link order of the owners' CONST contributions */
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)
#ifndef W16
#define W16(v) ((v) & 0xff), (((v) >> 8) & 0xff)
#endif
#ifndef W32
#define W32(v) ((v) & 0xff), (((v) >> 8) & 0xff), (((v) >> 16) & 0xff), (((v) >> 24) & 0xff)
#endif
/* 321c-3229 (14 B) u16[7] ptrs: 3490 348a 3484 347e 718d 71dd 7257 */
/* card_rate_tab_321c: 4 veneer words made symbolic (packed struct, byte-exact layout) */
struct cp_card_rate_tab_321c {
    void (*p0)();
    void (*p1)();
    void (*p2)();
    void (*p3)();
    unsigned char b4[6];
};
#pragma SEG(DATA,CONST)
const struct cp_card_rate_tab_321c card_rate_tab_321c = {
    (void (*)())card_call_op_cb_27c_c,
    (void (*)())card_call_op_cb_27c_b,
    (void (*)())card_call_op_cb_27c_b_b6c,
    (void (*)())card_call_op_cb_27c_d,
    {0x8d, 0x71, 0xdd, 0x71, 0x57, 0x72}
};
#pragma SEG(DATA,DATA)

/* 322a-3239 (16 B) 16 B, unreferenced */
const char blob_322a[16] = {
    0xa0, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00   /* 322a ................ */
};

