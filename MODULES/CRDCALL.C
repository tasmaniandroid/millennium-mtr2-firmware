/* CRDCALL.C -- Card bus/power set, slot ctl bits, card call-slot callback, task signals.
 * Window 5a, logical 531E-605E; 29 C function(s).
 */

#include "TYPES.H"
#include "TCB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PCHANQ.H"
#include "CFGTYPE.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void card_t0_ctx_set_send_header();
extern void card_t0_rx_byte_dispatch(struct card_ctx *c, uint8_t raw);
extern uint16_t card_t0_tx_next_byte(struct card_ctx *c);
extern void card_t1_start_exchange(struct card_ctx *c);
extern void card_t1_rx_byte_dispatch_direct(struct card_ctx *c, uint8_t b);
extern void card_t1_rx_byte_dispatch_inv(struct card_ctx *c, uint8_t b);
extern void card_t1_tx_state_call(struct card_ctx *c);
extern uint16_t card_t1_tx_state_call_inverse(struct card_ctx *c);
extern void b5d_t0_tx_done_cb_5c76();
extern uint16_t card_t1_tx_done(struct card_ctx *c);
extern void card_set_handler_table(struct card_slot *s, card_handler_fn h0, card_handler_fn h1, card_handler_fn h2, card_handler_fn h3, card_handler_fn h4);
extern void card_asci0_disable(void);
extern void card_asci0_rx_start(void);
extern void card_asci0_configure(char arg, char fmt_sel);
uint8_t ret_1_if_ff_else_2(uint8_t a);
extern void card_slot_init_dir_ts(struct card_slot *slot);
extern void card_asci0_isr_dispatch(void);
extern uint8_t card_event_post(struct card_slot *s, uint16_t ev);
extern void card_t0_clear_rxlen_variant(struct card_ctx *c);
extern void card_t1_timer_expiry_by_mode(struct card_ctx *p);

#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"




#include "CPUZ180.H"
#include "CRDCALL.H"
#include "CRDSLOT.H"
#include "CRDT1.H"
#include "KUTIL.H"
#include "SLE4406.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void cur_tcb_flags4_variant_zero(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags_cur(uint8_t timer, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */

struct card_htab { card_handler_fn rx, err, tx, done, abort; };  /* the slot+0x12 engine table */


#define SLOT_HANDLER_58D6 0x58d6




struct q5a_cs {
    uint8_t id; uint8_t b1; uint8_t pad2[0x10]; uint16_t eng;    /* +0x12 engine table ptr */
    uint8_t pad14[0x276 - 0x14]; uint16_t cb276;
    uint8_t pad278[0x281 - 0x278]; uint8_t cnt281;
};



/* ---- functions this module calls ---- */

extern void task_clear_flags4_locked(uint16_t task, uint16_t v);

/* ---- functions defined in this module ---- */
void card_bus_set(uint8_t idx);
void card_power_set(uint8_t idx);
void card_slot_ctl_bit_set(uint8_t idx);
void p43_clear_bit_by_index(uint8_t idx);
void card_call_slot_cb_274(struct card_slot *s);
void card_task_signal_23_evt4(void);
void card_task_signal_25_evt4(void);
void card_task_event_dispatch(struct card_ctx *c, uint8_t ev);
void card_sel_proto_hdlr_dispatch(struct card_slot *s);
void card_proto_h1(void);
void card_proto_h2(void);
void card_reset_seq_dispatch(uint8_t op);
void card_reset_seq_h1(void);
void card_reset_seq_h2(void);
void card_slot_hw_sequence(uint8_t op);
uint8_t card_slot_not_busy(uint8_t *p);
struct card_slot *card_slot_claim_ctx(struct card_slot *s);
void card_slot_state_parked(void);
void card_slot_state_idle(void);
void card_slot_handler_enter(void);
void card_slot_handler_wait_ack(void);
void card_slot_handler_finish(void);
void card_slot_state_atr_run(void);
uint8_t card_slot_set_idle_handler(void);
void card_slot_finish_clear_busy(uint8_t *c);
void card_slot_fin_reset_state(uint8_t *c);
uint16_t card_slot1_event_handler(uint16_t unused);
uint16_t card_slot2_event_handler(uint16_t unused);
void card_slot2_init(void);

