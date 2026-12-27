/* DISPLAY.C -- from src/flash1/dl_b/dlb_display.c */
#pragma SEG(CONST,CODE)
/* Download Appl 0.95 (image B): display helpers, tail of the display module
 * (the character write, cursor and delay primitives precede this file in the same module). */
#include <STDINT.H>


extern void dl_vfd_data_out(uint8_t c);          /* display data write, no delay */
extern void dl_busy_wait(uint16_t n);         /* busy-wait loop */
extern void dl_vfd_putc(uint8_t c);          /* write a character at the cursor, advance */
extern void dl_vfd_set_cursor(uint8_t pos);        /* set the cursor position */

extern char dl_str_out_of_service[];                  /* "   Out Of Service   " */
extern char dl_str_blank[];                  /* 20 blanks */
extern uint8_t dl_vfd_spin_chars[];               /* 4 spinner characters */

/* this module's RAM (e08b-e08d; the link places it after the agent cells of dl_agent.c), listed from the highest address
 * down: the compiler emits a module's uninitialised definitions in the reverse of their declaration */
#pragma SEG(BSS,RAM_E000)
uint8_t display_cursor_col;                   /* e08d  cursor column, kept by dl_vfd.c */
uint8_t display_spin_idx;                     /* e08c  0..3 */
uint8_t display_spin_tick;                    /* e08b  wraps to 0 once per spinner step */
#pragma SEG(BSS,BSS)

/* Write s at pos (0 = line 1, 0x14 = line 2) up to column 0x27, then blank through column last. */
void display_puts_pad_to(char *s, uint8_t pos, uint8_t last)
{
    uint8_t col;

    dl_vfd_set_cursor(pos);
    col = pos;
    while (*s) {
        dl_vfd_putc(*s++);
        if (++col > 0x27)
            break;
    }
    while (col++ <= last)
        dl_vfd_putc(' ');
}

void display_state_reset(void)
{
    dl_busy_wait(0x2ee0);
    display_cursor_col = 0;
    display_spin_tick = 0xff;
    display_spin_idx = 0;
}

void display_out_of_service(void)
{
    display_puts_pad_to(dl_str_blank, 0, 0);
    display_puts_pad_to(dl_str_out_of_service, 0x14, 0x26);
}

/* One spinner step at column 0x13 every 256 calls. */
void display_spinner_step(void)
{
    display_spin_tick++;
    if (display_spin_tick == 0) {
        dl_vfd_set_cursor(0x13);
        dl_vfd_data_out(dl_vfd_spin_chars[display_spin_idx]);
        display_spin_idx++;
        display_spin_idx &= 3;
    }
}

/* 64 KB page numbers of the two download-agent sectors (D and E), indexed by dl_nv_alt */
const char dl_dla_page[2] = { 0xd0, 0xe0 };   /* char: SC180 places const char in line with the code */
const char hex_digits[16] = "0123456789ABCDEF";
