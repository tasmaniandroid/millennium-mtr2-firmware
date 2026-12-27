; INIT.ASM -- from src/flash1/dl_a/dla_init.asm
;==============================================================================================
; dla_init.asm -- FLASH1 image A (boot loader): cold-start hardware initialisation and the boot decision,
; watchdog kick, critical-section helpers, the configuration-EEPROM bit-bang primitives (93C46 class on the
; port 40/41/42 latches, the application's eeprom_* routines), the RAM-resident sector-switch code (DATA
; segment, copied to RAM by the start chain, runs from RAM while the reset window is re-mapped) and the
; image's RAM cells (BSS; the port-40 latch shadow shares its 8002h address with the application).
; Hand-written assembly; C-callable entries use the SC180 stack ABI (arg1 in HL, arg2.. at (ix+6),(ix+8)).
;==============================================================================================
	.z180
	.cseg
	.dseg
	.bseg
	.defseg	IOSHADOW,data
	.cseg
	.extern	_eeprom_signature_valid
	.extern	_eecfg_read_dla_sel
	.extern	_trap_restart

;----------------------------------------------------------------------------------------------
; dl_hw_init  (046dh)  cold start (C = reset code): DATA image copy, Z180 peripherals off, latches to their
;   reset values, cells cleared, I = 1 (vector table at 0100), then the boot decision:
;   EEPROM signature valid -> boot the download agent copy named by the EEPROM (sector D or E),
;   otherwise -> boot the application (sector 6).  Both run from the RAM-resident code below.
;----------------------------------------------------------------------------------------------
_dl_hw_init::
	ld	bc,sgsz DATA
	ld	a,b
	or	c
	jr	z,L047c
	ld	de,sgst DATA
	ld	hl,sgat DATA
	ldir
L047c:
	ld	a,0h
	out0	(1fh),a
	call	_wdog_kick
	xor	a
	out0	(10h),a
	out0	(3fh),a
	out0	(34h),a
	out0	(30h),a
	out0	(4h),a
	out0	(5h),a
	out0	(0h),a
	out0	(2h),a
	out0	(1h),a
	out0	(3h),a
	im	1
	ld	a,c
	ld	(_reset_code),a
	ld	a,7h
	out0	(0ah),a
	ld	a,0c9h
	out0	(31h),a
	ld	a,0h
	ld	(_ring_flags),a
	ld	(_dl_spare_flag),a
	ld	(_nmi_latch),a
	ld	(_int2_in_service),a
	ld	(_itc_shadow),a
	ld	(_int2_mask_ticks),a
	ld	a,1h
	ld	(_crit_nest),a
	ld	a,80h
	ld	(_port40_out_shadow),a
	out	(40h),a
	ld	a,81h
	out	(44h),a
	ld	a,0ffh
	ld	(_port41_out_shadow),a
	out	(41h),a
	ld	a,2eh
	ld	(_eeprom_ctrl_shadow),a
	out	(42h),a
	ld	a,40h
	ld	(_ctrl43_out_shadow),a
	out	(43h),a
	ld	a,0h
	out	(0c1h),a
	ld	a,60h
	out	(0c2h),a
	call	_wdog_kick
	xor	a
	ld	(_crit_nest),a
	ld	a,1h
	ld	i,a
	ld	a,(_eeprom_ctrl_shadow)
	and	0efh
	ld	(_eeprom_ctrl_shadow),a
	out	(42h),a
	call	_wdog_kick
	ld	sp,0fffeh
	call	_eeprom_signature_valid
	or	a
	jr	nz,L051d
	ld	hl,0h
	push	hl
	call	_dl_ram_boot_app
	ret
L051d:
	ld	hl,_dla_select
	push	hl
	call	_eecfg_read_dla_sel
	pop	hl
	ld	a,(_dla_select)
	call	_dl_ram_boot_dla
L052b:
	jp	L052b

;----------------------------------------------------------------------------------------------
; wdog_kick  (052eh)  pulse port-63 bit7 (watchdog input)
;----------------------------------------------------------------------------------------------
_wdog_kick::
	ld	a,(_port63_out_shadow)
	or	80h
	out0	(63h),a
	nop
	nop
	and	7fh
	out0	(63h),a
	ret

;----------------------------------------------------------------------------------------------
; crit_exit_keep_ix  (053eh)  EI unless inside an interrupt (crit_nest)
;----------------------------------------------------------------------------------------------
_crit_exit_keep_ix::
	push	af
	ld	a,(_crit_nest)
	and	a
	jr	nz,L0546
	ei
L0546:
	pop	af
	ret

;----------------------------------------------------------------------------------------------
; irq_disable  (0548h)
;----------------------------------------------------------------------------------------------
_irq_disable::
	di
	ret

;----------------------------------------------------------------------------------------------
; ring_flag0_set / ring_flag0_clear  (054ah, 0556h)  ring_flags bit0 (NMI latch enable); the clear
;   restarts with trap code 2 when an NMI was latched meanwhile
;----------------------------------------------------------------------------------------------
_ring_flag0_set::
	di
	push	af
	ld	a,(_ring_flags)
	or	1h
	ld	(_ring_flags),a
	pop	af
	ret