void card_bus_set(uint8_t idx)
{
    card_c0_shadow &= 0xf7;
    out0(0xc0, card_c0_shadow);
    card_bus_c1_shadow &= 0xfc;
    switch (idx) {
    case 0: default: card_bus_c1_shadow |= 0x00; break;
    case 1: card_bus_c1_shadow |= 0x01; break;
    case 2: card_bus_c1_shadow |= 0x02; break;
    case 3: card_bus_c1_shadow |= 0x03; break;
    }
    out0(0xc1, card_bus_c1_shadow);
}

void card_power_set(uint8_t idx)
{
    port63_out_shadow &= 0xc7;
    switch (idx) {
    case 0: default: out0(0x63, port63_out_shadow |= 0x08); break;
    case 1: out0(0x63, port63_out_shadow |= 0x10); break;
    case 2: out0(0x63, port63_out_shadow |= 0x20); break;
    }
    out0(0xc2, card_power_status_flags |= 0x02);
    delay_loop(4);
}

void card_slot_ctl_bit_set(uint8_t idx)
{
    switch (idx) {
    case 0: default: outp(0x43, ctrl43_out_shadow |= 0x01); break;
    case 1: outp(0x43, ctrl43_out_shadow |= 0x02); break;
    case 2: outp(0x43, ctrl43_out_shadow |= 0x04); break;
    }
}

/* p43_clear_bit_by_index: a p43 routine between card routines -- the ROM places it here (link order kept) */

void p43_clear_bit_by_index(uint8_t idx)
{
    switch (idx) {
    case 0: default: out0(0x43, ctrl43_out_shadow &= 0xfe); break;
    case 1: out0(0x43, ctrl43_out_shadow &= 0xfd); break;
    case 2: out0(0x43, ctrl43_out_shadow &= 0xfb); break;
    }
}

void card_call_slot_cb_274(struct card_slot *s)
{
    (*(void (**)(void))((uint8_t *)s + 0x274))();
}

void card_task_signal_23_evt4(void) { task_signal(0x23, 4); }

void card_task_signal_25_evt4(void) { task_signal(0x25, 4); }

void card_task_event_dispatch(struct card_ctx *c, uint8_t ev)
{
#define TASK (*((const uint8_t *)c + 0x1a))
    switch (ev) {
    case 1:
    case 4:
        card_asci0_disable();
        task_clear_flags(TASK, 2);
        task_signal(TASK, 0x01);
        break;
    case 5:
        task_set_flags(TASK, 2, 100);
        break;
    case 7:
        task_set_flags(TASK, 2, (uint16_t)(*(const uint16_t *)(const void *)((const uint8_t *)c + 0x21) + 500));
        break;
    case 3:
        task_signal(TASK, 0x40);
        break;
    case 6:
        card_asci0_disable();
        task_clear_flags(TASK, 1);
        task_clear_flags(TASK, 2);
        task_signal(TASK, 0x80);
        break;
    case 2:
        card_asci0_disable();
        task_clear_flags(TASK, 1);
        task_clear_flags(TASK, 2);
        task_signal(TASK, 0x10);
        break;
    default:
        break;
    }
#undef TASK
}

