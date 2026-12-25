/* sd_spi.c — byte-oriented bit-bang SPI (mode 0, MSB-first) on the shared Microwire lines.
 *
 * Caller owns the bus: CS asserted, other devices deselected, inside the critical section.
 * SPI mode 0: MOSI is set while SCK is low; the SCK rising edge clocks it and the card presents
 * MISO; we sample MISO after the rising edge; SCK falls. Reads send 0xFF (MOSI idle high).
 */
#include "sd_hw.h"
#include "sdcard.h"

uint8_t sd_spi_xfer(uint8_t out)
{
    uint8_t in = 0;
    uint8_t i;

    for (i = 0; i < 8; i++) {
        /* drive MOSI = current MSB of out (read-modify-write the shared 0x41 shadow) */
        if (out & 0x80) SD_MOSI_SHADOW |= SD_MOSI_BIT;
        else            SD_MOSI_SHADOW &= (uint8_t)~SD_MOSI_BIT;
        out = (uint8_t)(out << 1);
        out0(SD_MOSI_PORT, SD_MOSI_SHADOW);

        /* SCK high — rising edge (card samples MOSI, drives MISO) */
        SD_SCK_SHADOW |= SD_SCK_BIT;
        out0(SD_SCK_PORT, SD_SCK_SHADOW);

        /* sample MISO (0x40 bit1) */
        in = (uint8_t)(in << 1);
        if (in0(SD_MISO_PORT) & SD_MISO_BIT) in |= (uint8_t)1;

        /* SCK low */
        SD_SCK_SHADOW &= (uint8_t)~SD_SCK_BIT;
        out0(SD_SCK_PORT, SD_SCK_SHADOW);
    }
    return in;
}
