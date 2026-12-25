/* sle4442.c — SLE4442 protected-memory smart-card driver.
 *
 * The SLE4442 is a 2-wire synchronous card (bidirectional I/O + clock + reset) on the same contacts
 * the firmware's SLE4406 driver (card/sle4406.c) already bit-bangs. This driver is NEW code written
 * from the public Infineon SLE4442 specification, in the reconstruction's card-driver house style;
 * it reuses the SLE4406 clock primitive and I/O read, and adds the I/O *drive* the SLE4406 read path
 * does not need. Nothing here is carved from a ROM (the SLE4442 was never in the original firmware).
 *
 * Hardware (reconstruction z180.h; shared with SLE4406):
 *   I/O  (bidirectional data)  port 0xC0 bit1   CARD_DATA / CARD_DO_BIT   (in0 to read)
 *   CLK  (clock)               port 0xC1 bit3   CARD_CLK  (via card_c1_shadow @ b9f3)
 *   RST  (reset)               port 0xC2 bit3   CARD_RST  (via card_c2_shadow)
 *
 * SLE4442 protocol (Infineon spec): a command is 3 bytes {control, address, data} sent LSB-first
 * between a START and a STOP bus condition; read commands then stream data bytes out LSB-first;
 * write/compare commands are followed by a PROCESSING burst of clocks while the card writes EEPROM.
 *
 * FIRST ATTEMPT — see sle4442.h: the I/O-drive and RST-drive bindings (card_io_drive / card_rst_set)
 * must be pinned to the firmware's SLE4406 write path before writes are trusted on hardware. Reads
 * use only confirmed primitives.
 */

#include <stdint.h>
#include "sle4442.h"

/* in0/out0: the SC180 Z180 port intrinsics. The cave build pulls the inline override (Cpuz180.h,
 * shared with the SD mod) so they emit `in0 a,(n)` / `out0 (n),a` with no runtime calls; a host
 * unit-test build (SLE_HOST_TEST) fakes them. */
#if defined(SLE_HOST_TEST)
extern uint8_t in0(uint8_t port);
extern void    out0(uint8_t port, uint8_t val);
#else
#include "Cpuz180.h"
#endif
extern uint8_t card_c1_shadow;   /* b9f3 — 0xC1 clock-port output shadow (CONFIRMED, sle4406.c)      */
extern uint8_t card_c2_shadow;   /* b9f2 — 0xC2 reset-port output shadow (CONFIRMED, bank_06:335)    */
extern uint8_t card_c0_shadow;   /* b9f4 — 0xC0 card I/O output shadow (CONFIRMED; init 0x07 @ bank_06:337) */

/* The card needs a short settle between a line change and a clock edge. The bit-bang loop itself is
 * slow enough on the Z180 that an empty spin of a few counts is plenty; kept explicit for clarity. */
static void card_delay(void)
{
    volatile uint8_t i;
    for (i = 0; i < 4; i++) { /* settle */ }
}

/* ── clock (reused verbatim from sle4406.c) ───────────────────────────────────────────────────── */
static void card_clock_high(void) { card_c1_shadow |= CARD_SK_BIT;          out0(CARD_CLK, card_c1_shadow); }
static void card_clock_low (void) { card_c1_shadow &= (uint8_t)~CARD_SK_BIT; out0(CARD_CLK, card_c1_shadow); }

/* ── I/O line: drive high/low to the card, release to read from it ────────────────────────────────
 * FIRST ATTEMPT binding (sle4442.h): drives CARD_IO_DRIVE_BIT on CARD_IO_DRIVE_PORT via card_io_shadow.
 * card_io_release leaves the line high (open) so the card can pull it for its output phase. */
static void card_io_drive(uint8_t bit)
{
    if (bit) card_c0_shadow |=  (uint8_t)CARD_IO_DRIVE_BIT;
    else     card_c0_shadow &= (uint8_t)~CARD_IO_DRIVE_BIT;
    out0(CARD_IO_DRIVE_PORT, card_c0_shadow);
}
static void card_io_release(void)
{
    card_c0_shadow |= (uint8_t)CARD_IO_DRIVE_BIT;   /* high/open — the card drives it low for a 0 */
    out0(CARD_IO_DRIVE_PORT, card_c0_shadow);
}
static uint8_t card_io_read(void) { return (uint8_t)((in0(CARD_DATA) & CARD_DO_BIT) ? 1 : 0); }

/* ── reset line ── */
static void card_rst_set(uint8_t level)
{
    if (level) card_c2_shadow |=  (uint8_t)CARD_RST_BIT;
    else       card_c2_shadow &= (uint8_t)~CARD_RST_BIT;
    out0(CARD_RST, card_c2_shadow);
}

/* ── Bus conditions (Infineon SLE4442 §"Bus protocol") ────────────────────────────────────────────
 * START: I/O falls while CLK is high. STOP: I/O rises while CLK is high. Idle: CLK low, I/O high. */
static void sle_start(void)
{
    card_io_drive(1); card_delay();
    card_clock_high(); card_delay();
    card_io_drive(0); card_delay();      /* I/O high->low while CLK high = START */
    card_clock_low();  card_delay();
}
static void sle_stop(void)
{
    card_io_drive(0); card_delay();
    card_clock_high(); card_delay();
    card_io_drive(1); card_delay();      /* I/O low->high while CLK high = STOP */
    card_clock_low();  card_delay();
}

/* ── Byte send (LSB-first): set I/O to the bit while CLK low, pulse CLK high->low ───────────────── */
static void sle_send_byte(uint8_t b)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        card_io_drive((uint8_t)(b & 1));
        card_delay();
        card_clock_high(); card_delay();
        card_clock_low();  card_delay();
        b = (uint8_t)(b >> 1);
    }
}

