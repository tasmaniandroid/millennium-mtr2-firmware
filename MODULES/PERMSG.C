/* PERMSG.C -- Peripheral message pool, slot release/transmit, byte-pair swaps, subsystem init modes. ROM object (pinned, one object); mixed by the original, not split.
 * 13 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct desc_handle;
uint8_t desc_lookup_valid_restamp(uint8_t cls, struct desc_handle *h);
extern void dispatch_fail();
uint8_t desc_state_invalid(void);
uint16_t card_route_filter_and_defer(uint8_t *msg);
void periph_ep3_init_mode0_noop(void);
void periph_ep3_init_mode1_noop(void);
void periph_ep3_init_mode2_noop(void);
extern void periph_ep4_init_mode0_noop(void);
extern void periph_ep4_init_mode1_noop(void);
extern void periph_ep4_init_mode2_noop(void);
extern void nv_store_init_far(void);
extern void nv_store_init_recover(void);
void periph_ep5_init_mode2_noop(void);
void periph_ep6_init_mode0_noop(void);
void periph_ep6_init_mode1_noop(void);
void periph_ep6_init_mode2_noop(void);
void periph_ep7_init_mode0_noop(void);
void periph_ep7_init_mode1_noop(void);
void periph_ep7_init_mode2_noop(void);
extern void card_op_reset_prog_ticks_1();
extern void card_op_reset_bitpos();
extern void card_op_reset_wrapper();
extern void pchan_mgr_init_mode0(void);
extern void pchan_mgr_init_mode1(void);
extern void pchan_mgr_init_mode2(void);
void periph_ep10_init_mode2_noop(void);
void periph_ep12_init_mode0_noop(void);
void periph_ep12_init_mode1_noop(void);
void periph_ep12_init_mode2_noop(void);
uint8_t desc_state_lookup(void);
uint16_t periph_ep3_cmd_unsupported(uint8_t *msg, uint8_t *reply);
extern uint16_t apdu_op_ret_0_stub_a(uint8_t *msg, uint8_t *reply);
extern uint16_t nv_cmd_dispatch(const uint8_t *msg, uint8_t *reply);
uint16_t periph_ep6_cmd_unsupported(uint8_t *msg, uint8_t *reply);
uint16_t periph_ep7_cmd_unsupported(uint8_t *msg, uint8_t *reply);
extern uint16_t card_cmd_handler();
extern uint16_t  pchan_mgr_endpoint_handler();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint16_t  apdu_cmd_dispatch_by_type();   /* K&R: this module's ROM code passes default-promoted arguments */
void periph_ep3_result_noop(void);
void periph_ep4_result_noop(void);
void periph_ep5_result_noop(void);
void periph_ep6_result_noop(void);
void periph_ep7_result_noop(void);
extern void card_op_complete();
void periph_ep9_result_noop(void);
void periph_ep12_result_noop(void);
extern void apdu_slotd_handler_call();

#include "BUFPOOL.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "PMSG.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "PERIPH.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

struct o3f_ce2 { uint8_t pinned; uint8_t id; o3f_s20 img; };

/* ---- functions this module calls ---- */

extern void desc_pool_release(uint8_t ep, void *desc);
extern void dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t code, ...);

/* ---- functions defined in this module ---- */
void periph_slot_table_reset(void);
void periph_msg_pool_release_others(const uint8_t *msg);
uint16_t swap_byte_pair(uint16_t v);
uint32_t swap_two_byte_pairs(uint16_t a, uint16_t b);
void *periph_reply_alloc(uint8_t endpoint);
void periph_msg_slot_release(void *msg);
void periph_msg_release_payload_desc(uint8_t *msg);
uint16_t periph_msg_transmit(void **msgp);
void periph_msg_disp_by_id(uint8_t *msg);
int peripheral_cmd_result_handler(int unused);
void periph_subsys_init_mode0(void);
void periph_subsys_init_mode1(void);
void periph_subsys_init_mode2(void);

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "APDTAB.H"
#include "CRDBITS.H"
#include "CRDOP6C.H"
#include "CRDOP6F.H"
#include "KIPC.H"
#include "PEREPTBL.H"
#include "PERMSG.H"
#include "TBLCOPY.H"
#include "TRCRING.H"
/* prototypes from APDSESS.H, DSCPOOL.H, EVLOGPST.H, PCHOPTHK.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t desc_lookup_valid_restamp(uint8_t cls, struct desc_handle *h);

#define PERIPH_EP_COUNT    0x0f

#define PERIPH_FAMILY_NONE 0x10

void periph_slot_table_reset(void)
{
    int i;

    card_active_family = PERIPH_FAMILY_NONE;   /* 2.12: 0x10 (2.11 0x0f) */
    for (i = 0; i <= 1; i++)
        periph_msg_pool[i].free = 1;
    periph_msg_tx_accepted_flag = 0;
}