void card_sel_proto_hdlr_dispatch(struct card_slot *s)
{
    switch (*((uint8_t *)s + 1 + 1)) {
    case 0:
        card_set_handler_table(s, (card_handler_fn)card_t0_ctx_set_send_header, (card_handler_fn)card_t0_rx_byte_dispatch, (card_handler_fn)card_t0_tx_next_byte, (card_handler_fn)b5d_t0_tx_done_cb_5c76, (card_handler_fn)card_t0_clear_rxlen_variant);
        break;
    case 1:
        if (*((uint8_t *)s + 1 + 1 + 1) == 0x3b)
            card_set_handler_table(s, (card_handler_fn)card_t1_start_exchange, (card_handler_fn)card_t1_rx_byte_dispatch_direct, (card_handler_fn)card_t1_tx_state_call, (card_handler_fn)card_t1_tx_done, (card_handler_fn)card_t1_timer_expiry_by_mode);
        else
            card_set_handler_table(s, (card_handler_fn)card_t1_start_exchange, (card_handler_fn)card_t1_rx_byte_dispatch_inv, (card_handler_fn)card_t1_tx_state_call_inverse, (card_handler_fn)card_t1_tx_done, (card_handler_fn)card_t1_timer_expiry_by_mode);
        break;
    }
}

void card_proto_h1(void)
{
    card_asci0_disable();
    card_bus_set(3);
    card_proto_handler_vector = (uint16_t)card_asci0_isr_dispatch;
    task_signal(0x23, 2);
}

void card_proto_h2(void)
{
    card_asci0_disable();
    task_or_flags4_locked(0x23, 4);
    task_clear_flags4_locked(0x23, 0xd1);
    *(uint16_t *)(card_op_status_slot.f.card_slot2_buf_ptr + 0xa + 0x30) = 0;
    card_slot_start_scan_pend(1, 0);
}

void card_reset_seq_dispatch(uint8_t op)
{
    switch (op) {
    case 0:
        card_c2_clear_bit2();
        card_bus_c1_clear_bit2();
        SetSle4406ClockLow();
        out0(0xc2, card_power_status_flags &= 0xfe);
        ResetSle4406Card();
        break;
    case 1:
        card_slot_init_dir_ts((uint16_t)(uintptr_t)card_slot_ctl_ptr.card_slot);
        card_c2_clear_bit2();
        di();
        out0(0xc2, card_power_status_flags |= 0x01);
        delay_loop(4);
        card_asci0_rx_start();
        ei();
        break;
    case 2:
        card_c2_clear_bit2();
        break;
    case 3:
        card_c2_set_bit2();
        break;
    }
}

void card_reset_seq_h1(void)
{
    card_asci0_disable();
    card_bus_set(card_slot_select_index);
    card_proto_handler_vector = (uint16_t)card_asci0_isr_dispatch;
    task_signal(0x25, 2);
}

void card_reset_seq_h2(void)
{
    card_asci0_disable();
    task_or_flags4_locked(0x25, 4);
    task_clear_flags4_locked(0x25, 0xd1);
    *(uint16_t *)(card_cur_slot.q5a_cs->eng + 0xa + 0x30) = 0;
    card_slot_start_scan_pend(2, 0);
}

void card_slot_hw_sequence(uint8_t op)
{
    switch (op) {
    case 1:
        card_slot_init_dir_ts((uint16_t)(uintptr_t)card_slot_ctl_ptr.card_slot);
        di();
        p43_clear_bit_by_index(card_slot_select_index);
        card_power_set(card_slot_select_index);
        card_bus_set(card_slot_select_index);
        card_asci0_rx_start();
        ei();
        break;
    case 2:
        p43_clear_bit_by_index(card_slot_select_index);
        break;
    case 3:
        card_slot_ctl_bit_set(card_slot_select_index);
        break;
    }
}

uint8_t card_slot_not_busy(uint8_t *p)
{
    if (p[1] & 1) return 0;
    return 1;
}

struct card_slot *card_slot_claim_ctx(struct card_slot *s)
{
    switch (*(uint8_t *)s) {
    case 1: case 2: case 3: case 4:
        if (card_slot_not_busy((uint8_t *)s) != 0) {
            if (card_slot_acquire(*(uint8_t *)s) != 2) {
                ((uint8_t *)s)[1] |= 1;
                return (struct card_slot *)((uint8_t *)s + 0x66);
            }
        }
    }
    return 0;
}

