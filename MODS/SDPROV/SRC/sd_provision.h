/* sd_provision.h — SD -> config_image provisioning adapter (the hook into config_load). */
#ifndef MOD_SD_PROVISION_H
#define MOD_SD_PROVISION_H

#include <stdint.h>

#define SDP_OK         0   /* provisioned from SD; in-service gate now passes */
#define SDP_NO_CARD    1   /* no SD card / init failed */
#define SDP_NO_FS      2   /* card present but no readable FAT */
#define SDP_NO_FILE    3   /* FAT ok but the config file is absent */
#define SDP_BAD_IMAGE  4   /* file present but short or fails the signature gate */

/* Try to provision the terminal from an SD config file. See sd_provision.c for the integration
 * hook (call from config_load's out-of-service fallback). Non-destructive on failure. */
uint8_t sd_provision_try(void);

#endif /* MOD_SD_PROVISION_H */
