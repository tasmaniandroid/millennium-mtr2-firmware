/* CNUART.C -- Coin UART rx event post, tx irq enable/next/disable, periodic check.
 * Window 03, logical 695A-6A33; 0 C function(s), 4 assembly routine(s).
 */
/* coin_uart_rx_event_post (03:695a) -- hand assembly, ASM\CNUART.ASI */
#asm
	.cseg
	.include	"ASM\CNUART.ASI"
#endasm

/* coin_uart_tx_irq_enable (03:6987) -- hand assembly, ASM\CNUART_2.ASI */
#asm
	.cseg
	.include	"ASM\CNUART_2.ASI"
#endasm

/* coin_uart_tx_next_or_dis (03:6999) -- hand assembly, ASM\CNUART_3.ASI */
#asm
	.cseg
	.include	"ASM\CNUART_3.ASI"
#endasm

/* coin_uart_periodic_check (03:69b5) -- hand assembly, ASM\CNUART_4.ASI */
#asm
	.cseg
	.include	"ASM\CNUART_4.ASI"
#endasm
