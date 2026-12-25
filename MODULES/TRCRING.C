/* TRCRING.C -- Trace ring, card-route pair table, periph reset/init modes, card_msg_task, descriptor state lookup. ROM object (pinned, one object); mixed by the original.
 * Window 3f, logical 5058-5F6E; 17 C function(s), 3 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_periph_stack_reinit
	.public	_desc_state_lookup
	.public	_card_route_filter_and_defer
	.public	_desc_state_invalid
	.public	_dispatch_fail
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
void desc_pool_init_all(void);
extern void cmd_table_step_by_mode(uint8_t arg);
extern void pchan_mgr_noop_stub();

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
#include "CDR.H"



#include "CPUZ180.H"
#include "DSCPOOL.H"
#include "KIPC.H"
#include "KTIME.H"
#include "PERMSG.H"
#include "STBRET42.H"
#include "TBLCOPY.H"
#include "TRCRING.H"
/* prototypes from CMDTAB.H, EVTLOG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void event_ring_zero_fill(void);
extern void event_timestamp_encode_bcd(uint8_t *out);













struct o3f_ce2 { uint8_t pinned; uint8_t id; o3f_s20 img; };


#define O3F_FLUSH \
    dma_block_copy_farmem(event_ring_phys_base_01c5 + (uint32_t)(uint16_t)(trace_idx * 16 + 0x8c80), \
                     phys_ram_base + (uint32_t)(uint16_t)rec, 16L)

#define O3F_ADVANCE \
    if (trace_idx < 0x5db) trace_idx++; else trace_idx = 0; \
    trace_cursor = event_ring_phys_base_01c5 + (uint32_t)(uint16_t)(trace_idx * 16 + 0x8c80)






/* ---- functions this module calls ---- */

extern uint8_t bufchain_read_seq_alt(uint8_t cls, uint32_t h, uint8_t *buf, uint16_t n);
uint8_t desc_lookup_set_deadline(uint8_t cls, uint32_t h, uint8_t mode, int16_t delta);
uint16_t desc_slot_get_field_0a(uint8_t cls, uint32_t h);
extern void event_log_post(uint8_t first, ...);
extern void task_signal_alt2(uint8_t task, ...);
extern void task_signal_alt(uint16_t task, uint16_t mask);

/* ---- functions defined in this module ---- */
void trace_ring_post_fill(uint8_t v);
void trace_ring_post_marker_cc(void);
void trace_ring_post_marker_dd(uint16_t len);
void trace_ring_log_message(uint8_t *msg);
void card_route_pair_table_reset(void);
void periph_reset_and_init_mode0(void);
void periph_reset_and_init_mode1(void);
void periph_reset_and_init_mode2(void);
uint8_t card_route_link_state_step(uint8_t *msg);
void card_route_defer_and_signal(uint8_t *msg);
uint16_t stat_counter_read_by_index(uint8_t index);
void periph_stack_reinit(uint8_t mode);
uint8_t desc_state_lookup(void);
void dispatch_fail(void);
uint8_t desc_state_invalid(void);
uint16_t card_route_filter_and_defer(uint8_t *msg);
uint16_t card_msg_task(void);

#asm
	.extern	_route_pair
	.extern	_route_pending
	.extern	_route_pending_msg
#endasm

