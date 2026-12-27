/* CFGDEF.C -- Config default constants and ROM const accessors.
 * 3 C function(s), 1 assembly routine(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint8_t config_validate();
extern void eeprom_read_words();
extern uint8_t config_sel_count_validate(void);
extern uint8_t config_sel_index_lt4(uint8_t a);

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "NCCRECS.H"
#include "DT6.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CFGDEF.H"
#include "CFGEEP.H"
#include "EEPCFGRW.H"
#include "HWBOOT.H"
#include "KIPC.H"
/* prototypes from CFGSEL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void config_apply_default_sel(void);
extern void config_sel_init_b(void);

/* ---- functions this module calls ---- */

extern uint8_t  rtc_epoch_to_datetime();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void write_pair_21_43_stub(uint8_t *p);
int16_t config_load(void);
void boot_stage_flags_raise(void);

#include <STRING.H>

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* b06_cfg_default_7212 @ 06:6753-67c8: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b06_cfg_default_7212[117] = {
    0xc4, 0xa5, 0x02, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x12, 0x34, 0x56, 0x78, 0x89, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x61, 0x38, 0x20, 0x56, 0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x15, 0x19, 0x64, 0x52, 0x31, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* rom_const_7287 @ 06:67c8-67c9: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t rom_const_7287 = 0x43;
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b06_cfg_default_7288 @ 06:67c9-67cf: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b06_cfg_default_7288[6] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* rom_const_728e @ 06:67cf-67d0: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t rom_const_728e = 0x21;
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b06_cfg_default_728f @ 06:67d0-67ef: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b06_cfg_default_728f[31] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x3b, 0x5a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* cfg_default_byte3_get (06:67ef): ROM: 06:72ae (was b06_gap_72ae) -- hand assembly, ASM\CFGDEF.ASI */
#asm
	.cseg
	.include	"ASM\CFGDEF.ASI"
#endasm

void write_pair_21_43_stub(uint8_t *p)
{
    p[0] = rom_const_728e;
    p[1] = rom_const_7287;
}

int16_t config_load(void)
{
    int i;
    ring_flags.b.lo |= 8;
    if (sram_integrity_check_flags())
        boot_warm_init();
    else {
        for (i = 0; i < 8; i++) {
            if ((craft_status_bytes.raw[i] &= 0x7f))
                ui_cardslot_flags.b.ncc_call_req_flags |= 4;
        }
    }
    boot_stage_flags_raise();
    /* 9857 bit7 = fault event 23 (RAM defective; public Nortel alarm table label), made sticky here */
    if (terminal_cond == 5 || (terminal_status & 0x80)) {
        terminal_status |= 0x80;
        if ((ui_cardslot_flags.b.lo & 0x40) && !(term_fault_word_b.b.craft_change_flags & 8)) {
            craft_install_param.w = 0;
            if (config_block_rw(&craft_install_param, 0x18, 2) == 0)
                term_fault_word_b.b.craft_change_flags |= 0x800;
        }
        return 0;
    }
    if (ui_cardslot_flags.b.lo & 0x10) {
        term_fault_word_b.b.lo |= 2;
        ui_cardslot_flags.b.ncc_call_req_flags |= 0x14;
        craft_status_flags_9845 |= 8;
    }
    if (terminal_cond >= 6)
        ui_cardslot_flags.b.ncc_call_req_flags |= 0x10;
    ui_cardslot_flags.w &= 0xff6f;
    if (!(term_fault_word_b.b.craft_change_flags & 8)) {
        if (ui_cardslot_flags.b.lo & 0x40) {
            if (config_block_rw(&config_image, 0, 0x9c) == 0)
                term_fault_word_b.b.craft_change_flags |= 0x800;
        } else
            eeprom_read_words(&config_image, 0x9c);
        if (!config_validate()) {
            memcpy(&config_image, b06_cfg_default_7212, 0x9c);
            if (config_block_rw(&config_image, 0, 0x9c) == 0)
                term_fault_word_b.b.craft_change_flags |= 0x800;
        } else {
            if (!config_sel_count_validate()) {
                config_apply_default_sel();
                config_sel_init_b();
                if (config_block_rw(&config_image, 0, 0x9c) == 0)
                    term_fault_word_b.b.craft_change_flags |= 0x800;
            }
        }
    } else {
        if (!config_sel_count_validate())
            config_apply_default_sel();
    }
    if (!config_sel_index_lt4(config_sel_msg_current))
        config_sel_init_b();
    ring_flags.b.lo |= 2;
    if (config_image.sig2 != 0x1f2e) {
        term_fault_word_b.b.craft_change_flags |= 4;
        ui_cardslot_flags.b.ncc_call_req_flags |= 0x10;
    } else
        term_fault_word_b.b.craft_change_flags &= 0xfb;
    event_flag_tables_update(0, 3, 1);
    event_flag_tables_update(1, 7, 1);
    event_flag_tables_update(2, 0, 1);
    event_flag_tables_update(3, 0x37, 1);
    event_flag_tables_update(4, 0xd8, 1);
    ((uint8_t *)&boot_state_tab_master)[7] |= 1;
    input_status_b4c2 |= 1;
    rtc_epoch_convert_status = rtc_epoch_to_datetime((uint32_t *)&dl_schedule_timer_arg, (struct dt6 *)rtc_date_time_bytes.raw);
    if (ui_cardslot_flags.b.lo & 8) {
        craft_op_answer_flags.b.lo |= 0x20;
        ui_cardslot_flags.b.ncc_call_req_flags |= 0x10;
    }
    if (hw_input_sense(0))
        ui_cardslot_flags.b.lo |= 8;
    if (!(ui_cardslot_flags.b.lo & 8))
        ncc_dla_state_flags.b.craft_call_mode_flags |= 0x40;
    task_set_flags_cur(1, 0x320);
    if (terminal_cond == 1)
        ui_cardslot_flags.b.lo &= 0xfe;
    return 0;
}

void boot_stage_flags_raise(void)
{
    switch (boot_stage) {
    case 0x10:
        ui_cardslot_flags.b.ncc_call_req_flags |= 4;
        craft_status_flags_9845 |= 0x10;
        break;
    }
}