void card_slot_state_parked(void)
{
}

void card_slot_state_idle(void)
{
    if ((event_grp23.w & 2) && !(card_slot_ctl_ptr.p->b1 & 2)) {
        (*(void (*)(uint16_t))*(uint16_t *)((uint8_t *)card_slot_ctl_ptr.p + 0x278))(0);
        task_set_flags_cur(1, 1);
    }
    if ((event_grp0.b.ctl_events & 1) || ((event_grp23.w & 2) && (card_slot_ctl_ptr.p->b1 & 2))) {
        (*(void (*)(uint16_t))*(uint16_t *)((uint8_t *)card_slot_ctl_ptr.p + 0x278))(1);
        card_slot_ctl_ptr.p->cb276 = (uint16_t)(uintptr_t)card_slot_handler_enter;
        task_set_flags_cur(1, 2);
    }
}

void card_slot_handler_enter(void)
{
    if ((event_grp0.b.ctl_events & 1) || (event_grp23.w & 0x10)) {
        (*(void (*)(uint16_t))*(uint16_t *)((uint8_t *)card_slot_ctl_ptr.p + 0x278))(3);
        task_set_flags_cur(1, 2);
        card_slot_ctl_ptr.p->cb276 = (uint16_t)(uintptr_t)card_slot_handler_wait_ack;
    }
    if (event_grp23.w & 0x40) {
        card_slot_ctl_ptr.p->cb276 = (uint16_t)(uintptr_t)card_slot_handler_finish;
        task_set_flags_cur(1, 0xc8);
    }
}

void card_slot_handler_wait_ack(void)
{
    if ((event_grp0.b.ctl_events & 1) || (event_grp23.w & 0x10)) {
        task_signal((*(uint8_t *)(card_slot_ctl_ptr.p->eng + 0xa + 0x1a)), 0x20);
        (*(void (*)(uint16_t))*(uint16_t *)((uint8_t *)card_slot_ctl_ptr.p + 0x278))(2);
    }
    if (event_grp23.w & 0x40) {
        card_slot_ctl_ptr.p->cb276 = (uint16_t)(uintptr_t)card_slot_handler_finish;
        task_set_flags_cur(1, 0xc8);
    }
}

void card_slot_handler_finish(void)
{
    if (event_grp23.w & 1) {
        card_slot_ctl_ptr.p->b1 &= 0xfe;
        if (card_event_post(card_slot_ctl_ptr.p, 2) == 0) {
            if (card_slot_not_busy((uint8_t *)card_slot_ctl_ptr.p))
                card_slot_release(0x0a);
            else
                cur_tcb_flags4_variant_zero(4);
            card_slot_ctl_ptr.p->cb276 = (uint16_t)(uintptr_t)card_slot_state_atr_run;
        }
        task_clear_flags(task_event_handle_c00f, 1);
        task_clear_flags(task_event_handle_c00f, 2);
    }
    if ((event_grp23.w & 0x10) || (event_grp0.b.ctl_events & 3)) {
        task_signal((*(uint8_t *)(card_slot_ctl_ptr.p->eng + 0xa + 0x1a)), 0x20);
        (*(void (*)(uint16_t))*(uint16_t *)((uint8_t *)card_slot_ctl_ptr.p + 0x278))(2);
        task_clear_flags(task_event_handle_c00f, 1);
        task_clear_flags(task_event_handle_c00f, 2);
    }
}

