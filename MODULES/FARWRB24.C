/* FARWRB24.C -- Far wrapper for bank-24 routine at 0x67bc.
 * Window 2a, logical 7940-7943; 1 C function(s).
 */
#include "TYPES.H"
#include "TCB.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "DESCBLK.H"
#include "PCHANQ.H"
#include "DIALTYPE.H"
#include "CFGTYPE.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "UI.H"
#include "FARWRB24.H"
#include "MSGREQ.H"





/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void ui_msg_request_4_a0_wrapper(void);

void ui_msg_request_4_a0_wrapper(void) { ui_msg_request_4_a0(); }
