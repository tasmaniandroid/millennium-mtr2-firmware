/* SLE4442.C -- SLE4442 protected-memory card transport (mods-2.11 feature; built only with MODS=SLE4442).
 * New code from the public Infineon SLE4442 data sheet, in the card-driver style of this tree.  Reuses the
 * resident clock primitives of RESIDENT\SLE4406.ASM and the three card-port shadows; adds the I/O-line drive
 * the SLE4406 read path never needs.  See INCLUDE\SLE4442.H for the card layout this mod uses.
 *
 * Protocol: a command is three bytes {control, address, data} clocked LSB-first between a START condition
 * (I/O falls while CLK is high) and a STOP condition (I/O rises while CLK is high); read commands then stream
 * data LSB-first; write and compare commands are followed by a PROCESSING burst of clocks while the card
 * programs its EEPROM (it holds I/O low until done).
 */
#ifdef MODS_SLE4442   /* the whole module: without the switch this file compiles to nothing */
#include "TYPES.H"
#include "CPUZ180.H"
#include "CARD.H"
#include "SLE4406.H"
#include "SLE4442.H"

/* card-port output shadows (RAM cells, GLOBALS.H) -- declared here so this module needs no type headers */
extern uint8_t card_c0_shadow;            /* b9f4: port 0xC0 output shadow; bit1 = the card I/O line         */
extern uint8_t card_power_status_flags;   /* b9f2: port 0xC2 output shadow; bit3 = the card reset/power line */
void SetSle4406ClockHigh(void);           /* RESIDENT\SLE4406.ASM; not in SLE4406.H (no ROM C caller) */

#define SLE_RST_BIT   0x08                /* 0xC2 bit3                                                       */
#define SLE_PROC_MAX  160                 /* PROCESSING clocks, more than the data sheet's longest write      */

/* commands (control byte) */
#define SLE_CMD_READ_MAIN   0x30
#define SLE_CMD_READ_SEC    0x31
#define SLE_CMD_COMPARE     0x33
#define SLE_CMD_UPDATE_MAIN 0x38
#define SLE_CMD_UPDATE_SEC  0x39

static void sle_settle(void)
{
    volatile uint8_t i;
    for (i = 0; i < 4; i++) { }
}

/* I/O line: drive a level to the card, or release it (high) so the card can pull it low */
static void sle_io_drive(uint8_t bit)
{
    if (bit) card_c0_shadow |= CARD_DO_BIT;
    else     card_c0_shadow &= (uint8_t)~CARD_DO_BIT;
    out0(0xC0, card_c0_shadow);
}

static uint8_t sle_io_read(void)
{
    return (in0(0xC0) & CARD_DO_BIT) ? 1 : 0;
}

static void sle_rst_set(uint8_t level)
{
    if (level) card_power_status_flags |= SLE_RST_BIT;
    else       card_power_status_flags &= (uint8_t)~SLE_RST_BIT;
    out0(0xC2, card_power_status_flags);
}

static void sle_clock_pulse(void)
{
    SetSle4406ClockHigh(); sle_settle();
    SetSle4406ClockLow();  sle_settle();
}

static void sle_start(void)
{
    sle_io_drive(1); sle_settle();
    SetSle4406ClockHigh(); sle_settle();
    sle_io_drive(0); sle_settle();          /* I/O high -> low while CLK high */
    SetSle4406ClockLow();  sle_settle();
}

static void sle_stop(void)
{
    sle_io_drive(0); sle_settle();
    SetSle4406ClockHigh(); sle_settle();
    sle_io_drive(1); sle_settle();          /* I/O low -> high while CLK high */
    SetSle4406ClockLow();  sle_settle();
}

static void sle_send_byte(uint8_t b)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        sle_io_drive(b & 1); sle_settle();
        sle_clock_pulse();
        b >>= 1;
    }
}