/* ── Byte receive (LSB-first): release I/O, read the bit, pulse CLK to advance the card ──────────── */
static uint8_t sle_read_byte(void)
{
    uint8_t i, b = 0;
    card_io_release();
    for (i = 0; i < 8; i++) {
        if (card_io_read()) b |= (uint8_t)(1 << i);
        card_delay();
        card_clock_high(); card_delay();
        card_clock_low();  card_delay();
    }
    return b;
}

/* ── A command is {control, address, data} framed by START..STOP ──────────────────────────────── */
static void sle_command(uint8_t cb, uint8_t ab, uint8_t db)
{
    sle_start();
    sle_send_byte(cb);
    sle_send_byte(ab);
    sle_send_byte(db);
    sle_stop();
}

/* ── PROCESSING: after a write/compare, clock the card while it writes EEPROM internally. The card
 * holds I/O low during the write and releases it when done; we clock a bounded burst (spec allows a
 * variable count; the data sheet's max internal write is well under this). ────────────────────── */
static void sle_processing(void)
{
    uint8_t n;
    card_io_release();
    for (n = 0; n < 160; n++) {   /* > the spec's max internal-write clock count */
        card_clock_high(); card_delay();
        card_clock_low();  card_delay();
        if (card_io_read()) break;  /* card released I/O = write complete */
    }
}

/* ═══════════════════════════════════════════════════════════════════════════════════════════════
 * Public API
 * ═══════════════════════════════════════════════════════════════════════════════════════════════ */

/* RESET: pulse RST with one clock, then the card streams its 32-bit ATR out LSB-first. */
uint8_t sle4442_reset(uint8_t atr4[4])
{
    uint8_t i;
    card_clock_low();
    card_rst_set(1); card_delay();
    card_clock_high(); card_delay();
    card_clock_low();  card_delay();
    card_rst_set(0); card_delay();
    for (i = 0; i < 4; i++)
        atr4[i] = sle_read_byte();
    /* Crude presence check: a floating/absent slot reads all-ones or all-zeros. */
    if ((atr4[0] == 0xFF && atr4[1] == 0xFF && atr4[2] == 0xFF && atr4[3] == 0xFF) ||
        (atr4[0] == 0x00 && atr4[1] == 0x00 && atr4[2] == 0x00 && atr4[3] == 0x00))
        return SLE_NO_CARD;
    return SLE_OK;
}

/* READ MAIN MEMORY (0x30): stream `len` bytes from `addr`. No PSC required. */
uint8_t sle4442_read_main(uint8_t addr, uint8_t *buf, uint16_t len)
{
    uint16_t i;
    if (buf == 0) return SLE_BAD_PARAM;
    sle_command(0x30, addr, 0x00);
    for (i = 0; i < len; i++)
        buf[i] = sle_read_byte();
    return SLE_OK;
}

/* READ SECURITY MEMORY (0x31): 4 bytes — byte0 = error counter; the PSC bytes read back as 0xFF. */
uint8_t sle4442_read_security(uint8_t sec4[4])
{
    uint8_t i;
    if (sec4 == 0) return SLE_BAD_PARAM;
    sle_command(0x31, 0x00, 0x00);
    for (i = 0; i < 4; i++)
        sec4[i] = sle_read_byte();
    return SLE_OK;
}

/* UPDATE SECURITY MEMORY (0x39): write `data` to security byte `addr` (+ internal write). */
static void sle_update_security(uint8_t addr, uint8_t data)
{
    sle_command(0x39, addr, data);
    sle_processing();
}

/* VERIFY PSC: spend one error-counter attempt, COMPARE the 3 PSC bytes, and on success restore the
 * counter to 0x07. Reading the counter back as 0x07 confirms the card accepted the PSC. (Infineon
 * SLE4442 "Verification of the PSC".) The attempt is spent BEFORE the compare so a power cut cannot
 * bypass the counter. */
uint8_t sle4442_verify_psc(const uint8_t psc3[3])
{
    uint8_t sec[4];
    uint8_t counter;

    if (psc3 == 0) return SLE_BAD_PARAM;

    sle4442_read_security(sec);
    counter = sec[0];
    if (counter == 0) return SLE_PSC_FAIL;              /* no attempts left — card locked */

    /* spend one attempt: clear the lowest set bit of the error counter */
    sle_update_security(0x00, (uint8_t)(counter & (uint8_t)(counter - 1)));

    /* COMPARE VERIFICATION DATA (0x33) for the 3 PSC bytes at security addresses 1..3 */
    sle_command(0x33, 0x01, psc3[0]); sle_processing();
    sle_command(0x33, 0x02, psc3[1]); sle_processing();
    sle_command(0x33, 0x03, psc3[2]); sle_processing();

    /* on a correct PSC the card now permits restoring the counter; a wrong PSC leaves it spent */
    sle_update_security(0x00, 0x07);
    sle4442_read_security(sec);
    return (sec[0] == 0x07) ? SLE_OK : SLE_PSC_FAIL;
}

/* UPDATE MAIN MEMORY (0x38): write one byte (needs a prior sle4442_verify_psc + unprotected addr),
 * then verify by read-back. */
uint8_t sle4442_update_main(uint8_t addr, uint8_t data)
{
    uint8_t rb;
    sle_command(0x38, addr, data);
    sle_processing();
    sle4442_read_main(addr, &rb, 1);
    return (rb == data) ? SLE_OK : SLE_VERIFY_FAIL;
}
