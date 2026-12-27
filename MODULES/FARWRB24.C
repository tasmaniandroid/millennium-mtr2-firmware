/* FARWRB24.C -- Far wrapper for bank-24 routine at 0x67bc.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "HW.H"
#include "FARWRB24.H"
#include "HWP40B3.H"

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void ui_msg_request_4_a0_wrapper(void);

void ui_msg_request_4_a0_wrapper(void) { ui_msg_request_4_a0(); }