_ring_flag0_clear::
	ld	a,(_ring_flags)
	and	0feh
	ld	(_ring_flags),a
	ld	a,(_nmi_latch)
	and	a
	jr	z,_crit_exit_keep_ix
	ld	l,2h
	jp	_trap_restart

;----------------------------------------------------------------------------------------------
; version string "V1.0" (0569h) and its copier (056dh): 4 characters to (HL)
;----------------------------------------------------------------------------------------------
_version_str::
	.db	"V1.0"
_version_str_copy::
	ld	de,_version_str
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	ld	a,(de)
	ld	(hl),a
	ret

;----------------------------------------------------------------------------------------------
; eeprom_commit_delay  (057fh)  write-cycle wait (2000 delay loops) ; delay_loop_hl (0588h)
;----------------------------------------------------------------------------------------------
_eeprom_commit_delay::
	di
	ld	hl,7d0h
	call	_delay_loop_hl
	ei
	ret
_delay_loop_hl::
	nop
	nop
	nop
	push	hl
	pop	hl
	dec	hl
	ld	a,h
	or	l
	jr	nz,_delay_loop_hl
	ret

;----------------------------------------------------------------------------------------------
; eeprom_read_words (0593h)  HL = dst, (ix+6) = byte count: read words 0.. into dst
; eeprom_read_words_rel (05ach)  HL = buf, (ix+6) = byte offset: read the word at that offset into buf[offset]
;----------------------------------------------------------------------------------------------
_eeprom_read_words::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	a,e
	inc	a
	and	a,0feh
	ld	b,a
	ld	c,0h
	jr	L05c2
_eeprom_read_words_rel::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	d,0h
	add	hl,de
	ld	b,2h
	ld	c,e
L05c2:
	ex	de,hl
L05c3:
	push	bc
	ld	a,80h
	call	_eeprom_send_cmd
	di
	ld	a,(_port41_out_shadow)
	and	a,0feh
	ld	(_port41_out_shadow),a
	out0	(41h),a
	ld	b,11h
	ld	hl,0h
L05da:
	in0	a,(40h)
	rrca
	rrca
	rrca
	rrca
	adc	hl,hl
	call	_eeprom_clock_bit
	dec	b
	jr	nz,L05da
	call	_eeprom_deselect
	ld	a,h
	ld	(de),a
	inc	de
	ld	a,l
	ld	(de),a
	inc	de
	pop	bc
	inc	c
	inc	c
	dec	b
	dec	b
	jp	nz,L05c3
	ret

;----------------------------------------------------------------------------------------------
; eeprom_erase_all  (05fbh)  L = 0: EWEN then ERAL; else EWDS  (unreferenced in this image)
;----------------------------------------------------------------------------------------------
_eeprom_erase_all::
	ld	a,l
	and	a,a
	jr	nz,L0612
	ld	a,30h
	ld	c,0h
	call	_eeprom_send_cmd
	call	_eeprom_deselect
	ld	a,20h
	ld	c,0h
	call	_eeprom_send_cmd
	jr	_eeprom_deselect
L0612:
	ld	a,0h
	ld	c,0h
	call	_eeprom_send_cmd
	jr	_eeprom_deselect

;----------------------------------------------------------------------------------------------
; eeprom_write_word  (061bh)  HL = mode, (ix+6) = buf, (ix+8) = byte offset:
;   mode 0: EWEN, then WRITE the word buf[offset..offset+1] at that offset; else EWDS
;----------------------------------------------------------------------------------------------
_eeprom_write_word::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	ld	a,l
	and	a,a
	jr	nz,L0655
	ld	a,30h
	push	bc
	call	_eeprom_send_cmd
	call	_eeprom_deselect
	pop	bc
	ex	de,hl
	ld	b,0h
	add	hl,bc
	ld	d,(hl)
	inc	hl
	ld	e,(hl)
	ld	a,40h
	call	_eeprom_send_cmd
	ex	de,hl
	call	_eeprom_shift_out_word
	ld	h,l
	call	_eeprom_shift_out_word
	jr	_eeprom_deselect
L0655:
	ld	a,0h
	ld	c,0h
	call	_eeprom_send_cmd

;----------------------------------------------------------------------------------------------
; eeprom_deselect  (065ch)  DI low, CS (port 40 bit6) low, one clock, leave the critical section
;----------------------------------------------------------------------------------------------
_eeprom_deselect::
	di
	ld	a,(_port41_out_shadow)
	and	a,0feh
	ld	(_port41_out_shadow),a
	out0	(41h),a
	ld	a,(_port40_out_shadow)
	and	a,0bfh
	ld	(_port40_out_shadow),a
	out0	(40h),a
	call	_eeprom_clock_bit
	jp	_crit_exit_keep_ix

;----------------------------------------------------------------------------------------------
; eeprom_clock_bit  (0679h)  pulse SK (control latch 42 bit7) ; eeprom_sk_low (068ah)
;----------------------------------------------------------------------------------------------
_eeprom_clock_bit::
	di
	ld	a,(_eeprom_ctrl_shadow)
	or	a,80h
	out0	(42h),a
	nop
	nop
	and	a,7fh
	out0	(42h),a
	ret
