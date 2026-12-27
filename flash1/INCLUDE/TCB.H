/* tcb.h -- the one definition of the RAM task control block (was: named-member copy in kernel.h, plus
 * opaque uint8_t b[24] copies in boot_env.h and globals.h; all 24 bytes).  Included by those three. */
#ifndef MM_TCB_H
#define MM_TCB_H
#include <STDINT.H>

/* Task control block (RAM), 24 bytes. Offsets confirmed against the resident ROM code
 * (task_set_flags @0609, task_clear_flags @0688, task_deadline_check @03da):
 *   +0    status  -- four per-group one-shot-TIMER-active bits (grp n => bit 1<<(n-1)) plus the
 *                   TASK_* scheduler state bits. task_set_flags OR-sets the group bit; _clear clears it.
 *   +2..5 signals -- 32-bit signal flags OR'd by task_signal; scheduler readies on (signals & ~hold).
 *                   Byte +4 doubles as the per-group "timer-expired/fired" byte (task_deadline_check
 *                   sets it when a timer matures; task_clear_flags clears it with the +0 status bit).
 *   +0xB..0xE hold -- disable/hold mask applied to signals.
 *   +0xF..0x16 timer -- four 16-bit one-shot timers = os_tick+delay+1, armed by task_set_flags at
 *                   +0xF + 2*(grp-1); matured by task_deadline_check.
 * NB (misattribution corrected 2026-12-03 from the ROM): earlier notes modelled +2..5 as "pending"
 * and +0xB..0xE as "enabled" with task_set_flags/clear writing them -- the resident asm shows those
 * two are the per-task one-shot TIMER set/clear (status +0 bit + the +0xF timer slot). */
typedef struct tcb {
    uint8_t  status;             /* +0x00  per-group timer-active bits | TASK_* state bits        */
    uint8_t  priority;           /* +0x01  task priority                                         */
    uint8_t  signals[4];         /* +0x02  32-bit signal flags (task_signal); byte +0x04 = fired  */
    uint8_t  ctl;                /* +0x06  per-task control byte (task_or_byte6/clear_byte6)      */
    uint8_t  _wait[4];           /* +0x07  (role TBD; preserved)                                 */
    uint8_t  hold[4];            /* +0x0B  disable/hold mask -- ready on (signals & ~hold)         */
    uint16_t timer[4];           /* +0x0F  per-group 16-bit one-shot timers = os_tick+delay+1     */
    uint8_t  task_order;         /* +0x17  asm-only byte (task_table[0] -> bb01: asm spells it _task_table+23)       */
} Tcb;                           /* sizeof == TCB_SIZE (24)                                      */
#endif /* MM_TCB_H */
