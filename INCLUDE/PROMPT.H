/* PROMPT.H -- voice prompt tables */
#ifndef PROMPT_H
#define PROMPT_H

#include "TYPES.H"

/* prompt.h -- the one definition of the language prompt table (lead byte + 400 x 20-char records, 0x1f41 bytes).
 * Was: struct prompt_tbl_b63 / _b66 / _b69 / _b6c, four identical per-language-bank copies. */
struct prompt_tbl { unsigned char lead; char rec[400][20]; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const struct prompt_tbl prompt_b6c_tbl;
extern const struct prompt_tbl prompt_en_tbl;
extern const struct prompt_tbl prompt_es_tbl;
extern const struct prompt_tbl prompt_fr_tbl;



#endif