void card_slot_state_atr_run(void)
{
    if (event_grp23.w & 2)
        cur_tcb_flags4_variant_zero(4);
    if (event_grp23.w & 4) {
        card_sel_proto_hdlr_dispatch(card_slot_ctl_ptr.card_slot);
        card_asci0_configure((*((uint8_t *)card_slot_ctl_ptr.p + 3) == 0x3b) ? (int8_t)2 : (int8_t)1,
                     ret_1_if_ff_else_2(*((uint8_t *)card_slot_ctl_ptr.p + 2 + 4)));
        *(uint16_t *)(card_slot_ctl_ptr.p->eng + 0xa + 3) = (uint16_t)(uintptr_t)((uint8_t *)card_slot_ctl_ptr.p + 2);
        *(uint16_t *)(card_slot_ctl_ptr.p->eng + 0xa + 9) = (uint16_t)(uintptr_t)((uint8_t *)card_slot_ctl_ptr.p + 0x170);
        *(uint16_t *)(card_slot_ctl_ptr.p->eng + 0xa + 7) = (uint16_t)(uintptr_t)((uint8_t *)card_slot_ctl_ptr.p + 0x66);
        *(uint16_t *)(card_slot_ctl_ptr.p->eng + 0xa + 5) = (uint16_t)(uintptr_t)((uint8_t *)card_slot_ctl_ptr.p + 0x14);
        if (*(uint16_t *)card_slot_ctl_ptr.p->eng)
            (*(void (*)(uint16_t))*(uint16_t *)card_slot_ctl_ptr.p->eng)(card_slot_ctl_ptr.p->eng + 0xa);
        task_set_flags((*(uint8_t *)(card_slot_ctl_ptr.p->eng + 0xa + 0x1a)), 2, *(uint16_t *)(*(uint16_t *)(card_slot_ctl_ptr.p->eng + 0xa + 3) + 0xa) + 0x1f4);
    }
    if (event_grp23.w & 1) {
        card_slot_ctl_ptr.p->b1 &= 0xfe;
        if (card_event_post(card_slot_ctl_ptr.p, 1) != 3) {
            if (card_slot_not_busy((uint8_t *)card_slot_ctl_ptr.p))
                card_slot_release(0x0a);
        }
        task_clear_flags(task_event_handle_c00f, 1);
        task_clear_flags(task_event_handle_c00f, 2);
    }
    if ((event_grp0.b.ctl_events & 2) || (event_grp23.w & 0x10)) {
        card_slot_release(0x0a);
        card_slot_ctl_ptr.p->b1 &= 0xfe;
        card_event_post(card_slot_ctl_ptr.p, 4);
        task_clear_flags(task_event_handle_c00f, 1);
        task_clear_flags(task_event_handle_c00f, 2);
    }
}

uint8_t card_slot_set_idle_handler(void)
{
    if (card_slot_claim_ctx(card_slot_ctl_ptr.card_slot) != 0) {
        *(uint16_t *)(void *)((uint8_t *)card_slot_ctl_ptr.card_slot + 0x276) =
            (uint16_t)(uintptr_t)card_slot_state_idle;
        return 1;
    }
    return 0;
}

void card_slot_finish_clear_busy(uint8_t *c)
{
    card_slot_release(*c);
    *(uint16_t *)(c + 0x276) = SLOT_HANDLER_58D6;
    c[1] &= 0xfe;
    task_clear_flags(task_event_handle_c00f, 1);
    task_clear_flags(task_event_handle_c00f, 2);
}

void card_slot_fin_reset_state(uint8_t *c)
{
    card_slot_release(*c);
    *(uint16_t *)(c + 0x276) = SLOT_HANDLER_58D6;
    c[1] = 0;
    c[0x281] = 0;
    task_clear_flags(task_event_handle_c00f, 1);
    task_clear_flags(task_event_handle_c00f, 2);
}

