/* bufpool.h -- 4-byte buffer-chain handle (descriptor-pool handle {id,tag,gen} read as two words).
 * One definition (was: identical copies in globals.h, drivers/pchan_env.h, banks/bank_42_env.h and the layout-identical
 * stand-ins b48_bufh_t / b4e_bufh_t / timers_bufh_t).  lo = id | (tag << 8), hi = generation; passed BY VALUE (two
 * words) to the bank_42 queue/read/write calls, BY POINTER to release.  An all-zero handle means "none". */
#ifndef MM_BUFPOOL_H
#define MM_BUFPOOL_H
#include <STDINT.H>
typedef struct bufh { uint16_t lo, hi; } bufh_t;
#endif /* MM_BUFPOOL_H */
