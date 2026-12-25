/* UITASK.H -- prototypes of the functions UITASK.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UITASK_H
#define UITASK_H

#include "TYPES.H"
#include "UI.H"

void ret_stub_b12_6a09(void);
void ui_task_1a_or_byte6_20(void);
void ui_task_19_1e_reset(void);
void ui_tasks_19_1e_or_byte6_40(void);
void ui_task_1a_reset(void);
void ui_task_19_block_clear_byte6(void);
void ui_task_1e_signal_or_byte6(void);
void ui_task_1e_block_clear_byte6(void);
void ui_tasks_19_1e_start_blkd(void);
void ui_task_block_19_1e_clear(void);
void ui_task_1a_start_or_b6_20(void);
void ui_task_block_1a_clear(void);
void ui_cancel_timer_1a(void);

#endif