void periph_msg_pool_release_others(const uint8_t *msg)
{
    int i;

    for (i = 0; i <= 1; i++)
        if (periph_msg_pool[i].data != msg)
            periph_msg_pool[i].free = 1;
}

uint16_t swap_byte_pair(uint16_t v)
{
    uint8_t t;
    t = ((struct byte_pair *)&v)->lo;                 /* struct byte_pair = the byte view of the u16 argument */
    ((struct byte_pair *)&v)->lo = ((struct byte_pair *)&v)->hi;
    ((struct byte_pair *)&v)->hi = t;
    return v;
}

uint32_t swap_two_byte_pairs(uint16_t a, uint16_t b)
{
    uint16_t t = a;

    a = b;
    b = t;
    a = swap_byte_pair(a);
    b = swap_byte_pair(b);
    return *(uint32_t *)&a;
}

void *periph_reply_alloc(uint8_t endpoint)
{
    int i;

    if (endpoint > PERIPH_EP_COUNT) {
        event_log_post(2, 7, 1, &endpoint);
        return 0;
    }
    for (i = 0; i <= 1; i++) {
        if (periph_msg_pool[i].free != 0) {
            periph_msg_pool[i].free = 0;
            periph_msg_pool[i].data[2] = 6;
            return periph_msg_pool[i].data;
        }
    }
    event_log_post(2, 1, 1, &endpoint);
    return 0;
}

void periph_msg_slot_release(void *msg)
{
    int i;

    for (i = 0; i <= PERIPH_MSG_SLOTS - 1; i++) {
        if ((void *)periph_msg_pool[i].data == msg) {
            if (periph_msg_pool[i].free != 0)
                event_log_post(2, 3, 2, &msg);
            else
                periph_msg_pool[i].free = 1;
            return;
        }
    }
    event_log_post(2, 9, 2, &msg);
}

void periph_msg_release_payload_desc(uint8_t *msg)
{
    if (msg[2] == 4)
        desc_pool_release(PERIPH_EP_COUNT, msg + 10);   /* 2.12: class 0x0f (2.11 0x0e) */
    else if (msg[2] == 5)
        desc_pool_release(PERIPH_EP_COUNT, msg + 5);
    periph_msg_slot_release(msg);
}

uint16_t periph_msg_transmit(void **msgp)
{
    uint8_t *msg = (uint8_t *)*msgp;
    uint16_t r;

    *msgp = 0;
    if (msg == 0) {
        event_log_post(2, 10, 0, 0);
        return 0xff03;
    }
    if (msg[2] == 4) {
        if (!desc_lookup_valid_restamp(PERIPH_EP_COUNT, msg + 10)) {
            event_log_post(2, 0x0f, 0x13, msg);
            return 0xff03;
        }
    } else if (msg[2] == 5) {
        if (!desc_lookup_valid_restamp(PERIPH_EP_COUNT, msg + 5)) {
            event_log_post(2, 0x0f, 0x13, msg);
            return 0xff03;
        }
    }

    if (msg[0] == PERIPH_EP_COUNT || msg[0] > PERIPH_EP_COUNT) {   /* i.e. >= PERIPH_EP_COUNT */
        event_log_post(2, 6, 0x13, msg);
        periph_msg_release_payload_desc(msg);
        return 0xff03;
    }
    if (msg[1] == PERIPH_EP_COUNT || msg[1] > PERIPH_EP_COUNT) {
        event_log_post(2, 8, 0x13, msg);
        periph_msg_release_payload_desc(msg);
        return 0xff03;
    }
    if (*(uint16_t *)(msg + 1 + 1 + 1) > 0xf5) {
        event_log_post(2, 0x0d, 0x13, msg);
        periph_msg_release_payload_desc(msg);
        return 0xff03;
    }

    r = card_route_filter_and_defer(msg);
    if (r == 0xff00) {
        periph_msg_tx_accepted_flag = 1;
        periph_msg_pool_release_others(msg);
        if (card_active_family != PERIPH_FAMILY_NONE) {
            card_active_family = PERIPH_FAMILY_NONE;
            task_evt_clear_locked(TASK_PERIPH_CMD_RESULT);
            task_clear_flags(TASK_PERIPH_CMD_RESULT, 1);
            task_clear_flags(TASK_PERIPH_CMD_RESULT, 2);
            task_clear_flags(TASK_PERIPH_CMD_RESULT, 3);
            task_clear_flags(TASK_PERIPH_CMD_RESULT, 4);
        }
        return 0xff00;
    }
    periph_msg_release_payload_desc(msg);
    return r;
}