_eeprom_sk_low::
	di
	ld	a,(_eeprom_ctrl_shadow)
	and	a,7fh
	ld	(_eeprom_ctrl_shadow),a
	out0	(42h),a
	nop
	nop
	ret

;----------------------------------------------------------------------------------------------
; eeprom_send_cmd  (0699h)  A = opcode bits, C = byte offset: CS high, start bit, opcode + 6-bit word address
;----------------------------------------------------------------------------------------------
_eeprom_send_cmd::
	ld	h,a
	xor	a,a
	srl	c
	srl	c
	rra
	srl	c
	rra
	ld	l,a
	ld	a,h
	or	a,c
	ld	h,a
	di
	call	_eeprom_sk_low
	ld	a,(_port40_out_shadow)
	or	a,40h
	ld	(_port40_out_shadow),a
	out0	(40h),a
	di
	ld	a,(_port41_out_shadow)
	and	a,0feh
	ld	(_port41_out_shadow),a
	out0	(41h),a
	call	_eeprom_clock_bit
	ld	a,1h
	ld	b,a
	call	_eeprom_shift_out_bits
	call	_eeprom_shift_out_word
	ld	a,2h
	ld	b,a
	ld	h,l
	jp	_eeprom_shift_bit_loop

;----------------------------------------------------------------------------------------------
; eeprom_shift_out_word (06d5h) H = 8 bits msb first ; eeprom_shift_bit_loop (06d7h) B = count ;
; eeprom_shift_out_bits (06dbh) A = bit, B = count: DI (port 41 bit0) + SK pulse per bit
;----------------------------------------------------------------------------------------------
_eeprom_shift_out_word::
	ld	b,8h
_eeprom_shift_bit_loop::
	xor	a,a
	rl	h
	adc	a,a
_eeprom_shift_out_bits::
	ld	c,a
	di
	ld	a,(_port41_out_shadow)
	and	a,0feh
	or	a,c
	ld	(_port41_out_shadow),a
	out0	(41h),a
	call	_eeprom_clock_bit
	dec	b
	jr	nz,_eeprom_shift_bit_loop
	ret

;==============================================================================================
; RAM-resident code (DATA segment; its ROM image follows the veneer table, the start chain copies it to RAM):
; re-map the reset window through port C0 and restart at 0 in the selected flash sector.
;==============================================================================================
	.dseg
;----------------------------------------------------------------------------------------------
; dl_ram_boot_app  (RAM; called with one pushed argument)  sector 6 = the application chip, JP 0
;----------------------------------------------------------------------------------------------
_dl_ram_boot_app::
	di
	ld	a,(_port_c0_shadow)
	or	6h
	out0	(0c0h),a
	pop	hl
	pop	hl
	jp	0h
	ret
;----------------------------------------------------------------------------------------------
; dl_ram_boot_dla  (RAM; A = download-agent select byte)  0 -> sector 1 (D), else sector 2 (E), JP 0
;----------------------------------------------------------------------------------------------
_dl_ram_boot_dla::
	or	a
	jr	nz,L0ab9
	ld	a,(_port_c0_shadow)
	and	0f8h
	or	1h
	out0	(0c0h),a
	jp	0h
L0ab9:
	ld	a,(_port_c0_shadow)
	and	0f8h
	or	2h
	out0	(0c0h),a
	jp	0h
	ret

;==============================================================================================
; RAM cells (BSS, after the banking runtime's save area)
;==============================================================================================
	.bseg
_reset_code::		.ds	1	; fa28  C at reset entry (1 = RST0)
_crit_nest::		.ds	1	; fa29  1 while inside an interrupt
_ring_flags::		.ds	1	; fa2a  bit0: NMI latch enable
_dl_spare_flag::	.ds	1	; fa2b  cleared at cold start, not read in this image
_nmi_latch::		.ds	1	; fa2c
			.ds	10	; fa2d-fa36 not referenced in this image
_int2_in_service::	.ds	1	; fa37
			.ds	4	; fa38-fa3b not referenced in this image
_itc_shadow::		.ds	1	; fa3c
_int2_mask_ticks::	.ds	1	; fa3d
_dla_select::		.ds	1	; fa3e  EEPROM byte 72h: download-agent copy to boot
_port41_out_shadow::	.ds	1	; fa3f
_eeprom_ctrl_shadow::	.ds	1	; fa40  control latch 42
_ctrl43_out_shadow::	.ds	1	; fa41
_port63_out_shadow::	.ds	1	; fa42
_port_c0_shadow::	.ds	1	; fa43  reset-window sector select latch
_eeprom_image_buf::	.ds	9ch	; fa44  RAM copy of the 78-word configuration EEPROM

;==============================================================================================
; I/O latch shadow shared with the application (RAM at 8000h)
;==============================================================================================
	.seg	IOSHADOW
			.ds	2
_port40_out_shadow::	.ds	1	; 8002
	.end