/* route_pair_tmpl @ 3f:5058-505a: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const o3f_s2 route_pair_tmpl = { { 0x0f, 0x0f } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* trace_ring_clear (3f:505a): hand-written routine in ASM\TRCRING.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void trace_ring_clear()
{
#asm
	.include	"ASM\TRCRING.ASI"
#endasm
}

void trace_ring_post_fill(uint8_t v)
{
    uint8_t i;
    uint8_t rec[16];
    for (i = 0; i <= 0x0f; i++)
        rec[i] = v;
    O3F_FLUSH;
    O3F_ADVANCE;
}

void trace_ring_post_marker_cc(void)
{
    uint8_t i;
    uint8_t rec[16];
    uint8_t *p;
    for (i = 0; i <= 0x0f; i++)
        rec[i] = 0xcc;
    p = rec + 4;
    event_timestamp_encode_bcd(p);
    O3F_FLUSH;
    O3F_ADVANCE;
}

void trace_ring_post_marker_dd(uint16_t len)
{
    uint16_t x;
    uint8_t i;
    uint8_t rec[16];
    uint8_t *p2;
    struct o3f_pair *p1;
    for (i = 0; i <= 0x0f; i++)
        rec[i] = 0xdd;
    p1 = (struct o3f_pair *)(rec + 7);
    p2 = (uint8_t *)&len;
    p1->b = *p2++;
    p1->a = *p2;
    O3F_FLUSH;
    O3F_ADVANCE;
}

void trace_ring_log_message(uint8_t *msg)
{
    uint16_t total;
    uint16_t i;
    uint8_t fill;
    uint8_t rec[16];
    uint8_t *p;
    uint8_t *q;
    uint32_t h;
    uint16_t len;
    uint16_t done;
    uint16_t rem;
    uint16_t chunk;
    uint8_t pace;
    trace_ring_post_marker_cc();
    total = *(uint16_t *)(msg + 3) + 5;
    i = 0;
    fill = 0;
    p = msg;
    q = rec;
    while (i < total) {
        *q++ = *p++;
        i++;
        fill++;
        if (fill >= 16) {
            O3F_FLUSH;
            fill = 0;
            q = rec;
            O3F_ADVANCE;
        }
    }
    if (fill) {
        while (fill < 16) {
            *q++ = 0xff;
            fill++;
        }
        O3F_FLUSH;
        O3F_ADVANCE;
    }
    if (!trace_enabled) return;
    if (msg[2] == 4) {
        h = *(uint32_t *)(msg + 10);
    } else if (msg[2] == 5) {
        h = *(uint32_t *)(msg + 5);
    } else {
        return;
    }
    if (!desc_lookup_set_deadline(0x0e, h, 0, 0)) return;
    len = desc_slot_get_field_0a(0x0e, h);
    trace_ring_post_marker_dd(len);
    if (!len) return;
    done = 0;
    pace = 0;
    while (done < len) {
        rem = len - done;
        if (rem > 16) chunk = 16; else chunk = rem;
        if (!bufchain_read_seq_alt(0x0e, h, rec, chunk)) return;
        done += chunk;
        if (chunk < 16) {
            fill = chunk;
            q = rec + chunk;
            while (fill < 16) {
                *q++ = 0xff;
                fill++;
            }
        }
        O3F_FLUSH;
        O3F_ADVANCE;
        pace++;
        if (pace >= 0x32) {
            wdog_strobe();
            pace = 0;
        }
    }
}

void card_route_pair_table_reset(void)
{
    uint8_t i;
    for (i = 0; i <= 0x0e; i++)
        route_pair.blk[i] = route_pair_tmpl;   /* dst-first ldir bc=2 (struct-typed lvalue) */
    route_cur = 0x0f;
}

void periph_reset_and_init_mode0(void)
{
    card_route_pair_table_reset();
    route_pending_msg = 0; route_pending = 0;
    trace_ring_clear();
    periph_subsys_init_mode0();
}

void periph_reset_and_init_mode1(void)
{
    card_route_pair_table_reset();
    route_pending_msg = 0; route_pending = 0;
    trace_ring_clear();
    periph_subsys_init_mode1();
}

void periph_reset_and_init_mode2(void)
{
    card_route_pair_table_reset();
    route_pending_msg = 0; route_pending = 0;
    periph_subsys_init_mode2();
}

uint8_t card_route_link_state_step(uint8_t *msg)
{
    uint8_t differs;
    /* differs = 1 unless route_pair[msg[1]][0] == msg[0] AND a deferred message with the same
     * (a,b) is pending.  Hand-asm: the ROM keeps each lhs ADDRESS in DE and loads the lhs byte
     * last (ld a,(de) / ld l,(hl) / sub l); SC180 C codegen of the same compares always loads the
     * lhs byte into A first (no C source form found to flip it), so the block is inline asm. */
    _asm(
        "\tld\tl,(ix+4)",
        "\tld\th,(ix+5)",
        "\tinc\thl",
        "\tld\ta,(hl)",
        "\tld\tl,a",
        "\tld\th,0",
        "\tadd\thl,hl",
        "\tld\tde,_route_pair",
        "\tadd\thl,de",
        "\tex\tde,hl",
        "\tld\tl,(ix+4)",
        "\tld\th,(ix+5)",
        "\tld\ta,(de)",
        "\tld\tl,(hl)",
        "\tsub\tl",
        "\tjr\tnz,$+53",
        "\tld\ta,(_route_pending)",
        "\tor\ta",
        "\tjr\tz,$+41",
        "\tld\thl,(_route_pending_msg)",
        "\tinc\thl",
        "\tex\tde,hl",
        "\tld\tl,(ix+4)",
        "\tld\th,(ix+5)",
        "\tinc\thl",
        "\tld\ta,(de)",
        "\tld\tl,(hl)",
        "\tsub\tl",
        "\tjr\tnz,$+24",
        "\tld\thl,(_route_pending_msg)",
        "\tex\tde,hl",
        "\tld\tl,(ix+4)",
        "\tld\th,(ix+5)",
        "\tld\ta,(de)",
        "\tld\tl,(hl)",
        "\tsub\tl",
        "\tjr\tnz,$+9",
        "\tld\ta,1",
        "\tld\t(ix-1),a",
        "\tjr\t$+13",
        "\txor\ta",
        "\tld\t(ix-1),a",
        "\tjr\t$+7",
        "\tld\ta,1",
        "\tld\t(ix-1),a");

    switch (msg[2]) {
    case 0:
        if (!differs) msg[2] = 3;
        return 1;
    case 1:
        if (differs) msg[2] = 2;
        return 1;
    case 2:
        if (!differs) { event_log_post(1, 9, 0x13, msg); msg[2] = 1; }
        return 1;
    case 3:
        if (differs) { event_log_post(1, 9, 0x13, msg); msg[2] = 0; }
        return 1;
    case 4:
        if (!differs) { event_log_post(1, 1, 0x13, msg); return 0; }
        return 1;
    case 5:
        if (differs) { event_log_post(1, 1, 0x13, msg); return 0; }
        return 1;
    case 6:
        if (differs) msg[2] = 0; else msg[2] = 1;
        return 1;
    default:
        event_log_post(1, 9, 0x13, msg);
        if (differs) msg[2] = 0; else msg[2] = 1;
        return 1;
    }
}

