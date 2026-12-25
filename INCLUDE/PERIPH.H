/* PERIPH.H -- coin validator / peripheral serial link */
#ifndef PERIPH_H
#define PERIPH_H

#include "TYPES.H"

#define PERIPH_MSG_SLOTS 2

/* ---- alt-dial / digit-collect state (call_alt_dial) ---- */

/* ---- runtime / other-bank helpers ---- */

/* message bus externals (bank_3f) */

/* alt-dial externals (not in this worklist; same-bank asm helpers and other banks) */

struct byte_pair { uint8_t lo, hi; };



#endif
