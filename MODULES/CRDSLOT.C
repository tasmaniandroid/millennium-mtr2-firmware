/* CRDSLOT.C -- Card slot scan/register/acquire/release/state query and buffer clear.
 * Window 5a, logical 5000-531D; 6 C function(s).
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
#include "Z180.H"




#include "CPUZ180.H"
#include "CRDSLOT.H"

struct card_htab { card_handler_fn rx, err, tx, done, abort; };  /* the slot+0x12 engine table */





#define Q5A_TAB ((struct q5a_se *)&card_slot_table.raw)

struct q5a_cs {
    uint8_t id; uint8_t b1; uint8_t pad2[0x10]; uint16_t eng;    /* +0x12 engine table ptr */
    uint8_t pad14[0x276 - 0x14]; uint16_t cb276;
    uint8_t pad278[0x281 - 0x278]; uint8_t cnt281;
};



/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void card_slot_start_scan_pend(uint8_t arg1, uint8_t arg2);
void card_slot_register(uint8_t idx, uint16_t start_cb, uint16_t end_cb, uint8_t flags);
uint8_t card_slot_acquire(uint8_t idx);
void card_slot_release(uint8_t idx);
uint8_t card_slot_state_query(uint8_t a);
void card_buffers_clear(void);

void card_slot_start_scan_pend(uint8_t arg1, uint8_t arg2)
{
    uint8_t i;
    if (card_slot_sel != arg1) return;
    if (arg2 != 0) return;
    card_slot_sel = SLOT_NONE;
    card_slot_scan_state = 0;
    for (i = 0; i < 5; i++) {
        if ((&card_slot_table.raw)[(uint16_t)i * SLOT_STRIDE] & 0x10) {
            card_slot_sel = i;
            (&card_slot_table.raw)[(uint16_t)i * SLOT_STRIDE] &= 0xef;
            (*(void (**)(void))(&card_slot_table.raw + (uint16_t)card_slot_sel * SLOT_STRIDE + 1))();
            card_slot_scan_state = 1;
            return;
        }
    }
    for (i = 0; i < 5; i++) {
        if (((&card_slot_table.raw)[(uint16_t)i * SLOT_STRIDE] & 1) &&
            ((&card_slot_table.raw)[(uint16_t)i * SLOT_STRIDE] & 2)) {
            card_slot_sel = i;
            card_slot_scan_state = 1;
            (*(void (**)(void))(&card_slot_table.raw + (uint16_t)i * SLOT_STRIDE + 1))();
            return;
        }
    }
}

void card_slot_register(uint8_t idx, uint16_t start_cb, uint16_t end_cb, uint8_t flags)
{
    if (idx == SLOT_NONE) {
        card_slot_sel = SLOT_NONE;
        card_slot_scan_state = 0;
        return;
    }
    if (idx >= 5) return;
    flags |= 0x80;
    *(uint8_t  *)((uint8_t *)&card_slot_table.raw + (uint16_t)idx * SLOT_STRIDE)     = flags;
    *(uint16_t *)((uint8_t *)&card_slot_table.raw + (uint16_t)idx * SLOT_STRIDE + 1) = start_cb;
    *(uint16_t *)((uint8_t *)&card_slot_table.raw + (uint16_t)idx * SLOT_STRIDE + 3) = end_cb;
}

uint8_t card_slot_acquire(uint8_t idx)
{
    if (card_slot_sel == idx)
        return 1;
    if (card_slot_sel == 0x0b) {
        if (idx < 5 && (Q5A_TAB[idx].f & 0x80)) {
            card_slot_sel = idx;
            card_slot_scan_state = 1;
            (*(void (*)(void))Q5A_TAB[idx].a)();
            return 0;
        }
        return 5;
    }
    if (!(Q5A_TAB[idx].f & 0x80))
        return 5;
    if (Q5A_TAB[idx].f & 0x04) {
        if (!(Q5A_TAB[idx].f & 0x10)) {
            Q5A_TAB[idx].f |= 0x10;
            if (Q5A_TAB[card_slot_sel].f & 0x02) {
                if (card_slot_scan_state != 4) {
                    card_slot_scan_state = 4;
                    (*(void (*)(void))Q5A_TAB[card_slot_sel].b)();
                }
            }
            return 3;
        }
    }
    return 2;
}

void card_slot_release(uint8_t idx)
{
    if (idx < 5)
        (&card_slot_table.raw)[(uint16_t)idx * 5] &= 0xef;
    if (idx == 0x0a || card_slot_sel == idx)
        (*(void (**)(void))(&card_slot_table.raw + (uint16_t)card_slot_sel * 5 + 3))();
}

uint8_t card_slot_state_query(uint8_t a)
{
    if (a == card_slot_sel) return card_slot_scan_state;
    return 2;
}

void card_buffers_clear(void)
{
    uint8_t i;
    /* only ONE local (i); the ROM recomputes 0x8f4d fresh each pass, no stored pointer.
     * (uint16_t) widen on the index forces __uimlt (0xf22), not the MLT instruction. */
    for (i = 0; i < 5; i++)
        *(uint8_t *)((uint8_t *)&card_slot_table.raw + (uint16_t)i * SLOT_STRIDE) = 0;
    card_slot_register(SLOT_NONE, 0, 0, 0);
}