void periph_msg_disp_by_id(uint8_t *msg)
{
    uint8_t   id;
    uint16_t  rc;
    uint16_t *tail;
    struct periph_frame *reply;

    id = msg[0];
    if (msg[2] == 4) {
        if (!desc_lookup_valid_restamp(msg[0], msg + 10)) {
            event_log_post(2, 0x0e, 0x13, msg);
            dispatch_fail();
            return;
        }
    } else if (msg[2] == 5) {
        if (!desc_lookup_valid_restamp(msg[0], msg + 5)) {
            event_log_post(2, 0x0e, 0x13, msg);
            dispatch_fail();
            return;
        }
    }

    reply = periph_reply_alloc(msg[0]);
    if (reply == 0) {
        event_log_post(2, 4, 0x13, msg);
        dispatch_fail();
        return;
    }
    reply->type = 6;
    reply->len = 0;
    periph_msg_tx_accepted_flag = 0;

    switch (msg[0]) {
    case 3:  rc = periph_ep3_cmd_unsupported(msg, (uint8_t *)reply); break;
    case 4:  rc = apdu_op_ret_0_stub_a(msg, (uint8_t *)reply); break;
    case 5:  rc = nv_cmd_dispatch(msg, (uint8_t *)reply); break;
    case 6:  rc = periph_ep6_cmd_unsupported(msg, (uint8_t *)reply); break;
    case 7:  rc = periph_ep7_cmd_unsupported(msg, (uint8_t *)reply); break;
    case 8:  rc = card_cmd_handler(msg, (uint8_t *)reply); break;
    case 9:  rc = pchan_mgr_endpoint_handler(msg, (uint8_t *)reply); break;
    case 12: rc = apdu_cmd_dispatch_by_type(msg, (uint8_t *)reply); break;
    default:
        event_log_post(2, 0x10, 0x13, msg);
        dispatch_fail();
        return;
    }

    if (periph_msg_tx_accepted_flag) {
        if (rc != 0xff05) {
            event_log_post(2, 0x0c, 0x13, msg);
            return;
        }
    } else {
        if (rc == 0xff05) {
            event_log_post(2, 0x0b, 0x13, msg);
            dispatch_fail();
            return;
        }
    }

    switch (rc) {
    case 0xff04:
        if (periph_msg_transmit((void **)&reply) != 0xff00) {
            event_log_post(2, 5, 0x13, msg);
            dispatch_fail();
        }
        break;
    case 0xff05:
        break;
    case 0xff06:
        if (desc_state_invalid()) {
            event_log_post(2, 0x12, 0x13, msg);
            dispatch_fail();
            return;
        }
        card_active_family = msg[0];
        task_signal(TASK_PERIPH_CMD_RESULT, 1);
        break;
    case 0xff07:
        if (desc_state_invalid()) {
            event_log_post(2, 0x13, 0x13, msg);
            dispatch_fail();
        }
        break;
    case 0xff08:
        if (!desc_state_invalid()) {
            event_log_post(2, 2, 0x13, msg);
            dispatch_fail();
            return;
        }
        periph_msg_pool_release_others(0);
        apdu_slotd_handler_call();
        if (!desc_state_invalid())   /* 2.11 ran two more APDU steps here; 2.12 leaves either way */
            break;
        break;
    case 0xff03:
        dispatch_fail();
        break;
    default:
        if (reply->len > 0xf3) {
            event_log_post(2, 0x11, 0x13, msg);
            dispatch_fail();
            return;
        }
        reply->src = desc_state_lookup();
        reply->dst = id;
        reply->type = 1;
        /* tail = (uint16_t *)(reply->data + reply->len).  The ROM holds the base in DE and reloads
         * the frame pointer into HL for the length (ex de,hl; ld l,(ix-7); ...); SC180 1.60d instead
         * forms the length address in DE (ld e,(ix-7); ...; inc de; ex de,hl) for every C spelling of
         * this sum (same divergence as bank_6c card_cmd_handler), so the sum is written with _asm. */
        tail = (uint16_t *)_asm(_HL = reply->data, "\tex\tde,hl", "\tld\tl,(ix-7)", "\tld\th,(ix-6)",
                                "\tinc\thl", "\tinc\thl", "\tinc\thl",
                                "\tld\ta,(hl)", "\tinc\thl", "\tld\th,(hl)", "\tld\tl,a", "\tadd\thl,de", _HL);
        *tail = swap_byte_pair(rc);
        reply->len += 2;
        if (periph_msg_transmit((void **)&reply) != 0xff00) {
            event_log_post(2, 5, 0x13, msg);
            dispatch_fail();
        }
        break;
    }
}

