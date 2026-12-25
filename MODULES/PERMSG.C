/* PERMSG.C -- Peripheral message pool, slot release/transmit, byte-pair swaps, subsystem init modes. ROM object (pinned, one object); mixed by the original, not split.
 * Window 3c, logical 742A-7FED; 13 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct desc_handle;
extern uint8_t desc_lookup_valid_restamp(uint8_t cls, struct desc_handle *h);
extern void dispatch_fail();
extern uint8_t desc_state_invalid();
extern uint16_t card_route_filter_and_defer();
extern void card_op_state_clr_alt_far_a();
extern void card_op_state_clear_alt();
extern void card_op_state_clr_alt_far_b();
extern void card_op_state_reset_ready();
extern void card_op_reset_bitpos_b6f();
extern void card_op_state_reset_wrapper();
extern void card_op_state_clear_far_a();
extern void card_op_state_clear();
extern void card_op_state_clear_far_b();
extern void periph_stub_noop_0();
extern void desc_vtbl_stub_ret_5001();
extern void desc_vtbl_stub_ret_5002();
extern void bank78_stub_ret_6131();
extern void bank78_stub_ret_6132();
extern void bank78_stub_ret_6133();
extern void nv_store_init_far(void);
extern void nv_store_init_recover(void);
extern void desc_vtbl_stub_ret_5013();
extern void desc_vtbl_stub_ret_5015();
extern void desc_vtbl_stub_ret_5016();
extern void desc_vtbl_stub_ret_5017();
extern void desc_vtbl_stub_ret_5027();
extern void desc_vtbl_stub_ret_5028();
extern void desc_vtbl_stub_ret_5029();
extern void card_op_reset_prog_ticks_1();
extern void card_op_reset_bitpos();
extern void card_op_reset_wrapper();
extern void pchan_mgr_init_mode0();
extern void pchan_mgr_init_mode1();
extern void pchan_mgr_init_mode2();
extern void desc_vtbl_stub_ret_503a();
extern void desc_vtbl_stub_ret_503b();
extern void desc_vtbl_stub_ret_503c();
extern void desc_vtbl_stub_ret_504c();
extern void desc_vtbl_stub_ret_504d();
extern void desc_vtbl_stub_ret_504e();
extern void desc_vtbl_stub_ret_5050();
extern void desc_vtbl_stub_ret_5051();
extern void desc_vtbl_stub_ret_5052();
extern void desc_vtbl_stub_ret_5054();
extern void desc_vtbl_stub_ret_5055();
extern void desc_vtbl_stub_ret_5056();
extern uint8_t desc_state_lookup();
extern uint16_t card_cmd_dispatch_f0_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t dev1_card_cmd(uint8_t *msg, uint8_t *reply);
extern uint16_t card_req_handler_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t desc_vtbl_stub_ff03_5003_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t apdu_op_ret_0_stub_a_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t nv_cmd_dispatch_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t desc_vtbl_stub_ff03_5018_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t desc_vtbl_stub_ff03_502a_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t card_cmd_handler();
extern uint16_t pchan_mgr_endpoint_handler_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t desc_vtbl_stub_ff03_503d_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t apdu_op_ret_bad_arg_stub_b_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t apdu_cmd_dispatch_by_type_alt(uint8_t *msg, uint8_t *reply);
extern uint16_t apdu_op_ret_bad_arg_stub_a_alt(uint8_t *msg, uint8_t *reply);
extern void ret_stub_b5d_78a9();
extern void card_op_complete();
extern void card_op_nop_ret();
extern void desc_vtbl_stub_ret_5011();
extern void desc_vtbl_stub_ret_5012();
extern void desc_vtbl_stub_ret_5014();
extern void desc_vtbl_stub_ret_5026();
extern void desc_vtbl_stub_ret_5038();
extern void card_op_poll();
extern void desc_vtbl_stub_ret_5039();
extern void desc_vtbl_stub_ret_504b();
extern void desc_vtbl_stub_ret_504f();
extern void desc_vtbl_stub_ret_5053();
extern void desc_vtbl_stub_ret_5057();
extern void apdu_slotd_handler_call();
extern void bank78_stub_ret_6144();
extern void bank78_stub_ret_6153();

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
#include "DT6.H"
#include "DIALTYPE.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "PERIPH.H"
#include "CDR.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"





#include "CPUZ180.H"
#include "APDTAB.H"
#include "CDRSUM.H"
#include "CRDBITS.H"
#include "CRDOP5D.H"
#include "CRDOP6C.H"
#include "CRDOP6F.H"
#include "CRDOPRST.H"
#include "DSCPOOL.H"
#include "DSCVTBL.H"
#include "KIPC.H"
#include "PCHOPTHK.H"
#include "PERMSG.H"
#include "STBRET78.H"
#include "TRCRING.H"












#undef SUB






























/* ---- functions this module calls ---- */

extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void desc_pool_release_alt(uint8_t ep, void *desc);
extern void event_log_post_alt(uint8_t code, uint8_t subcode, uint16_t payload_len, const void *payload);
extern uint16_t swap_byte_pair_alt(uint16_t v);
extern void task_clear_flags_alt(uint16_t a, uint16_t b);
extern void task_evt_clear_locked_alt(uint16_t a);

/* ---- functions defined in this module ---- */
void periph_slot_table_reset(void);
void periph_msg_pool_release_others(const uint8_t *msg);
uint16_t swap_byte_pair(struct byte_pair v);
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

void periph_slot_table_reset(void)
{
    int i;

    card_active_family = 0x0f;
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

uint16_t swap_byte_pair(struct byte_pair v)
{
    uint8_t t;
    t = v.lo;
    v.lo = v.hi;
    v.hi = t;
    return *(uint16_t *)&v;
}

uint32_t swap_two_byte_pairs(uint16_t a, uint16_t b)
{
    uint16_t t = a;

    a = b;
    b = t;
    a = swap_byte_pair_alt(a);
    b = swap_byte_pair_alt(b);
    return *(uint32_t *)&a;
}

void *periph_reply_alloc(uint8_t endpoint)
{
    int i;

    if (endpoint > 0x0e) {
        event_log_post_alt(2, 7, 1, &endpoint);
        return 0;
    }
    for (i = 0; i <= 1; i++) {
        if (periph_msg_pool[i].free != 0) {
            periph_msg_pool[i].free = 0;
            periph_msg_pool[i].data[2] = 6;
            return periph_msg_pool[i].data;
        }
    }
    event_log_post_alt(2, 1, 1, &endpoint);
    return 0;
}

void periph_msg_slot_release(void *msg)
{
    int i;

    for (i = 0; i <= PERIPH_MSG_SLOTS - 1; i++) {
        if ((void *)periph_msg_pool[i].data == msg) {
            if (periph_msg_pool[i].free != 0)
                event_log_post_alt(2, 3, 2, &msg);
            else
                periph_msg_pool[i].free = 1;
            return;
        }
    }
    event_log_post_alt(2, 9, 2, &msg);
}

void periph_msg_release_payload_desc(uint8_t *msg)
{
    if (msg[2] == 4)
        desc_pool_release_alt(0x0e, msg + 10);
    else if (msg[2] == 5)
        desc_pool_release_alt(0x0e, msg + 5);
    periph_msg_slot_release(msg);
}

uint16_t periph_msg_transmit(void **msgp)
{
    uint8_t *msg = (uint8_t *)*msgp;
    uint16_t r;

    *msgp = 0;
    if (msg == 0) {
        event_log_post_alt(2, 10, 0, 0);
        return 0xff03;
    }
    if (msg[2] == 4) {
        if (!desc_lookup_valid_restamp(0x0e, msg + 10)) {
            event_log_post_alt(2, 0x0f, 0x13, msg);
            return 0xff03;
        }
    } else if (msg[2] == 5) {
        if (!desc_lookup_valid_restamp(0x0e, msg + 5)) {
            event_log_post_alt(2, 0x0f, 0x13, msg);
            return 0xff03;
        }
    }

    if (msg[0] == 0x0e || msg[0] > 0x0e) {                        /* asm: ==0xe or >0xd, i.e. >= 0xe */
        event_log_post_alt(2, 6, 0x13, msg);
        periph_msg_release_payload_desc(msg);
        return 0xff03;
    }
    if (msg[1] == 0x0e || msg[1] > 0x0e) {
        event_log_post_alt(2, 8, 0x13, msg);
        periph_msg_release_payload_desc(msg);
        return 0xff03;
    }
    if (*(uint16_t *)(msg + 1 + 1 + 1) > 0xf5) {
        event_log_post_alt(2, 0x0d, 0x13, msg);
        periph_msg_release_payload_desc(msg);
        return 0xff03;
    }

    r = card_route_filter_and_defer(msg);
    if (r == 0xff00) {
        periph_msg_tx_accepted_flag = 1;
        periph_msg_pool_release_others(msg);
        if (card_active_family != 0x0f) {
            card_active_family = 0x0f;
            task_evt_clear_locked(0x22);
            task_clear_flags(0x22, 1);
            task_clear_flags(0x22, 2);
            task_clear_flags(0x22, 3);
            task_clear_flags(0x22, 4);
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
            event_log_post_alt(2, 0x0e, 0x13, msg);
            dispatch_fail();
            return;
        }
    } else if (msg[2] == 5) {
        if (!desc_lookup_valid_restamp(msg[0], msg + 5)) {
            event_log_post_alt(2, 0x0e, 0x13, msg);
            dispatch_fail();
            return;
        }
    }

    reply = periph_reply_alloc(msg[0]);
    if (reply == 0) {
        event_log_post_alt(2, 4, 0x13, msg);
        dispatch_fail();
        return;
    }
    reply->type = 6;
    reply->len = 0;
    periph_msg_tx_accepted_flag = 0;

    switch (msg[0]) {
    case 0:  rc = card_cmd_dispatch_f0_alt(msg, (uint8_t *)reply); break;
    case 1:  rc = dev1_card_cmd(msg, (uint8_t *)reply); break;
    case 2:  rc = card_req_handler_alt(msg, (uint8_t *)reply); break;
    case 3:  rc = desc_vtbl_stub_ff03_5003_alt(msg, (uint8_t *)reply); break;
    case 4:  rc = apdu_op_ret_0_stub_a_alt(msg, (uint8_t *)reply); break;
    case 5:  rc = nv_cmd_dispatch_alt(msg, (uint8_t *)reply); break;
    case 6:  rc = desc_vtbl_stub_ff03_5018_alt(msg, (uint8_t *)reply); break;
    case 7:  rc = desc_vtbl_stub_ff03_502a_alt(msg, (uint8_t *)reply); break;
    case 8:  rc = card_cmd_handler(msg, (uint8_t *)reply); break;
    case 9:  rc = pchan_mgr_endpoint_handler_alt(msg, (uint8_t *)reply); break;
    case 10: rc = desc_vtbl_stub_ff03_503d_alt(msg, (uint8_t *)reply); break;
    case 11: rc = apdu_op_ret_bad_arg_stub_b_alt(msg, (uint8_t *)reply); break;
    case 12: rc = apdu_cmd_dispatch_by_type_alt(msg, (uint8_t *)reply); break;
    case 13: rc = apdu_op_ret_bad_arg_stub_a_alt(msg, (uint8_t *)reply); break;
    default:
        event_log_post_alt(2, 0x10, 0x13, msg);
        dispatch_fail();
        return;
    }

    if (periph_msg_tx_accepted_flag) {
        if (rc != 0xff05) {
            event_log_post_alt(2, 0x0c, 0x13, msg);
            return;
        }
    } else {
        if (rc == 0xff05) {
            event_log_post_alt(2, 0x0b, 0x13, msg);
            dispatch_fail();
            return;
        }
    }

    switch (rc) {
    case 0xff04:
        if (periph_msg_transmit((void **)&reply) != 0xff00) {
            event_log_post_alt(2, 5, 0x13, msg);
            dispatch_fail();
        }
        break;
    case 0xff05:
        break;
    case 0xff06:
        if (desc_state_invalid()) {
            event_log_post_alt(2, 0x12, 0x13, msg);
            dispatch_fail();
            return;
        }
        card_active_family = msg[0];
        task_signal(0x22, 1);
        break;
    case 0xff07:
        if (desc_state_invalid()) {
            event_log_post_alt(2, 0x13, 0x13, msg);
            dispatch_fail();
        }
        break;
    case 0xff08:
        if (!desc_state_invalid()) {
            event_log_post_alt(2, 2, 0x13, msg);
            dispatch_fail();
            return;
        }
        periph_msg_pool_release_others(0);
        apdu_slotd_handler_call();
        if (desc_state_invalid()) {
            bank78_stub_ret_6144();
            if (desc_state_invalid())
                bank78_stub_ret_6153();
        }
        break;
    case 0xff03:
        dispatch_fail();
        break;
    default:
        if (reply->len > 0xf3) {
            event_log_post_alt(2, 0x11, 0x13, msg);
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
        *tail = swap_byte_pair_alt(rc);
        reply->len += 2;
        if (periph_msg_transmit((void **)&reply) != 0xff00) {
            event_log_post_alt(2, 5, 0x13, msg);
            dispatch_fail();
        }
        break;
    }
}

/* peripheral_cmd_result_handler: a peripheral routine between periph routines -- the ROM places it here (link order kept) */

int peripheral_cmd_result_handler(int unused)
{
    if (card_active_family != 0x0f) {
    switch (card_active_family) {
    case 0:  ret_stub_b5d_78a9(); break;
    case 1:  card_op_complete(); break;
    case 2:  card_op_nop_ret(); break;
    case 3:  desc_vtbl_stub_ret_5011(); break;
    case 4:  desc_vtbl_stub_ret_5012(); break;
    case 5:  desc_vtbl_stub_ret_5014(); break;
    case 6:  desc_vtbl_stub_ret_5026(); break;
    case 7:  desc_vtbl_stub_ret_5038(); break;
    case 8:  card_op_poll(); break;
    case 9:  desc_vtbl_stub_ret_5039(); break;
    case 10: desc_vtbl_stub_ret_504b(); break;
    case 11: desc_vtbl_stub_ret_504f(); break;
    case 12: desc_vtbl_stub_ret_5053(); break;
    case 13: desc_vtbl_stub_ret_5057(); break;
    default: event_log_post_alt(2, 0x10, 1, &card_active_family); break;
    }
    }
    return 0;
}

void periph_subsys_init_mode0(void)
{
    periph_slot_table_reset();
    card_op_state_clr_alt_far_a(); card_op_state_reset_ready(); card_op_state_clear_far_a(); periph_stub_noop_0(); bank78_stub_ret_6131();
    nv_store_init_far(); desc_vtbl_stub_ret_5015(); desc_vtbl_stub_ret_5027(); card_op_reset_prog_ticks_1(); pchan_mgr_init_mode0();
    desc_vtbl_stub_ret_503a(); desc_vtbl_stub_ret_504c(); desc_vtbl_stub_ret_5050(); desc_vtbl_stub_ret_5054();
}

void periph_subsys_init_mode1(void)
{
    periph_slot_table_reset();
    card_op_state_clear_alt(); card_op_reset_bitpos_b6f(); card_op_state_clear(); desc_vtbl_stub_ret_5001();
    bank78_stub_ret_6132(); nv_store_init_recover(); desc_vtbl_stub_ret_5016(); desc_vtbl_stub_ret_5028(); card_op_reset_bitpos(); pchan_mgr_init_mode1();
    desc_vtbl_stub_ret_503b(); desc_vtbl_stub_ret_504d(); desc_vtbl_stub_ret_5051(); desc_vtbl_stub_ret_5055();
}

void periph_subsys_init_mode2(void)
{
    periph_slot_table_reset();
    card_op_state_clr_alt_far_b(); card_op_state_reset_wrapper(); card_op_state_clear_far_b(); desc_vtbl_stub_ret_5002();
    bank78_stub_ret_6133(); desc_vtbl_stub_ret_5013(); desc_vtbl_stub_ret_5017(); desc_vtbl_stub_ret_5029(); card_op_reset_wrapper(); pchan_mgr_init_mode2();
    desc_vtbl_stub_ret_503c(); desc_vtbl_stub_ret_504e(); desc_vtbl_stub_ret_5052(); desc_vtbl_stub_ret_5056();
    task_evt_clear_locked_alt(0x22);
    task_clear_flags_alt(0x22, 1);
    task_clear_flags_alt(0x22, 2);
    task_clear_flags_alt(0x22, 3);
    task_clear_flags_alt(0x22, 4);
}
