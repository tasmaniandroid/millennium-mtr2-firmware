/* SLEHOOK.H -- prototypes of MODULES\SLEHOOK.C, the points where the SLE4442 mod joins the card session
   (mods-2.11 feature, built only with MODS=SLE4442).  Each hook answers for an SLE4442 when one is in the
   slot and falls through to the original routine otherwise, so prepaid cards keep working unchanged. */
#ifndef SLEHOOK_H
#define SLEHOOK_H

#include "TYPES.H"

extern uint8_t sle_card_active;     /* 95c4: 1 = an SLE4442 answered the last read-region probe           */
extern uint8_t sle_card_atr[4];     /* 95c5: its answer-to-reset                                           */

/* read-region hook (CRDBITS.C card_read_verify_region, CARDIO.C card_read_verify): probes the slot; when an
   SLE4442 answers, fills buf with main[addr..addr+count) and returns 1; else returns 0 and the native
   SLE4406 read runs as before */
uint8_t sle_card_read_region(uint16_t addr, uint8_t count, uint8_t *buf);

/* value and debit hooks (APDTPL.C, in place of card_value_decode_times / card_sec_verify_cmp_large) */
int32_t sle_card_value(const uint8_t *ctx);
void sle_card_debit(const uint8_t *ctx, long units);

#endif
