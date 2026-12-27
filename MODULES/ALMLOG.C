/* ALMLOG.C -- Idle notice, dial confirm, call messages, alarm log (CRC, slots, list) and auto dial.
 * 39 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "DT6.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "ALMLOG.H"
#include "AUXSTAGE.H"
#include "CALCDRPF.H"
#include "CALDIAL.H"
#include "CALMSG.H"
#include "CALSTATE.H"
#include "DIAALT.H"
#include "DIANUM.H"
#include "KIPC.H"
#include "RATMSG.H"
#include "SIONCC1.H"
#include "TBLCOPY.H"
#include "UIDISP.H"
#include "UIMODE.H"
#include "UTLCONV.H"
#include "VFDDRV.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern void call_dial_reset_decode(void);
extern void context_push(uint16_t a, uint16_t b, uint16_t c);
extern void periph_txq_put_char(uint16_t ch);
extern uint8_t rtc_epoch_to_datetime(const uint32_t *epoch, struct dt6 *dt);
extern uint8_t timer_slot_start(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint32_t *f);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void idle_notice_stop(void);
void idle_notice_start(void);
uint8_t idle_notice_key(uint8_t key);
void idle_notice_tick(void);
uint8_t call_dial_confirm_route_check(void);
void call_dial_confirm_enter(void);
void call_dial_route_start(uint8_t coin);
uint8_t call_dial_confirm_check(void);
void call_msg_display_poll(void);
void call_msg_entry_advance_timed(void);
uint8_t call_msg_entry_find_type2(void);
uint8_t text_last_nonblank_pos(uint8_t *s);
void far_crc16_accum(int n, uint16_t off, uint16_t *crc, uint16_t sel);
uint16_t alarm_log_crc(void);
uint8_t alarm_log_crc_ok(void);
void alarm_log_crc_store(void);
void alarm_log_status_sync(void);
uint8_t alarm_log_status_get(void);
uint8_t alarm_log_count_get(void);
void alarm_log_count_set(uint8_t n);
uint8_t alarm_log_wr_idx_get(void);
void alarm_log_wr_idx_set(uint8_t n);
void alarm_log_clear(void);
void alarm_log_add(uint8_t ev);
uint8_t alarm_log_first(void);
uint8_t alarm_log_last_slot(void);
uint8_t alarm_log_next(uint8_t idx);
uint8_t alarm_log_prev(uint8_t idx);
uint8_t alarm_log_slot_of(uint8_t idx);
void alarm_show_entry(uint8_t idx);
void alarm_list_open(void);
uint8_t call_mode_sel_valid(void);
void call_answer_open_by_mode(void);
void call_dial_end_codes_post(void);
uint8_t call_route_auto_entry(void);
void call_route_auto_entry_load(uint8_t e);
void call_auto_dial_enter(void);
void call_auto_dial_digits_load(void);
void call_state_auto_dial_hdlr(void);

void idle_notice_stop(void)
{
    idle_notice_state = 0;
    dla_handoff_flags &= 0xf7;
}

void idle_notice_start(void)
{
    if (periph_txq_option_flags & 0x20) {
        idle_notice_state = 2;
        dla_handoff_flags |= 8;
        idle_notice_countdown = 4;
    }
}

uint8_t idle_notice_key(uint8_t key)
{
    uint8_t r = 0;
    if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) && !(ui_cardslot_flags.b.lo & 8)
        && !(dla_handoff_flags & 0x15) && (dla_handoff_flags & 8)
        && (((ram_u8_9804 == 0 || ram_u8_9804 == 0x40) && key == 0x0b) || ram_u8_9804 == 0x30)) {
        if (ram_u8_9804 == 0 || ram_u8_9804 == 0x40) {
            ram_u8_9804 = 0x30;
            idle_notice_state = 2;
            idle_notice_countdown = 4;
        }
        switch (idle_notice_state) {
        case 1:
        case 2:
            if (key == 0x0b) {
                rate_msg_stop();
                ui_lang_msg_timer_update(0);
                ui_state_set_ex(0xb2, 0);
                idle_notice_countdown = 4;
                idle_notice_state = 3;
            }
            r = 1;
            break;
        case 3:
            if (key == 0x0b) {
                ui_state_set_ex(0xb3, 0);
                idle_notice_countdown = 4;
                idle_notice_state = 7;
            } else if (key == 0x0c) {
                ui_state_set_ex(0xb4, 0);
                idle_notice_countdown = 4;
                idle_notice_state = 4;
            }
            r = 1;
            break;
        }
    }
    return r;
}

void idle_notice_tick(void)
{
    if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) && !(ui_cardslot_flags.b.lo & 8)
        && !(dla_handoff_flags & 0x15) && (dla_handoff_flags & 8)
        && (ram_u8_9804 == 0 || ram_u8_9804 == 0x30)) {
        if (idle_notice_state && idle_notice_countdown > 0)
            idle_notice_countdown--;
        switch (idle_notice_state) {
        case 0:
            break;
        case 2:
            if (idle_notice_countdown == 0) {
                if (ui_mode_phase_request == 1)
                    ui_state_set(0xb1);
                else
                    display_text_line_from_tbl(0, 0xb1);
                idle_notice_countdown = 3;
                idle_notice_state = 1;
            }
            break;
        case 1:
        case 3:
        case 6:
        case 7:
            if (idle_notice_countdown == 0) {
                if (idle_notice_state == 7 || idle_notice_state == 6 || idle_notice_state == 3) {
                    ram_u8_9804 = 0;
                    ui_lang_msg_timer_update(1);
                    if ((coin_escrow_cfg_bits & 1) == config_sel_msg_current)
                        rate_msg_start(1);
                    else
                        vfd_clear_line(1);
                }
                if (ui_mode_phase_request == 1)
                    ui_state_set(0x1d);
                else
                    display_text_line_from_tbl(0, 0);
                idle_notice_countdown = 3;
                idle_notice_state = 2;
            }
            break;
        case 4:
            if (idle_notice_countdown == 0) {
                ui_state_set_ex(0xb5, 0);
                idle_notice_countdown = 4;
                idle_notice_state = 5;
            }
            break;
        case 5:
            if (idle_notice_countdown == 0) {
                ui_state_set_ex(0xb6, 0);
                idle_notice_countdown = 4;
                idle_notice_state = 6;
            }
            break;
        }
    }
}

uint8_t call_dial_confirm_route_check(void)
{
    uint8_t r = 0;
    if (ui_dial_flag0_test())
        ram_u8_9459 &= 0xf0;
    else if ((call_route_hdr.call_state_9445 & 0x0f) == 8 && call_cond_line_flg_bit3_clr())
        r = call_dial_confirm_check();
    else if (call_coin_route_pending && (ram_u8_9459 & 0x0f))
        r = 1;
    return r;
}

void call_dial_confirm_enter(void)
{
    call_state_next_code = call_state;
    ui_screen_id = 3;
    call_state = 0x15;
    periph_txq_put_char(0x2e);
    context_push(0x0f, 0x20, 0);
}

void call_dial_route_start(uint8_t coin)
{
    uint8_t c;
    uint8_t e;
    if (!coin && call_pending_check_mode8())
        call_pending_post();
    else if ((e = call_0d_enable_check()) != 0)
        call_0d_periph_code(e);
    else if ((e = call_route_auto_entry()) != 0)
        call_route_auto_entry_load(e);
    else {
        c = dial_class_select();
        if (c)
            dial_class_resolve_flags(c);
        else
            call_dial_reset_decode();
    }
}

uint8_t call_dial_confirm_check(void)
{
    uint8_t r = 0;
    if (!ui_dial_flag0_test()
        && (!call_coin_route_pending || (rec33_table.rows[coin_class_idx][0x1b] & 1))
        && line_sub != 9) {
        if (call_mode_flags_9464 & 2) {
            if (ram_u8_9459 & 8)
                r = 1;
        } else if ((dial_class_variant == 0 && (ram_u8_9459 & 1)) || (dial_class_variant == 1 && (ram_u8_9459 & 2))
                   || (dial_class_variant == 2 && (ram_u8_9459 & 4)))
            r = 1;
    }
    return r;
}

void call_msg_display_poll(void)
{
    if (event_grp23.w & 0x4000) {
        call_digits_display_loop(call_card_digits_out);
        call_flags_9466 |= 0x10;
        call_msg_digit_buf.call_msg_display_state = 5;
        call_msg_entry_idx = call_msg_entry_find_type2();
        return;
    }
    switch (call_msg_digit_buf.call_msg_display_state) {
    case 0:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        call_msg_display_fsm();
        break;
    }
}

void call_msg_entry_advance_timed(void)
{
    if (((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + call_msg_entry_idx)) & 0x0f) == 0 || call_msg_entry_idx >= 8) {
        task_clear_flags(TASK_CALL_STATE, 1);
        call_dial_end_codes_post();
        dial_valid_flag_9476 = 0;
        call_state = 0x64;
        call_msg_digit_buf.call_msg_display_state = 0;
        return;
    }
    call_msg_len_posted_latch = 0;
    call_msg_digit_buf.call_msg_display_state = 3;
    if ((uint16_t)((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + call_msg_entry_idx)) & 0xf0) >> 4)
        call_dial_restart_reset();
    task_set_flags(TASK_CALL_STATE, 1, ((uint16_t)((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + call_msg_entry_idx)) & 0xf0) >> 4) * 100);
}

uint8_t call_msg_entry_find_type2(void)
{
    uint8_t i = 0;
    while (i < 8) {
        if ((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + i) & 0x0f) == 2)
            break;
        i++;
    }
    return i;
}

/* alarm_list_prompt @ 57:552c-557c: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char alarm_list_prompt[4][20] = {
    "*: see list, #: exit",
    "*:Voir liste#:sortir",
    "*: see list, #: exit",
    "*: see list, #: exit"
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* alarm_last_title @ 57:557c-55cc: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char alarm_last_title[4][20] = {
    "Last alarm:         ",
    "Alarme actuelle:    ",
    "Last alarm:         ",
    "Last alarm:         "
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* alarm_clear_text @ 57:55cc-561c: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char alarm_clear_text[4][20] = {
    "   Alarms clear     ",
    "Appareil en service ",
    "S: Alarms clear     ",
    "J: Alarms clear     "
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* alarm_event_names @ 57:561c-624c: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char alarm_event_names[4][39][20] = {
    {
        "0:Handset discont.  ",
        "1:Tel not respond   ",
        "2:SAM not respond   ",
        "3:EPM locked        ",
        "4:EPM expired       ",
        "5:SAM EPM limit     ",
        "6:Primary NCC dead  ",
        "7:Telephony comm    ",
        "8:Power failure     ",
        "9:VFD not responding",
        "10:Voice not rspond ",
        "11:Coll. not respond",
        "12:Card reader block",
        "13:Missing reqd tabl",
        "14:DJack port block ",
        "15:Fatal err reboot ",
        "16:Bad CDR checksum ",
        "17:stats checksum   ",
        "18:Bad tbl checksum ",
        "19:Other checksums  ",
        "20:CDR list full    ",
        "21:Bad EEPROM       ",
        "22:Memory corruption",
        "23:Bab RAM memory   ",
        "24:Cover opened     ",
        "25:Key stuck        ",
        "26:PC comm disrupted",
        "27:Cashbox threshold",
        "28:Cashbox opened   ",
        "29:Cashbox removed  ",
        "30:Cashbox full     ",
        "31:Coin val jam     ",
        "32:Escrow jam       ",
        "33:Coin hardware jam",
        "34:CO line check    ",
        "35:Dialog failure   ",
        "36:Upl dlog failure ",
        "37:   UNDEFINED     ",
        "38:Code dload fail  "
    },
    {
        "0:Combin\246 d\246fectueux",
        "1:Carte t\246l\246p. d\246f. ",
        "2:SAM ne r\246pond pas ",
        "3:Module EPM barr\246  ",
        "4:Module EPM expir\246 ",
        "5:Capa.SAM EPM plein",
        "6:No NCC princ. d\246f.",
        "7:Comm ordi-T\246l d\246f.",
        "8:Perte de courant  ",
        "9:\246cran d\246fectueux  ",
        "10:Voix synth. d\246f. ",
        "11:Serveur coll. d\246f",
        "12:Lect. carte bloq.",
        "13:Table req. manque",
        "14:Prise data bloqu\246",
        "15:D\246marrage ord d\246f",
        "16:Tabul. CDR d\246f.  ",
        "17:Tabul. stats d\246f.",
        "18:Tabul. table d\246f.",
        "19:Autre tabul. d\246f.",
        "20:Liste CDR pleine ",
        "21:EEPROM d\246fectueux",
        "22:Corrupt. m\246moire ",
        "23:M\246moire RAM d\246f. ",
        "24:Boitier sup. ouv.",
        "25:Clavier t\246l. d\246f.",
        "26:Commun. PC bris\246e",
        "27:Seuil $$ atteint ",
        "28:Serrure voute d\246f",
        "29:Boite $$ enlev\246  ",
        "30:Boite $$ pleine  ",
        "31:Validateur bloqu\246",
        "32:Coul. stoc. bloq.",
        "33:Validatuer d\246fec.",
        "34:Perte tonalit\246 CO",
        "35:Dialogue Data d\246f",
        "36:T\246l\246chargem. d\246f.",
        "37:Ind\246fini         ",
        "38:T\246l\246ch. code n-ex"
    },
    {
        "S0:Handset discont. ",
        "S1:Tel not respond  ",
        "S2:SAM not respond  ",
        "S3:EPM locked       ",
        "S4:EPM expired      ",
        "S5:SAM EPM limit    ",
        "S6:Primary NCC dead ",
        "S7:Telephony comm   ",
        "S8:Power failure    ",
        "S9:VFD not respondin",
        "S10:Voice not rspond",
        "S11:Coll. not respon",
        "S12:Card reader bloc",
        "S13:Missing reqd tab",
        "S14:DJack port block",
        "S15:Fatal err reboot",
        "S16:Bad CDR checksum",
        "S17:stats checksum  ",
        "S18:Bad tbl checksum",
        "S19:Other checksums ",
        "S20:CDR list full   ",
        "S21:Bad EEPROM      ",
        "S22:Memory corruptio",
        "S23:Bab RAM memory  ",
        "S24:Cover opened    ",
        "S25:Key stuck       ",
        "S26:PC comm disrupte",
        "S27:Cashbox threshol",
        "S28:Cashbox opened  ",
        "S29:Cashbox removed ",
        "S30:Cashbox full    ",
        "S31:Coin val jam    ",
        "S32:Escrow jam      ",
        "S33:Coin hardware ja",
        "S34:CO line check   ",
        "S35:Dialog failure  ",
        "S36:Upl dlog failure",
        "S37:   UNDEFINED    ",
        "S38:Code dload fail "
    },
    {
        "J0:Handset discont. ",
        "J1:Tel not respond  ",
        "J2:SAM not respond  ",
        "J3:EPM locked       ",
        "J4:EPM expired      ",
        "J5:SAM EPM limit    ",
        "J6:Primary NCC dead ",
        "J7:Telephony comm   ",
        "J8:Power failure    ",
        "J9:VFD not respondin",
        "J10:Voice not rspond",
        "J11:Coll. not respon",
        "J12:Card reader bloc",
        "J13:Missing reqd tab",
        "J14:DJack port block",
        "J15:Fatal err reboot",
        "J16:Bad CDR checksum",
        "J17:stats checksum  ",
        "J18:Bad tbl checksum",
        "J19:Other checksums ",
        "J20:CDR list full   ",
        "J21:Bad EEPROM      ",
        "J22:Memory corruptio",
        "J23:Bab RAM memory  ",
        "J24:Cover opened    ",
        "J25:Key stuck       ",
        "J26:PC comm disrupte",
        "J27:Cashbox threshol",
        "J28:Cashbox opened  ",
        "J29:Cashbox removed ",
        "J30:Cashbox full    ",
        "J31:Coin val jam    ",
        "J32:Escrow jam      ",
        "J33:Coin hardware ja",
        "J34:CO line check   ",
        "J35:Dialog failure  ",
        "J36:Upl dlog failure",
        "J37:   UNDEFINED    ",
        "J38:Code dload fail "
    }
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

uint8_t text_last_nonblank_pos(uint8_t *s)
{
    uint8_t i = 20;
    while (i) {
        if (s[i - 1] != ' ') {
            i--;
            break;
        }
        i--;
    }
    return i;
}

void far_crc16_accum(int n, uint16_t off, uint16_t *crc, uint16_t sel)
{
    uint8_t  buf[100];
    int      chunk = 100;
    uint16_t c;
    uint32_t nearp;
    uint32_t src;

    nearp = NEAR(buf);
    src = phys_ram_base_arr[sel] + off;
    c = *crc;
    while (n) {
        if (chunk > n)
            chunk = n;
        dma_block_copy_farmem(nearp, src, (long)chunk);
        crc16_table_calc_accum(chunk, buf, &c);
        n -= chunk;
        src += (long)chunk;
    }
    *crc = c;
}

uint16_t alarm_log_crc(void)
{
    uint16_t crc = 0;
    far_crc16_accum(3, ALARM_LOG_STATUS, &crc, ALARM_LOG_SEL);
    far_crc16_accum(ALARM_LOG_MAX * 5, ALARM_LOG_RECS, &crc, ALARM_LOG_SEL);
    return crc;
}

uint8_t alarm_log_crc_ok(void)
{
    uint16_t stored;
    dma_block_copy_farmem(NEAR(&stored), phys_ram_base_arr[ALARM_LOG_SEL] + ALARM_LOG_CRC, 2);
    return alarm_log_crc() == stored;
}

void alarm_log_crc_store(void)
{
    uint16_t crc;
    crc = alarm_log_crc();
    dma_block_copy_farmem(phys_ram_base_arr[ALARM_LOG_SEL] + ALARM_LOG_CRC, NEAR(&crc), 2);
}

void alarm_log_status_sync(void)
{
    uint8_t v;
    v = ncc_input_status_rec.raw[6];
    v |= ncc_input_status_rec.raw[7];
    v |= ncc_input_status_rec.raw[8];
    v |= ncc_input_status_rec.raw[9] & 0xfe;
    v |= ncc_input_status_rec.raw[10];
    dma_block_copy_farmem(phys_ram_base_arr[ALARM_LOG_SEL] + ALARM_LOG_STATUS, NEAR(&v), 1);
    alarm_log_crc_store();
}

uint8_t alarm_log_status_get(void)
{
    uint8_t v;
    dma_block_copy_farmem(NEAR(&v), phys_ram_base_arr[ALARM_LOG_SEL] + ALARM_LOG_STATUS, 1);
    return v;
}

uint8_t alarm_log_count_get(void)
{
    uint8_t v;
    dma_block_copy_farmem(NEAR(&v), phys_ram_base_arr[ALARM_LOG_SEL] + ALARM_LOG_COUNT, 1);
    return v;
}

void alarm_log_count_set(uint8_t n)
{
    uint8_t v = n;
    dma_block_copy_farmem(phys_ram_base_arr[ALARM_LOG_SEL] + ALARM_LOG_COUNT, NEAR(&v), 1);
}

uint8_t alarm_log_wr_idx_get(void)
{
    uint8_t v;
    dma_block_copy_farmem(NEAR(&v), phys_ram_base_arr[ALARM_LOG_SEL] + ALARM_LOG_WR_IDX, 1);
    return v;
}

void alarm_log_wr_idx_set(uint8_t n)
{
    uint8_t v = n;
    dma_block_copy_farmem(phys_ram_base_arr[ALARM_LOG_SEL] + ALARM_LOG_WR_IDX, NEAR(&v), 1);
}

void alarm_log_clear(void)
{
    alarm_log_wr_idx_set(0);
    alarm_log_count_set(0);
    table_far_copy_dma_setup((uint32_t)(uint16_t)alarm_log_far_recs + phys_ram_base_arr[ALARM_LOG_SEL], ALARM_LOG_MAX * 5);
    alarm_log_crc_store();
}

void alarm_log_add(uint8_t ev)
{
    struct alarm_rec rec;
    uint8_t cnt;
    uint8_t wr;

    if (!alarm_log_crc_ok())
        alarm_log_clear();
    cnt = alarm_log_count_get();
    if (++cnt > ALARM_LOG_MAX)
        cnt = ALARM_LOG_MAX;
    rec.ev = ev;
    rec.time = dl_schedule_timer_arg.l;
    wr = alarm_log_wr_idx_get();
    dma_block_copy_farmem(ALARM_REC_FAR(wr), NEAR(&rec), 5);
    if (++wr >= ALARM_LOG_MAX)
        wr = 0;
    dma_block_copy_farmem(ALARM_REC_FAR(wr), NEAR(&rec), 5);
    alarm_log_count_set(cnt);
    alarm_log_wr_idx_set(wr);
    alarm_log_crc_store();
}

uint8_t alarm_log_first(void)
{
    uint8_t n;
    n = alarm_log_count_get();
    if (n && !alarm_log_crc_ok()) {
        alarm_log_clear();
        n = 0;
    }
    return n;
}

uint8_t alarm_log_last_slot(void)
{
    uint8_t w;
    w = alarm_log_wr_idx_get();
    if (w == 0)
        return ALARM_LOG_MAX - 1;
    return w - 1;
}

uint8_t alarm_log_next(uint8_t idx)
{
    uint8_t n;
    n = alarm_log_count_get();
    if (++idx <= n)
        return idx;
    return 1;
}

uint8_t alarm_log_prev(uint8_t idx)
{
    uint8_t n;
    n = alarm_log_count_get();
    if (idx == 1)
        return n;
    return idx - 1;
}

uint8_t alarm_log_slot_of(uint8_t idx)
{
    int d;
    uint8_t s;
    int last;
    uint8_t cnt;

    last = alarm_log_last_slot();
    cnt = alarm_log_count_get();
    d = last - cnt;
    if (d < 0)
        d += ALARM_LOG_MAX;
    s = idx + d;
    if (s >= ALARM_LOG_MAX)
        s -= ALARM_LOG_MAX;
    return s;
}

void alarm_show_entry(uint8_t idx)
{
    struct dt6 dt;
    uint8_t line[20];
    struct alarm_rec rec;
    uint8_t slot;
    uint8_t n;

    n = alarm_log_count_get();
    if (idx <= ALARM_LOG_MAX && idx && n) {
        slot = alarm_log_slot_of(idx);
        dma_block_copy_farmem(NEAR(&rec), ALARM_REC_FAR(slot), 5);
        rtc_epoch_to_datetime(&rec.time, &dt);
        line[0] = digit_tab_00e6[idx / 10];
        line[1] = digit_tab_00e6[idx % 10];
        line[2] = ':';
        line[3] = digit_tab_00e6[dt.y % 100 / 10];
        line[4] = digit_tab_00e6[dt.y % 10];
        line[5] = '/';
        line[6] = digit_tab_00e6[dt.mo / 10];
        line[7] = digit_tab_00e6[dt.mo % 10];
        line[8] = '/';
        line[9] = digit_tab_00e6[dt.d / 10];
        line[10] = digit_tab_00e6[dt.d % 10];
        line[11] = ' ';
        line[12] = digit_tab_00e6[dt.h / 10];
        line[13] = digit_tab_00e6[dt.h % 10];
        line[14] = ':';
        line[15] = digit_tab_00e6[dt.mi / 10];
        line[16] = digit_tab_00e6[dt.mi % 10];
        line[17] = ':';
        line[18] = digit_tab_00e6[dt.s / 10];
        line[19] = digit_tab_00e6[dt.s % 10];
        display_write_line_20_chars(0, line);
        memcpy(line, alarm_event_names[config_sel_tbl_index][rec.ev], 20);
        display_write_line_20_chars(1, line);
    }
}

void alarm_list_open(void)
{
    uint8_t line[20];
    uint8_t slot;
    uint8_t pos;
    struct alarm_rec rec;

    vfd_clear_screen();
    if (!alarm_log_crc_ok())
        alarm_log_clear();
    if (alarm_log_status_get()) {
        memcpy(line, alarm_last_title[config_sel_tbl_index], 20);
        slot = alarm_log_last_slot();
        dma_block_copy_farmem(NEAR(&rec), ALARM_REC_FAR(slot), 5);
        pos = text_last_nonblank_pos(line) + 2;
        if (pos > 18)
            pos = 18;
        line[pos] = digit_tab_00e6[rec.ev / 10];
        line[pos + 1] = digit_tab_00e6[rec.ev % 10];
        display_write_line_20_chars(0, line);
        memcpy(line, alarm_list_prompt[config_sel_tbl_index], 20);
        display_write_line_20_chars(1, line);
    } else {
        memcpy(line, alarm_clear_text[config_sel_tbl_index], 20);
        display_write_line_20_chars(0, line);
        memcpy(line, alarm_list_prompt[config_sel_tbl_index], 20);
        display_write_line_20_chars(1, line);
    }
}

uint8_t call_mode_sel_valid(void)
{
    if (call_mode_sel_code && call_mode_sel_code != 0xff)
        return 1;
    return 0;
}

void call_answer_open_by_mode(void)
{
    if (ui_dial_flag0_test())
        call_tone_arm_step11_hold();
    else
        call_answer_estab_open();
}

void call_dial_end_codes_post(void)
{
    periph_txq_put_char(0x2b);
    periph_txq_put_char(0x26);
    periph_txq_put_char(0x2e);
}

uint8_t call_route_auto_entry(void)
{
    uint8_t r = 0;
    if ((call_flags_a & 9) || (dial_class_enable_flag && !(dial_class_flags_942c & 0x20)))
        return r;
    switch (call_route_hdr.call_state_9445 & 0x0f) {
    case 4:
        r = route_auto_entry_t4;
        break;
    case 5:
        if (!(call_mode_flags_9464 & 2) && dial_class_variant == 2)
            r = route_auto_entry_t5;
        break;
    case 6:
        r = route_auto_entry_t6;
        break;
    }
    return r;
}

void call_route_auto_entry_load(uint8_t e)
{
    memset(cdr_field_946e, 0xee, 2);
    call_dial_reset_decode();
    e--;
    dial_class_entry_load(e);
    periph_txq_put_char(0x2d);
}

void call_auto_dial_enter(void)
{
    call_state = 0x1a;
    call_tone_step = 0x0c;
    call_dial_restart_reset();
    task_set_flags(TASK_CALL_STATE, 1, call_alt_dial_ticks_a);
    periph_txq_put_char(0x27);
    periph_txq_put_char(0x2d);
}

void call_auto_dial_digits_load(void)
{
    uint8_t f;
    if (call_mode_sel_valid()) {
        call_mode_sel_code = 0xff;
        if (call_route_index_sel && call_route_index_sel != 0xff) {
            f = call_flags_a;
            call_flags_a |= 8;
            call_state_adjust_c((uint16_t)call_msg_digit_buf.digits);
            call_flags_a = f;
        } else
            memcpy(call_msg_digit_buf.digits, dial_digit_buf, 0x19);
    }
}

void call_state_auto_dial_hdlr(void)
{
    if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 1)) {
        alt_dial_end_clr_task_flags();
        task_set_flags(TASK_CALL_STATE, 2, call_task9_timeout_b);
    }
    if (event_grp0.b.ctl_events & 2) {
        memcpy(call_msg_digit_buf.digits, dial_class_entry_copy, 0x19);
        call_auto_dial_digits_load();
        call_digits_display_loop(call_msg_digit_buf.digits);
    }
    if (event_grp0.b.ctl_events & 4) {
        task_set_flags(TASK_CALL_STATE, 4, (uint16_t)auto_dial_hold_secs * 100);
        call_dial_end_codes_post();
    }
    if (event_grp0.b.ctl_events & 8)
        call_answer_open_by_mode();
}
