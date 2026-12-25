/* sd_backup.h — "Save config to SD": dump the live config_image to the SD config file. */
#ifndef MOD_SD_BACKUP_H
#define MOD_SD_BACKUP_H

#include <stdint.h>

#define SDB_OK        0   /* config_image written to MILLENNI.CFG */
#define SDB_NO_CARD   1   /* no SD card / init failed */
#define SDB_NO_FS     2   /* card present but no readable FAT */
#define SDB_NO_FILE   3   /* MILLENNI.CFG must pre-exist (same size) for the in-place write */
#define SDB_IO        4   /* write failed mid-transfer (card/bus) */

/* Save the live config_image (CONFIG_IMAGE_LEN bytes) to MILLENNI.CFG in the SD root, overwriting
 * it in place. The file must already exist and be >= CONFIG_IMAGE_LEN bytes (clone it from a
 * provisioned unit, or pre-create it PC-side with tools/make_sd.py). Non-destructive on failure. */
uint8_t sd_backup(void);

#endif /* MOD_SD_BACKUP_H */