/* card_route_check_pair_state (3f:5a26): hand-written routine in ASM\TRCRIN_2.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
uint16_t card_route_check_pair_state()
{
#asm
	.include	"ASM\TRCRIN_2.ASI"
#endasm
}

void card_route_defer_and_signal(uint8_t *msg)
{
    route_cur = msg[1];
    route_pending = 1;
    route_pending_msg = msg;
    task_signal_alt(0x21, 1);
}

uint16_t stat_counter_read_by_index(uint8_t index)
{
    switch (index) {
    case 0: return stat_counter_tab[0];
    case 1: return stat_counter_tab[1];
    case 2: return stat_counter_tab[2];
    case 3: return stat_counter_tab[3];
    case 4: return stat_counter_tab[4];
    case 5: return stat_counter_tab[5];
    case 6: return stat_counter_tab[6];
    case 7: return stat_counter_tab[7];
    case 8: return stat_counter_tab[8];
    case 9: return stat_counter_tab[9];
    case 10: return stat_counter_tab[10];
    case 11: return stat_counter_tab[11];
    case 12: return stat_counter_tab[12];
    case 13: return stat_counter_tab[13];
    default:
        event_log_post(1, 0x0b, 1, &index);
        return 500;
    }
}

/* route_pend_msg_trace_clear (3f:5c9a): hand-written routine in ASM\TRCRIN_3.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void route_pend_msg_trace_clear()
{
#asm
	.include	"ASM\TRCRIN_3.ASI"
#endasm
}

void periph_stack_reinit(uint8_t mode)
{
    periph_reinit_active = 1;
    switch (mode) {
    case 0:
        event_ring_zero_fill(); desc_pool_init_all(); pchan_mgr_noop_stub(); periph_reset_and_init_mode0(); break;
    case 1:
        event_ring_zero_fill(); desc_pool_init_all(); pchan_mgr_noop_stub(); periph_reset_and_init_mode1(); break;
    case 2:
        desc_pool_init_all(); pchan_mgr_noop_stub(); periph_reset_and_init_mode2(); break;
    default:
        event_log_post(1, 0x0c, 1, &mode);
        event_ring_zero_fill(); desc_pool_init_all(); pchan_mgr_noop_stub(); periph_reset_and_init_mode0(); break;
    }
    periph_reinit_active = 0;
}

uint8_t desc_state_lookup(void)
{
    if (route_cur == 0x0f) { event_log_post(1, 5, 0, 0); return 0x0f; }
    return route_pair.b[route_cur][0];
}

/* dispatch_fail: a dispatch routine between desc routines -- the ROM places it here (link order kept) */

void dispatch_fail(void)
{
    periph_reinit_active = 1;
    task_evt_clear_locked(CARD_MSG_TASK_ID);
    task_clear_flags(CARD_MSG_TASK_ID, 1);
    event_log_post(1, 8, 0, 0);
    task_signal_alt2(CARD_MSG_TASK_ID, 2);
}

uint8_t desc_state_invalid(void) { return route_cur == 0x0f; }

uint16_t card_route_filter_and_defer(uint8_t *msg)
{
    uint16_t r;
    if (periph_reinit_active) return 0xff02;
    if (card_route_link_state_step(msg) == 0) return 0xff03;
    r = card_route_check_pair_state(msg);
    if (r == 0xff04) {
        card_route_defer_and_signal(msg);
        return 0xff00;
    }
    return r;
}

uint16_t card_msg_task(void)
{
    if ((event_grp23.w & 2) != 0) {
        cmd_table_step_by_mode(0);
        return 0;
    } else if ((event_grp0.b.ctl_events & 1) != 0) {
        event_log_post(1, 2, 1, &route_cur);
        dispatch_fail();
        return 0;
    } else if ((event_grp23.w & 1) != 0) {
        route_pend_msg_trace_clear();
        return 0;
    } else {
        struct { uint16_t word; uint8_t flags, aux; uint8_t pad[4]; } w;
        w.word = event_grp23.w;
        w.flags = event_grp0.b.ctl_events;
        w.aux = event_grp0.b.line_call_status_flags;
        event_log_post(1, 10, 4, &w);
        return 0;
    }
}
