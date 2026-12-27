/* HWP40B3.C -- Port 40 bit3 clear.
 * 5 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "BUFRING.H"
#include "KTIME.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "SPCITC.H"
#include "UISLOT.H"

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- functions this module calls ---- */
extern void __ei_keep(void);

/* ---- functions defined in this module ---- */
void speech_phrase_strobe(void);
void p40_clear_bit3(void);
void ui_msg_request_4_a0(void);
void msg_table_expand_entry(uint16_t idx);
void msg_table_select_and_expand(uint16_t idx);

void speech_phrase_strobe(void)
{
    msg_table_out_ptr.w = 0x9142;
    irq_disable();
    io_port_store_byte(0x40, (uint8_t)(port40_out_shadow & 0xf7));
    io_port_store_byte(0x42, eeprom_ctrl_shadow =
                 (uint8_t)((eeprom_ctrl_shadow & 0xf0) | (speech_port40_latch_lo & 0x0f)));
    io_port_store_byte(0x40, port40_out_shadow |= 0x08);
    io_port_store_byte(0x61, speech_port40_latch_b);
    __ei_keep();
    itc_enable_int0();
}

void p40_clear_bit3(void)
{
    itc_disable_int0();
    irq_disable();
    io_port_store_byte(0x40, port40_out_shadow &= 0xf7);
    crit_exit_keep_ix();
}

void ui_msg_request_4_a0(void) { ui_msg_request(4, 0xa0); }

void msg_table_expand_entry(uint16_t idx)
{
    uint8_t *p;
    uint8_t *q;

    p = (uint8_t *)((idx << 1) + msg_table_base_ptr);
    do {
        if (*p & 0x40) {
            switch (p[1]) {
            case 0:
                if (tariff_ctx.d != 0xff && tariff_ctx.d != 0) {
                    if (tariff_ctx.d == 1)
                        msg_table_expand_entry(0x37);
                    else
                        msg_table_expand_entry(0x39);
                }
                break;
            case 1:
                if (tariff_ctx.d != 0xff && tariff_ctx.d != 0) {
                    if (tariff_ctx.d == 1)
                        msg_table_expand_entry(0x37);
                    else
                        msg_table_expand_entry(0x3c);
                }
                break;
            case 2:
            case 3:
                if (p[1] == 3)
                    msg_table_expand_ptr = (int32_t *)&call_charge_step_acc;
                else
                    msg_table_expand_ptr = (int32_t *)&call_credit_snapshot;
                if (*msg_table_expand_ptr >= 0x8fc) {
                    msg_table_default_entry = 0x898;
                    msg_table_expand_ptr = &msg_table_default_entry;
                    error_report(0x52);
                    error_report(0x3031);
                }
                if (*msg_table_expand_ptr < 100) {
                    msg_table_expand_entry(0x2d);
                    break;
                }
                if (*msg_table_expand_ptr == 100) {
                    msg_table_expand_entry(0x2f);
                    break;
                }
                if (*msg_table_expand_ptr < 200) {
                    msg_table_expand_entry(0x30);
                    break;
                }
                q = (uint8_t *)((*(uint8_t *)(msg_char_map + (int)(*msg_table_expand_ptr / 100))) * 2 + msg_table_base_ptr);
                *msg_table_out_ptr.p = *q & 0xdf;
                msg_table_out_ptr.p[1] = q[1];
                msg_table_out_ptr.p += 2;
                if (*msg_table_expand_ptr % 100)
                    msg_table_expand_entry(0x34);
                else
                    msg_table_expand_entry(0x33);
                break;
            case 4:
                q = (uint8_t *)(msg_char_map[tariff_ctx.d] * 2 + msg_table_base_ptr);
                if (tariff_ctx.d >= 0x17) {
                    q = (uint8_t *)((msg_char_map[22]) * 2 + msg_table_base_ptr);
                    error_report(0x52);
                    error_report(0x3031);
                }
                *msg_table_out_ptr.p = *q & 0xdf;
                msg_table_out_ptr.p[1] = q[1];
                msg_table_out_ptr.p += 2;
                break;
            case 5:
                q = (uint8_t *)((((int)(*msg_table_expand_ptr % 100)) / 5 + 0x50) * 2 + msg_table_base_ptr);
                *msg_table_out_ptr.p = *q & 0xdf;
                msg_table_out_ptr.p[1] = q[1];
                msg_table_out_ptr.p += 2;
                break;
            default:
                error_report(0x52);
                error_report(0x2030);
                return;
            }
        } else {
            *msg_table_out_ptr.p = *p & 0xdf;
            msg_table_out_ptr.p[1] = p[1];
            msg_table_out_ptr.p += 2;
        }
    } while ((*((p += 2) - 2) & 0x20) == 0);
}

void msg_table_select_and_expand(uint16_t idx)
{
    msg_table_out_ptr.p = &speech_port40_latch_lo;
    if (idx >= 0xa0) {
        msg_table_base_ptr = (uint16_t)msg_pair_tab_dflt;
        idx -= 0xa0;
    } else {
        switch (config_sel_msg_current) {
        case 0: msg_table_base_ptr = (uint16_t)msg_pair_tab_0; break;
        case 1: msg_table_base_ptr = (uint16_t)msg_pair_tab_1; break;
        case 2: msg_table_base_ptr = (uint16_t)msg_pair_tab_2; break;
        case 3: msg_table_base_ptr = (uint16_t)msg_pair_tab_3; break;
        }
    }
    msg_table_expand_entry(idx);
    *(msg_table_out_ptr.p -= 2) |= 0x20;
}
