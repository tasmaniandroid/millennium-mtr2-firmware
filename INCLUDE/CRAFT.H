/* CRAFT.H -- craft (installer) menu */
#ifndef CRAFT_H
#define CRAFT_H

#include "TYPES.H"

/* result codes handed to craft_smartcard_result_sig (same 0xA0xx family as the card/apdu codes) */
#define CRAFT_SC_RES_PASS  0xA013u   /* signalled as 0x0100 to task 0x11 [inferred: smartcard check ok]   */
#define CRAFT_SC_RES_FAIL  0xA014u   /* signalled as 0x0200 to task 0x11 [inferred: smartcard check failed] */



#endif