static uint8_t sle_read_byte(void)
{
    uint8_t i, b = 0;
    sle_io_drive(1);                        /* release */
    for (i = 0; i < 8; i++) {
        if (sle_io_read()) b |= (uint8_t)(1 << i);
        sle_settle();
        sle_clock_pulse();
    }
    return b;
}

static void sle_command(uint8_t cb, uint8_t ab, uint8_t db)
{
    sle_start();
    sle_send_byte(cb);
    sle_send_byte(ab);
    sle_send_byte(db);
    sle_stop();
}

static void sle_processing(void)
{
    uint8_t n;
    sle_io_drive(1);
    for (n = 0; n < SLE_PROC_MAX; n++) {
        sle_clock_pulse();
        if (sle_io_read()) break;           /* the card released I/O: programming done */
    }
}

uint8_t sle4442_reset(uint8_t *atr4)
{
    uint8_t i;
    SetSle4406ClockLow();
    sle_rst_set(1); sle_settle();
    sle_clock_pulse();
    sle_rst_set(0); sle_settle();
    for (i = 0; i < 4; i++) atr4[i] = sle_read_byte();
    if ((atr4[0] == 0xff && atr4[1] == 0xff && atr4[2] == 0xff && atr4[3] == 0xff) ||
        (atr4[0] == 0x00 && atr4[1] == 0x00 && atr4[2] == 0x00 && atr4[3] == 0x00))
        return SLE_NO_CARD;                 /* an empty or non-answering slot reads all ones or all zeros */
    return SLE_OK;
}

uint8_t sle4442_read_main(uint8_t addr, uint8_t *buf, uint16_t len)
{
    uint16_t i;
    if (buf == 0) return SLE_BAD_PARAM;
    sle_command(SLE_CMD_READ_MAIN, addr, 0);
    for (i = 0; i < len; i++) buf[i] = sle_read_byte();
    return SLE_OK;
}

uint8_t sle4442_read_security(uint8_t *sec4)
{
    uint8_t i;
    if (sec4 == 0) return SLE_BAD_PARAM;
    sle_command(SLE_CMD_READ_SEC, 0, 0);
    for (i = 0; i < 4; i++) sec4[i] = sle_read_byte();
    return SLE_OK;
}

static void sle_update_security(uint8_t addr, uint8_t data)
{
    sle_command(SLE_CMD_UPDATE_SEC, addr, data);
    sle_processing();
}

/* Spend one error-counter attempt, compare the three PSC bytes, then restore the counter; it reads back as
 * 0x07 only if the card accepted the code.  The attempt is spent before the compare so a power cut cannot
 * bypass the counter (data sheet, "verification of the PSC"). */
uint8_t sle4442_verify_psc(const uint8_t *psc3)
{
    uint8_t sec[4];
    uint8_t counter;
    if (psc3 == 0) return SLE_BAD_PARAM;
    sle4442_read_security(sec);
    counter = sec[0];
    if (counter == 0) return SLE_PSC_FAIL;                      /* no attempts left: the card is locked */
    sle_update_security(0, (uint8_t)(counter & (uint8_t)(counter - 1)));
    sle_command(SLE_CMD_COMPARE, 1, psc3[0]); sle_processing();
    sle_command(SLE_CMD_COMPARE, 2, psc3[1]); sle_processing();
    sle_command(SLE_CMD_COMPARE, 3, psc3[2]); sle_processing();
    sle_update_security(0, 0x07);
    sle4442_read_security(sec);
    return (sec[0] == 0x07) ? SLE_OK : SLE_PSC_FAIL;
}

uint8_t sle4442_update_main(uint8_t addr, uint8_t data)
{
    uint8_t rb;
    sle_command(SLE_CMD_UPDATE_MAIN, addr, data);
    sle_processing();
    sle4442_read_main(addr, &rb, 1);
    return (rb == data) ? SLE_OK : SLE_VERIFY_FAIL;
}
#endif /* MODS_SLE4442 */
