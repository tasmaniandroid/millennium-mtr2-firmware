/* FLASH1 image B ("Download Appl 0.95"): RAM cells and outside routines used by dlb_erase.c / dl_session.c
 * beyond those of dl_session.h. */
#ifndef DLB_CELLS_H
#define DLB_CELLS_H

#include "DLSESSIO.H"               /* the session module's record layout and cells */

extern uint8_t  dl_c0_shadow;           /* e01b  port C0 (reset-window flash sector select) shadow (dlb_kern.asm) */

extern void dl_progress_seal(dl_progress_t *p);  /* 5313 */
extern void dl_state_idle(void);  /* 5378 */
extern void dl_st_wait_b(void);  /* 5734 */
#endif
