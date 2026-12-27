/* prompt.h -- the one definition of the language prompt table (lead byte + 400 x 20-char records, 0x1f41 bytes).
 * Was: struct prompt_tbl_b63 / _b66 / _b69 / _b6c, four identical per-language-bank copies. */
#ifndef MM_PROMPT_H
#define MM_PROMPT_H
struct prompt_tbl { unsigned char lead; char rec[400][20]; };
#endif /* MM_PROMPT_H */
