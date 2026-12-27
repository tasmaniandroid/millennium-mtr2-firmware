/* kernel.h -- Millennium MTR cooperative RTOS kernel (homegrown; 
 *
 * Structure offsets are from static RE of NKA1X02 (MTR2 2.11); entries marked TODO are not yet
 * identified. This header is the design reference and is consumed by the reconstructed source tree.
 */
#ifndef MM_KERNEL_H
#define MM_KERNEL_H

#include <STDINT.H>

#include "TASKIDS.H"
#define N_TASKS        TASK_COUNT /* every task-id op bounds-checks < N_TASKS and panics */
#define TCB_SIZE       24        /* 0x18 -- RAM task-control-block stride (task_table @ 0xBA5A)   */
#define TASK_NEST_MAX  4         /* context nesting depth cap; overflow => panic PANIC_NESTING    */

/* Panic/reset codes (passed to the fatal handler). */
#define PANIC_NESTING  0x182c    /* context nesting depth exceeded TASK_NEST_MAX                 */
#define PANIC_TASKID   0x182d    /* task id out of range in a kernel call                        */

/* TCB state-byte (Tcb.state) bits (observed in scheduler_dispatch). */
#define TASK_RUN_NOW   0x40      /* "switch to this task now"                                    */
#define TASK_BLOCKED   0x80      /* task is blocked / not runnable                               */
/* bits 0x0f, 0x10 also used -- semantics TODO */

#include "TCB.H"   /* Task control block (RAM), 24 bytes: struct Tcb */

/* ROM task descriptor (8 bytes each; array @ 0x29AC). Pairs with the RAM Tcb by task index. */
typedef struct TaskDesc {
    uint16_t init;               /* +0x00  initial parameter / flags word (role TODO)            */
    uint16_t flags;              /* +0x02  (mostly 0; one task uses 0x0100)                      */
    uint16_t _rsvd;              /* +0x04  (mostly 0; one task uses 0x0080)                      */
    void   (*entry)(void);       /* +0x06  task entry point (resident, clusters near 0x48xx)     */
} TaskDesc;

#include "GLOBALSR.H"   /* RAM cells: one name per address */

/* Kernel API (resident). Addresses are NKA1X02's. */
void scheduler_dispatch(void);                 /* 0x01AA -- scan task_table, context-switch       */
void task_set_flags(Tcb *t, uint8_t grp, uint16_t delay, uint8_t flags); /* 0x0609 set bits+deadline */
void task_set_flags_cur(uint8_t grp, uint16_t delay, uint8_t flags);     /* 0x0629 same, cur_tcb     */
void task_clear_flags(Tcb *t, uint8_t grp, uint8_t flags);               /* 0x0688 clear bits        */
void task_signal(Tcb *t, uint8_t grp, uint8_t bits);                     /* 0x0723 set bits, no t/o  */
/* NB: the (delay,flags) arg order and the pending/deadline TCB offsets are per the kernel notes;
 * the SC180 build passes these in registers, so kernel/event.c renders that ABI as struct accesses. */
/* TODO: task-create/start (seeds a Tcb from a TaskDesc), the context save/restore primitives
 * (ram:032a / 0x049c / 0x04b6), and the fatal/reset handler (ram:0081). */

#endif /* MM_KERNEL_H */
