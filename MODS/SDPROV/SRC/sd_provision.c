/* sd_provision.c — SD -> config_image provisioning adapter (the hook).
 *
 * Reads a binary config-image file off a FAT SD card into a TEMP buffer, validates the three
 * in-service signatures in the temp, and — only if it differs from the currently-loaded config —
 * copies it into the firmware's `config_image` and persists it to EEPROM. The result is the
 * terminal going in service with no NCC/Manager dial-back, while leaving the NCC path fully intact
 * for anyone who prefers it (no SD card => this is a fast no-op).
 *
 * ===== INTEGRATION HOOK =====
 * Call sd_provision_try() from config_load (reconstruction: config/config.c, bank_06:72d2) just
 * before the EEPROM-config validity decision — at the `call config_validate` site, logical 0x73FD.
 * A small bank_06 trampoline runs sd_provision_try() first:
 *
 *     ; at 0x73FD (was: call config_validate 0x77F1)
 *     call sd_provision_trampoline       ; far-calls the cave, returns A = SDP_*
 *     ; SDP_OK -> jp 0x7438   (valid path; config_image is the SD image, in-service gate passes)
 *     ; else   -> call 0x77F1 (config_validate); ret to 0x7400 (unchanged EEPROM/defaults/NCC path)
 *
 * Firing on FILE-PRESENT (not only on invalid EEPROM) means a valid SD config overrides even a
 * provisioned unit — insert card, boot, it is configured. Non-destructive and NCC-PRESERVING:
 *   - No card / no file / bad SD read  -> returns non-OK, config_image UNTOUCHED, stock path runs
 *     (EEPROM validate -> defaults/OOS -> NCC dial-in still available). sd_init() fails fast on no
 *     card and kicks the watchdog on a wedged card, so SD can never hang or boot-loop the unit.
 *   - Valid SD file == currently-loaded config -> returns SDP_OK WITHOUT a save (no EEPROM wear
 *     when a provisioning card is left inserted across boots).
 *   - Valid SD file != loaded config -> copy into config_image + config_save() (provision/update).
 *
 * The SD image is read into a TEMP buffer and validated there BEFORE it touches config_image, so a
 * partial/flaky SD read can never corrupt an already-valid config (which, at this earlier hook
 * point, config_image may hold).
 *
 * Config file: `MILLENNI.CFG` in the SD root — a raw binary dump of config_image (156 bytes:
 * signatures + the provisioning tables), produced PC-side or dumped from a provisioned unit.
 * See DESIGN.md §4.
 */
#include "fw_iface.h"
#include "sdcard.h"
#include "fat_ro.h"
#include "sd_provision.h"

#define SD_CONFIG_NAME  "MILLENNICFG"   /* 8.3 packed: MILLENNI.CFG */

/* little-endian 16-bit word at byte offset o of an image buffer */
#define IMG_W(img, o)  ((uint16_t)((img)[(o)] | ((uint16_t)(img)[(o) + 1] << 8)))

/* the three in-service signatures, checked against a buffer (see fw_iface.h CFG_SIG_* macros).
 * Validated in the TEMP so an invalid SD image never reaches config_image. */
static uint8_t image_sigs_ok(const uint8_t *img)
{
    if (IMG_W(img, CFG_SIG_MAGIC_OFF) != CFG_SIG_MAGIC_VAL) return 0;
    if (IMG_W(img, CFG_SIG2_OFF)      != CFG_SIG2_VAL)      return 0;
    if (IMG_W(img, CFG_SIG1_OFF)      != CFG_SIG1_VAL)      return 0;
    return 1;
}

uint8_t sd_provision_try(void)
{
    fat_fs_t fs;
    uint8_t  tmp[CONFIG_IMAGE_LEN];     /* staging buffer: SD image never touches config_image unvalidated */
    uint32_t got = 0;
    uint8_t  i;

    if (sd_init() != SD_OK)                         return SDP_NO_CARD;
    if (fat_mount(&fs) != FAT_OK)                   return SDP_NO_FS;

    /* read into the TEMP — a bad/partial SD read must never corrupt the loaded config */
    if (fat_read_file(&fs, SD_CONFIG_NAME, tmp,
                      (uint32_t)CONFIG_IMAGE_LEN, &got) != FAT_OK)
                                                    return SDP_NO_FILE;
    if (got < (uint32_t)CONFIG_IMAGE_LEN)           return SDP_BAD_IMAGE;   /* truncated image */

    /* validate the SD image IN THE TEMP before it touches config_image */
    if (!image_sigs_ok(tmp))                        return SDP_BAD_IMAGE;

    /* skip the EEPROM write if the SD image is byte-identical to what is already loaded
     * (prevents EEPROM wear when a provisioning card is left inserted across boots) */
    for (i = 0; i < (uint8_t)CONFIG_IMAGE_LEN; i++)
        if (tmp[i] != config_image[i]) break;
    if (i == (uint8_t)CONFIG_IMAGE_LEN)             return SDP_OK;   /* already current: no save */

    /* commit: copy the validated SD image into config_image and persist to EEPROM.
     * config_save(src, off, len) stages src into config_image and writes it to EEPROM word-by-word,
     * verifying each — exactly the firmware's own config_block_rw(&config_image,0,CFG_SIZE) persist.
     * (A verify failure returns 0; config_image is already updated in RAM so the unit still goes in
     * service this boot and simply re-persists next boot.) */
    for (i = 0; i < (uint8_t)CONFIG_IMAGE_LEN; i++) config_image[i] = tmp[i];
    (void)config_save(config_image, 0, (uint16_t)CONFIG_IMAGE_LEN);
    return SDP_OK;
}
