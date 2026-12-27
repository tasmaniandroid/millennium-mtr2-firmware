/* MDMREG.C -- Modem chip register access: init, CR0/CR1/CR3 writes, receive/transmit mode.
 * 0 C function(s), 22 assembly routine(s).
 */
/* modem_pulse_reg1 (03:584d) -- hand assembly, ASM\MDMREG.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG.ASI"
#endasm

/* modem_regs_init_full (03:5868) -- hand assembly, ASM\MDMREG_2.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG_2.ASI"
#endasm

/* modem_opt_write (03:5893) -- hand assembly, ASM\MDMREG_3.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG_3.ASI"
#endasm

/* modem_write_cr0_1b (03:58a2) -- hand assembly, ASM\MDMREG_4.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG_4.ASI"
#endasm

/* modem_set_receive (03:58aa) -- hand assembly, ASM\MDMREG_5.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG_5.ASI"
#endasm

/* modem_write_cr1_08_cr0_1b (03:58b2) -- hand assembly, ASM\MDMREG_6.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG_6.ASI"
#endasm

/* modem_set_transmit (03:58c1) -- hand assembly, ASM\MDMREG_7.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG_7.ASI"
#endasm

/* modem_set_tx_var_b (03:58d0) -- hand assembly, ASM\MDMREG_8.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG_8.ASI"
#endasm

/* modem_set_tx_var_c (03:58e6) -- hand assembly, ASM\MDMREG_9.ASI */
#asm
	.cseg
	.include	"ASM\MDMREG_9.ASI"
#endasm

/* modem_write_cr4_05 (03:58fc) -- hand assembly, ASM\MDMRE_10.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_10.ASI"
#endasm

/* modem_write_cr4_0d (03:5904) -- hand assembly, ASM\MDMRE_11.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_11.ASI"
#endasm

/* modem_set_mode_5b (03:590c) -- hand assembly, ASM\MDMRE_12.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_12.ASI"
#endasm

/* modem_write_cr1_08_cr0_5b (03:591b) -- hand assembly, ASM\MDMRE_13.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_13.ASI"
#endasm

/* modem_write_cr3_00 (03:592a) -- hand assembly, ASM\MDMRE_14.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_14.ASI"
#endasm

/* modem_write_cr3_80 (03:5932) -- hand assembly, ASM\MDMRE_15.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_15.ASI"
#endasm

/* modem_cr3_set_nib_cr0_bit1 (03:593a) -- hand assembly, ASM\MDMRE_16.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_16.ASI"
#endasm

/* modem_cr3_keep_hi_cr0_clear (03:595e) -- hand assembly, ASM\MDMRE_17.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_17.ASI"
#endasm

/* modem_reg_read (03:597b) -- hand assembly, ASM\MDMRE_18.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_18.ASI"
#endasm

/* b03_gap_64af (03:59cf) -- hand assembly, ASM\MDMRE_19.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_19.ASI"
#endasm

/* modem_reg_write (03:59df) -- hand assembly, ASM\MDMRE_20.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_20.ASI"
#endasm

/* modem_probe_variant (03:5a24) -- hand assembly, ASM\MDMRE_21.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_21.ASI"
#endasm

/* modem_signal_debounce_tick (03:5a5b) -- hand assembly, ASM\MDMRE_22.ASI */
#asm
	.cseg
	.include	"ASM\MDMRE_22.ASI"
#endasm
