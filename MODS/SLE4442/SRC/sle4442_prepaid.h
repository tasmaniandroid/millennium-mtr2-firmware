/* sle4442_prepaid.h — prepaid-card adapter API (see sle4442_prepaid.c + STORED_VALUE.md). */
#ifndef MOD_SLE4442_PREPAID_H
#define MOD_SLE4442_PREPAID_H

#include <stdint.h>

/* Fixed-SRAM flag marking an authorised SLE4442 as the active card, readable by the (bank_6f) value/
 * debit trampoline stubs. Free scratch above the stack / selftest result block. */
#define SLE_PRESENT_ADDR 0xE008

uint8_t sle4442_prepaid_recognize(const uint8_t psc3[3]); /* reset + PSC verify -> set active flag   */
int32_t sle4442_prepaid_value(void);                      /* units available (value trampoline)       */
uint8_t sle4442_prepaid_debit(uint16_t units);            /* take units off (debit trampoline)        */
uint8_t sle4442_prepaid_credit(uint16_t units);           /* add units (coin top-off / reload)        */

#endif /* MOD_SLE4442_PREPAID_H */
