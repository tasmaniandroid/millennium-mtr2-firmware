/* PERMAIN.C -- Peripheral main task handler.
 * Window 24, logical 7864-7DDA; 1 C function(s).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "BUFRING.H"
#include "CNUINIT.H"
#include "EVTFLAG.H"
#include "KTIME.H"
#include "NCCSESS.H"
#include "PERMAIN.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"
/* prototypes from KIPC.H, SIOCSIO.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void csio_abort_reset(void);
extern void sig929d_set_bits(uint8_t a, uint8_t b);   /* hand asm, ASM/SIOCSIO.ASI */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */







#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))




/* ---- functions this module calls ---- */
extern void sig929d_clear_bits(uint8_t task, uint16_t v);
extern void task_clear_evt_bits(uint8_t task, uint16_t bits);
extern void task_or_flags4_locked(uint8_t task, uint16_t bits);

/* ---- functions defined in this module ---- */
int periph_main_task_handler(uint16_t cmd);

int periph_main_task_handler(uint16_t cmd)
{
    uint8_t st;

    if ((event_grp0.b.line_call_status_flags & 0x80) != 0) {
        if ((periph_main_cmd_flags & 4) != 0) {
            error_report(0x4043);
            periph_rxq_drain();
        }
        if ((periph_main_cmd_flags & 8) != 0) {
            error_report(0x4044);
            periph_rxq_drain();
        }
        if ((periph_main_cmd_flags & 0x10) != 0) {
            error_report(0x4044);
        }
        if ((periph_main_cmd_flags & 0xdd) != 0) {
            if ((periph_main_cmd_flags & 0x80) != 0) {
                irq_disable();
                state_vars_init();
                csio_abort_reset();
                crit_exit_keep_ix();
            }
            task_set_flags(0xb, 3, 5);
            irq_disable();
            periph_main_cmd_flags = periph_main_cmd_flags & 0x62;
            periph_main_cmd_flags = periph_main_cmd_flags | 0x40;
            crit_exit_keep_ix();
        }
    }
    if ((event_grp0.b.ctl_events & 4) != 0) {
        if ((periph_main_cmd_flags & 0x40) != 0)
            sig929d_clear_bits(0xb, 0x40);
    }
    if ((event_grp23.w & 0x300) != 0) {
        irq_disable();
        state_vars_init();
        csio_abort_reset();
        crit_exit_keep_ix();
        if ((event_grp23.w & 0x100) != 0) {
            periph_main_phase = 1;
            periph_cmd_flag_9292 = 0;
            periph_cmd_timeout_count = 0;
            periph_cmd_retry_count = 0;
            periph_main_event_flags = 0;
            task_or_flags4_locked(0xb, 0x400);
        } else {
            periph_main_phase = 2;
        }
        irq_disable();
        periph_main_cmd_flags = periph_main_cmd_flags | 2;
        io_port_store_byte(0x40, port40_out_shadow &= 0xdf);
        crit_exit_keep_ix();
        task_set_flags(0xb, 1, 0xf);
        periph_sm_retry_cnt = 0;
        periph_sm_state = 1;
        task_or_flags4_locked(0xb, 0x2200);
    }
    if ((event_grp23.w & 0x400) != 0) {
        if ((periph_main_event_flags & 4) != 0) {
            periph_main_phase = 4;
            task_clear_evt_bits(0xb, 0x200);
        } else {
            periph_main_phase = 3;
            periph_sm_state = 0;
            if ((periph_main_event_flags & 1) != 0) {
                if ((periph_main_event_flags & 8) != 0) {
                    timer_slot_start(0xb, 0x200, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, (uint32_t *)(uintptr_t)5, 0, 0);
                    periph_main_event_flags = 0x10;
                    task_clear_evt_bits(0xb, 0x200);
                } else {
                    task_clear_evt_bits(0xb, 0x2200);
                    periph_txq_put_char(0x30);
                }
            } else {
                task_clear_evt_bits(0xb, 0x2200);
            }
        }
    }
    if (periph_main_phase == 1) {
        if ((st = periph_state_machine()) == 3) {
            task_signal_grp(3, 1);
            task_signal(0xb, 0x200);
            task_clear_evt_bits(0xb, 0x400);
            periph_main_phase = 4;
            periph_cmd_flag_9292 = 4;
        } else if (st == 4) {
            task_signal_grp(3, 1);
            task_clear_evt_bits(0xb, 0x400);
            periph_main_phase = 4;
        }
    }
    if (periph_main_phase == 2) {
        if ((st = periph_state_machine()) != 1) {
            task_clear_evt_bits(0xb, 0x200);
            if (st == 3 && periph_cmd_flag_9292 != 0) {
                periph_cmd_flag_9292 = periph_cmd_flag_9292 - 1;
                task_signal(0xb, 0x200);
            } else if (st == 4) {
                if ((periph_main_event_flags & 8) != 0) {
                    timer_slot_start(0xb, 0x200, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, (uint32_t *)(uintptr_t)5, 0, 0);
                    periph_main_event_flags = 0;
                }
            } else {
                task_clear_evt_bits(0xb, 0x2000);
                periph_main_phase = 3;
            }
        }
    }
    if ((event_grp23.w & 0x2000) != 0) {
        periph_txq_put_char(0x38);
        periph_txq_put_char(0x3b);
        task_set_flags(0xb, 4, 0x12c);
        if (craft_session_active == 0)
            periph_txq_put_char(0x3a);
        periph_rx_frame_handle(2);
    }
    if ((event_grp0.b.ctl_events & 8) != 0) {
        if (++periph_cmd_flag_9292 >= 3) {
            periph_cmd_flag_9292 = 0;
            event_flag_update(0x101, 1, 0);
            task_signal(0xb, 0x200);
        } else {
            periph_txq_put_char(0x38);
            task_set_flags(0xb, 4, 0x12c);
        }
    }
    if ((event_grp23.w & 0x40) != 0) {
        switch (cmd) {
        case 0x70:
            task_clear_flags(0xb, 1);
            periph_main_event_flags = periph_main_event_flags | 8;
            periph_main_event_flags = periph_main_event_flags & 0xef;
            periph_main_event_flags = periph_main_event_flags & 0xfb;
            if (periph_main_phase == 1 || periph_main_phase == 2) {
                sig929d_set_bits(0xb, 2);
                periph_sm_state = 4;
            } else {
                error_report(0x4044);
                error_report(0x1c28);
            }
            break;
        case 0x72:
            periph_main_event_flags = periph_main_event_flags & 0xfb;
            if ((periph_main_event_flags & 0x11) != 0 && (periph_main_event_flags = periph_main_event_flags | 2, periph_main_phase == 1)) {
                task_signal_grp(3, 1);
                task_clear_evt_bits(0xb, 0x400);
                periph_main_phase = 4;
                task_clear_flags(0xb, 1);
            } else if (periph_main_phase == 1) {
                periph_txq_put_char(0x30);
                periph_txq_put_char(0x33);
                periph_txq_put_char(0x38);
                periph_txq_put_char(0x31);
                task_set_flags(0xb, 1, 0x12c);
                periph_sm_state = 7;
            } else if (periph_main_phase == 2) {
                periph_txq_put_char(0x30);
                periph_txq_put_char(0x38);
                periph_main_phase = 3;
                periph_sm_state = 0;
                task_clear_flags(0xb, 1);
                task_clear_evt_bits(0xb, 0x2200);
            }
            break;
        case 0x74:
            periph_rx_frame_handle(4);
            break;
        case 0x7a:
            if (periph_main_phase == 1) {
            }
            break;
        case 0x7c:
            if (periph_main_phase == 1)
                startup_state_flags = startup_state_flags | 1;
            break;
        case 0x80:
        case 0x82:
        case 0x84:
        case 0x86:
            break;
        case 0xc0:
            if (periph_main_phase == 1) {
                timer_now_adjust.l = (uint32_t)periph_main_value_u16;
                pm_902f.w = pm_9297.w;
                if ((call_state_mode_flags & 0x23) == 2)
                    startup_state_flags = startup_state_flags | 6;
                task_signal(3, 2);
                task_clear_evt_bits(0xb, 0x400);
            }
            break;
        }
    }
    return 0;
}