uint16_t card_slot1_event_handler(uint16_t unused)
{
    card_slot_ctl_ptr.p = (struct q5a_cs *)&card_op_status_slot.f;
    if (event_grp23.w & 0x100) {
        card_c2_clear_bit3();
        card_slot_fin_reset_state((uint8_t *)card_slot_ctl_ptr.p);
        card_slot_set_idle_handler();
    } else if (event_grp23.w & 0x20) {
        card_slot_finish_clear_busy((uint8_t *)card_slot_ctl_ptr.p);
        if (!(card_slot_ctl_ptr.p->b1 & 2)) {
            card_slot_ctl_ptr.p->b1 |= 2;
            card_slot_set_idle_handler();
        } else {
            card_c2_clear_bit3();
            card_event_post(card_slot_ctl_ptr.p, 0x10);
        }
    } else if (event_grp23.w & 0x80) {
        card_c2_clear_bit3();
        card_slot_finish_clear_busy((uint8_t *)card_slot_ctl_ptr.p);
        if (++card_slot_ctl_ptr.p->cnt281 < 3) {
            card_slot_ctl_ptr.p->b1 &= 0xfd;
            card_slot_set_idle_handler();
        } else {
            card_event_post(card_slot_ctl_ptr.p, 0x20);
        }
    } else if (event_grp23.w & 0x02) {
        if (card_slot_state_query(1) == 1) {
            *(uint8_t *)(card_slot_ctl_ptr.p->eng + 0xa + 0x1a) = 0x23;
            (*(void (*)(void))card_slot_ctl_ptr.p->cb276)();
        } else {
            for (;;) ;
        }
    } else {
        (*(void (*)(void))card_slot_ctl_ptr.p->cb276)();
    }
    return 0;
}

uint16_t card_slot2_event_handler(uint16_t unused)
{
    card_slot_ctl_ptr.p = card_cur_slot.q5a_cs;
    if (event_grp23.w & 0x100) {
        card_slot_fin_reset_state((uint8_t *)card_slot_ctl_ptr.p);
        card_slot_set_idle_handler();
    } else if (event_grp23.w & 0x20) {
        card_slot_finish_clear_busy((uint8_t *)card_slot_ctl_ptr.p);
        if (!(card_slot_ctl_ptr.p->b1 & 2)) {
            card_slot_ctl_ptr.p->b1 |= 2;
            card_slot_set_idle_handler();
        } else {
            out0(0xc2, card_power_status_flags &= 0xfd);
            card_event_post(card_slot_ctl_ptr.p, 0x10);
        }
    } else if (event_grp23.w & 0x02) {
        if (card_slot_state_query(2) == 1) {
            *(uint8_t *)(card_slot_ctl_ptr.p->eng + 0xa + 0x1a) = 0x25;
            (*(void (*)(void))card_slot_ctl_ptr.p->cb276)();
        } else {
            for (;;) ;
        }
    } else {
        (*(void (*)(void))card_slot_ctl_ptr.p->cb276)();
    }
    return 0;
}

void card_slot2_init(void)
{
    card_cb_ctx.raw = 0;
    card_op_status_slot.f.card_slot2_vec_b = SLOT_HANDLER_58D6;
    card_op_status_slot.f.res0 = 1;
    card_slot2_init_byte_23 = 0x23;
    card_op_status_slot.f.state = 0;
    card_slot2_init_flag = 0;
    card_op_status_slot.f.card_slot2_buf_ptr = 0x8a09;
    card_op_status_slot.f.card_slot2_vec_c = 0x5720;
    card_op_status_slot.f.card_slot2_vec_a = 0x54a4;
    card_slot_register(1, 0x56c5, 0x56e4, 4);
    card_slot_a.card_slot2_vec_b = SLOT_HANDLER_58D6;
    card_slot_a.res0 = 2;
    card_slot2_init_byte_b = 0x25;
    card_slot_a.state = 0;
    card_slot2_init_byte_c = 0;
    card_slot_a.card_slot2_buf_ptr = 0x8a09;
    card_slot_a.card_slot2_vec_c = 0x57f0;
    card_slot_a.card_slot2_vec_a = 0x54b2;
    card_slot_register(2, 0x578b, 0x57ad, 4);
    card_slot_register(3, 0x578b, 0x57ad, 4);
}
