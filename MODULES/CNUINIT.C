/* CNUINIT.C -- Coin-validator UART init (ROM-pinned object).
 * Window 06, logical 7CCD-7D0E; 1 C function(s).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "DT6.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "Z180.H"






#include <STRING.H>

struct ptab;








struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };




/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void state_vars_init(void);

void state_vars_init(void)
{
    call_input_ringbuf[0] = call_input_ringbuf[1] = 0;
    call_input_ringbuf[2] = 0;
    periph_txq_count = 0x20;
    call_input_pending_cnt = 0;
    ram_u8_92c2 = ram_u8_92c3 = 0;
    periph_txq_used_count = 0;
    periph_txq_capacity = 0xa0;
    periph_txq_empty_flag = 0;
    ram_u8_9370 = 0;
    ram_u8_936f = 0;
    ram_u8_9366 = 8;
    ram_u8_936c = 0;
    ram_u8_936d = 0;
    periph_main_cmd_flags = 0;
}