/* peripheral_cmd_result_handler: a peripheral routine between periph routines -- the ROM places it here (link order kept) */

int peripheral_cmd_result_handler(int unused)
{
    if (card_active_family != PERIPH_FAMILY_NONE) {
    switch (card_active_family) {
    case 3:  periph_ep3_result_noop(); break;
    case 4:  periph_ep4_result_noop(); break;
    case 5:  periph_ep5_result_noop(); break;
    case 6:  periph_ep6_result_noop(); break;
    case 7:  periph_ep7_result_noop(); break;
    case 8:  card_op_complete(); break;
    case 9:  periph_ep9_result_noop(); break;
    case 12: periph_ep12_result_noop(); break;
    default: event_log_post(2, 0x10, 1, &card_active_family); break;
    }
    }
    return 0;
}

void periph_subsys_init_mode0(void)
{
    periph_slot_table_reset();
    periph_ep3_init_mode0_noop(); periph_ep4_init_mode0_noop(); nv_store_init_far(); periph_ep6_init_mode0_noop();
    periph_ep7_init_mode0_noop(); card_op_reset_prog_ticks_1(); pchan_mgr_init_mode0(); periph_ep12_init_mode0_noop();
}

void periph_subsys_init_mode1(void)
{
    periph_slot_table_reset();
    periph_ep3_init_mode1_noop(); periph_ep4_init_mode1_noop(); nv_store_init_recover(); periph_ep6_init_mode1_noop();
    periph_ep7_init_mode1_noop(); card_op_reset_bitpos(); pchan_mgr_init_mode1(); periph_ep12_init_mode1_noop();
}

void periph_subsys_init_mode2(void)
{
    periph_slot_table_reset();
    periph_ep3_init_mode2_noop(); periph_ep4_init_mode2_noop(); periph_ep5_init_mode2_noop(); periph_ep6_init_mode2_noop();
    periph_ep7_init_mode2_noop(); card_op_reset_wrapper(); pchan_mgr_init_mode2(); periph_ep10_init_mode2_noop();
    periph_ep12_init_mode2_noop();
    task_evt_clear_locked(TASK_PERIPH_CMD_RESULT);
    task_clear_flags(TASK_PERIPH_CMD_RESULT, 1);
    task_clear_flags(TASK_PERIPH_CMD_RESULT, 2);
    task_clear_flags(TASK_PERIPH_CMD_RESULT, 3);
    task_clear_flags(TASK_PERIPH_CMD_RESULT, 4);
}
