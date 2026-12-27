/* VFDC.C -- from src/flash1/dl_b/dl_vfd.c */
#pragma SEG(CONST,CODE)
/* dl_vfd.c -- "Download Appl 0.95" image B, logical 1aba-1aff: byte-exact C (SC180 1.60d).
 * Display character output through the port leaves of dlb_vfd.asm; the cursor position is kept in display_cursor_col.
 */
#include "DLB.H"

void dl_vfd_data_out(unsigned char c);
void dl_vfd_cmd_out(unsigned char c);
void dl_busy_wait(unsigned int count);
extern unsigned char display_cursor_col;   /* e08d (dlb_display.c) */

/* write one character at the cursor, cursor advances */
void dl_vfd_putc(unsigned char c)
{
    dl_vfd_data_out(c);
    dl_busy_wait(10);
    display_cursor_col++;
}

/* set the cursor position (display command) */
void dl_vfd_set_cursor(unsigned char pos)
{
    dl_vfd_cmd_out(display_cursor_col = pos);
    dl_busy_wait(4);
}
