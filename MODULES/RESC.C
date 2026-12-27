/* RESC.C -- resident C (linked in the resident part, after the hand assembly, before SC180.LIB) */
#include "TYPES.H"
#include "KERNEL.H"
#include "GLOBALS.H"
/* FW 2.12 NLA1X05 resident C (0e45-0f10): two SC180-compiled functions linked after INT1BODY and before
 * SC180.LIB (CODE).  Not hand assembly: __fent frame / ld sp,ix epilogue and plain SC180 control flow. */
#include "CPUZ180.H"

extern void task_signal(uint16_t task, uint16_t events);   /* resident 071d */

/* 0e45 call_0d_line_poll -- NEW in 2.12.  Called by the INT2 ISR every other tick while ram_u8_cab6 != 0 (in the
 * slot where 2.11 far-called dtmf_timeout_poll_a).  Debounces port 0x41 bit5 into ram_u8_cab3 for the
 * call-state-0x0d engine (bank 54): state 2 counts bit5 up / down to 0 and, at count 5 with the port's low nibble
 * equal to ram_u8_cab5, enters state 1; state 1 counts down on bit5 clear (up to 10 on set) and, once below 5,
 * returns to state 2, clears the count and signals TASK_CALL_STATE event 0x100. */
void call_0d_line_poll(void)
{
    uint8_t line;

    line = inp(0x41);
    switch (ram_u8_cab4) {
    case 0:
        break;
    case 2:
        if (line & 0x20)
            ram_u8_cab3++;
        else if (ram_u8_cab3 != 0)
            ram_u8_cab3--;
        if (ram_u8_cab3 == 5) {
            line &= 0x0f;
            if (line == ram_u8_cab5)
                ram_u8_cab4 = 1;
        }
        break;
    case 1:
        if ((line & 0x20) == 0)
            ram_u8_cab3--;
        else if (ram_u8_cab3 < 10)
            ram_u8_cab3++;
        if (ram_u8_cab3 < 5) {
            ram_u8_cab4 = 2;
            ram_u8_cab3 = 0;
            task_signal(TASK_CALL_STATE, 0x100);
        }
        break;
    }
}

/* 0ee8 portc3_toggle_bit1 -- module HWC3TGL, banked at 4e:7581 in 2.11, resident in 2.12: toggle bit1 of the
 * port-C3 shadow, tracked by card_async_event_flag (set bit + flag=0 when flag==1, else clear bit + flag=1), then
 * write the shadow to port 0xC3 (2.12: out0 directly; 2.11 went through io_port_store_byte). */
void portc3_toggle_bit1(void)
{
    if (card_async_event_flag == 1) {
        card_c3_shadow |= 2;
        card_async_event_flag = 0;
    } else {
        card_c3_shadow &= 0xfd;
        card_async_event_flag = 1;
    }
    out0(0xc3, card_c3_shadow);
}
