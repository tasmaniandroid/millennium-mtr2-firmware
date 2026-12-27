/* PEREPTBL.C -- Peripheral endpoint init/result handlers (per mode).
 * 40 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

struct o3f_ce2 { uint8_t pinned; uint8_t id; o3f_s20 img; };

/* ---- functions this module calls ---- */
extern void dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void periph_ep3_init_mode0_noop(void);
void periph_ep3_init_mode1_noop(void);
void periph_ep3_init_mode2_noop(void);
uint16_t periph_ep3_cmd_unsupported(uint8_t *msg, uint8_t *reply);
void periph_ep3_result_noop(void);
void periph_ep4_result_noop(void);
void periph_ep5_init_mode2_noop(void);
void periph_ep5_result_noop(void);
void periph_ep6_init_mode0_noop(void);
void periph_ep6_init_mode1_noop(void);
void periph_ep6_init_mode2_noop(void);
uint16_t periph_ep6_cmd_unsupported(uint8_t *msg, uint8_t *reply);
void periph_ep6_result_noop(void);
void periph_ep7_init_mode0_noop(void);
void periph_ep7_init_mode1_noop(void);
void periph_ep7_init_mode2_noop(void);
uint16_t periph_ep7_cmd_unsupported(uint8_t *msg, uint8_t *reply);
void periph_ep7_result_noop(void);
void periph_ep9_result_noop(void);
void periph_ep10_init_mode0_noop(void);
void periph_ep10_init_mode1_noop(void);
void periph_ep10_init_mode2_noop(void);
uint16_t periph_ep10_cmd_unsupported(uint8_t *msg, uint8_t *reply);
void periph_ep10_result_noop(void);
void periph_ep11_init_mode0_noop(void);
void periph_ep11_init_mode1_noop(void);
void periph_ep11_init_mode2_noop(void);
void periph_ep11_result_noop(void);
void periph_ep12_init_mode0_noop(void);
void periph_ep12_init_mode1_noop(void);
void periph_ep12_init_mode2_noop(void);
void periph_ep12_result_noop(void);
void periph_ep13_init_mode0_noop(void);
void periph_ep13_init_mode1_noop(void);
void periph_ep13_init_mode2_noop(void);
void periph_ep13_result_noop(void);
void periph_ep14_init_mode0_noop(void);
void periph_ep14_init_mode1_noop(void);
void periph_ep14_init_mode2_noop(void);
void periph_ep14_result_noop(void);

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "PEREPTBL.H"
#include "TBLCOPY.H"

void periph_ep3_init_mode0_noop(void) { }   /* 5aa8 */

void periph_ep3_init_mode1_noop(void) { }   /* 5aa9 */

void periph_ep3_init_mode2_noop(void) { }   /* 5aaa */

uint16_t periph_ep3_cmd_unsupported(uint8_t *msg, uint8_t *reply)   /* 5aab */
{
    return 0xff03;
}

void periph_ep3_result_noop(void) { }   /* 5ab9 */

void periph_ep4_result_noop(void) { }   /* 5aba */

void periph_ep5_init_mode2_noop(void) { }   /* 5abb */

void periph_ep5_result_noop(void) { }   /* 5abc */

void periph_ep6_init_mode0_noop(void) { }   /* 5abd */

void periph_ep6_init_mode1_noop(void) { }   /* 5abe */

void periph_ep6_init_mode2_noop(void) { }   /* 5abf */

uint16_t periph_ep6_cmd_unsupported(uint8_t *msg, uint8_t *reply)   /* 5ac0 */
{
    return 0xff03;
}

void periph_ep6_result_noop(void) { }   /* 5ace */

void periph_ep7_init_mode0_noop(void) { }   /* 5acf */

void periph_ep7_init_mode1_noop(void) { }   /* 5ad0 */

void periph_ep7_init_mode2_noop(void) { }   /* 5ad1 */

uint16_t periph_ep7_cmd_unsupported(uint8_t *msg, uint8_t *reply)   /* 5ad2 */
{
    return 0xff03;
}

void periph_ep7_result_noop(void) { }   /* 5ae0 */

void periph_ep9_result_noop(void) { }   /* 5ae1 */

void periph_ep10_init_mode0_noop(void) { }   /* 5ae2 */

void periph_ep10_init_mode1_noop(void) { }   /* 5ae3 */

void periph_ep10_init_mode2_noop(void) { }   /* 5ae4 */

uint16_t periph_ep10_cmd_unsupported(uint8_t *msg, uint8_t *reply)   /* 5ae5 */
{
    return 0xff03;
}

void periph_ep10_result_noop(void) { }   /* 5af3 */

void periph_ep11_init_mode0_noop(void) { }   /* 5af4 */

void periph_ep11_init_mode1_noop(void) { }   /* 5af5 */

void periph_ep11_init_mode2_noop(void) { }   /* 5af6 */

void periph_ep11_result_noop(void) { }   /* 5af7 */

void periph_ep12_init_mode0_noop(void) { }   /* 5af8 */

void periph_ep12_init_mode1_noop(void) { }   /* 5af9 */

void periph_ep12_init_mode2_noop(void) { }   /* 5afa */

void periph_ep12_result_noop(void) { }   /* 5afb */

void periph_ep13_init_mode0_noop(void) { }   /* 5afc */

void periph_ep13_init_mode1_noop(void) { }   /* 5afd */

void periph_ep13_init_mode2_noop(void) { }   /* 5afe */

void periph_ep13_result_noop(void) { }   /* 5aff */

void periph_ep14_init_mode0_noop(void) { }   /* 5b00 */

void periph_ep14_init_mode1_noop(void) { }   /* 5b01 */

void periph_ep14_init_mode2_noop(void) { }   /* 5b02 */

void periph_ep14_result_noop(void) { }   /* 5b03 */
