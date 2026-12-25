/* sd_backup.c — "Save config to SD": dump the firmware's live config_image to MILLENNI.CFG.
 *
 * The reverse of sd_provision.c. Reads the live config_image (the EEPROM-backed provisioning
 * buffer, CONFIG_IMAGE_LEN bytes @ 0x970C) and writes it to MILLENNI.CFG in the SD root via the
 * FAT in-place write path (sd_write_block / fat_write_file). Two uses: cloning a provisioned
 * unit's config onto a card, and the operator "Save config to SD" maintenance-menu item
 * (DESIGN.md §10.1).
 *
 * This is the first consumer of the SD WRITE path (DESIGN.md §9 #6) and the groundwork for the
 * EEPROM-replacement variant (§9 #7), which hooks the whole EEPROM read/write path onto the SD so
 * the card becomes the primary config store rather than a provisioning source.
 *
 * In-place only: MILLENNI.CFG must already exist and be at least CONFIG_IMAGE_LEN bytes (a
 * provisioning card already carries one; make_sd.py creates it). We never grow files, allocate
 * clusters, or touch the directory — a bounded, safe write. Non-destructive on any failure: a
 * missing card/file or a bus error returns a non-OK code and changes nothing on the card.
 *
 * Bus/timing: like the read path this claims the shared Microwire bus under CRIT and kicks the
 * MAX690A watchdog across the card's programming-busy phase (sdcard.c), so it is a boot/
 * maintenance-time operation, not a live-call one.
 */
#include "fw_iface.h"
#include "sdcard.h"
#include "fat_ro.h"
#include "sd_backup.h"

#define SD_CONFIG_NAME  "MILLENNICFG"   /* 8.3 packed: MILLENNI.CFG */

uint8_t sd_backup(void)
{
    fat_fs_t fs;
    uint8_t  r;

    if (sd_init() != SD_OK)        return SDB_NO_CARD;
    if (fat_mount(&fs) != FAT_OK)  return SDB_NO_FS;

    r = fat_write_file(&fs, SD_CONFIG_NAME, config_image, (uint32_t)CONFIG_IMAGE_LEN);
    if (r == FAT_ERR_NOFILE) return SDB_NO_FILE;
    if (r != FAT_OK)         return SDB_IO;
    return SDB_OK;
}
