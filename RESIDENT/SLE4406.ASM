; SLE4406.ASM -- SLE4406 card driver (resident, hand assembly)
;==============================================================================================
; sle4406.asm -- MTR2 (Nortel Millennium, Z180) NLA1X05 2.12 resident region
; SLE4406 prepaid-card bit-bang primitives (ports C0-C3), bit helpers
; Placement: CODE linked at 0cbch (ROM 0x0cbc-0x0e04, 329 B), logical == physical.
; Resident routine(s) at 0cbc; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.extern	_card_power_status_flags
	.extern	_card_c3_shadow
	.extern	_card_bus_c1_shadow

;----------------------------------------------------------------------------------------------
; SetSle4406ClockHigh  (0cbch, 10 B)  card SK high (b963 bit3 -> out0 C1)
;----------------------------------------------------------------------------------------------
_SetSle4406ClockHigh::
	ld	hl,_card_bus_c1_shadow
	set	3,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret

;----------------------------------------------------------------------------------------------
; SetSle4406ClockLow  (0cc6h, 10 B)  card SK low (b963 bit3 -> out0 C1)
;----------------------------------------------------------------------------------------------
_SetSle4406ClockLow::
	ld	hl,_card_bus_c1_shadow
	res	3,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret

;----------------------------------------------------------------------------------------------
; card_c2_set_bit2  (0cd0h, 10 B)  b962 bit2 set -> out0 C2 (card line, reset/power)
;----------------------------------------------------------------------------------------------
_card_c2_set_bit2::
	ld	hl,_card_power_status_flags
	set	2,(hl)
	ld	a,(hl)
	out0	(0c2h),a
	ret

;----------------------------------------------------------------------------------------------
; card_c2_clear_bit2  (0cdah, 10 B)  b962 bit2 cleared -> out0 C2
;----------------------------------------------------------------------------------------------
_card_c2_clear_bit2::
	ld	hl,_card_power_status_flags
	res	2,(hl)
	ld	a,(hl)
	out0	(0c2h),a
	ret

;----------------------------------------------------------------------------------------------
; card_c3_clear_bit0  (0ce4h, 10 B)  b961 bit0 cleared -> out0 C3
;----------------------------------------------------------------------------------------------
_card_c3_clear_bit0::
	ld	hl,_card_c3_shadow
	res	0,(hl)
	ld	a,(hl)
	out0	(0c3h),a
	ret

;----------------------------------------------------------------------------------------------
; ResetSle4406Card  (0ceeh, 45 B)  card power/reset line sequence on C2/C1/C3 (ResetSle4406Card)
;----------------------------------------------------------------------------------------------
_ResetSle4406Card::
	ld	hl,_card_power_status_flags
	res	3,(hl)
	ld	a,(hl)
	out0	(0c2h),a
	call	_card_c3_clear_bit0
	call	_SetSle4406ClockLow
	call	_card_c2_clear_bit2
	ld	hl,_card_power_status_flags
	set	3,(hl)
	ld	a,(hl)
	out0	(0c2h),a
	ld	hl,_card_c3_shadow
	di
	set	1,(hl)
	ld	a,(hl)
	out0	(0c3h),a
	res	1,(hl)
	ld	a,(hl)
	out0	(0c3h),a
	ei
	ret

;----------------------------------------------------------------------------------------------
; card_c2_clear_bit3  (0d1bh, 10 B)  b962 bit3 cleared -> out0 C2
;----------------------------------------------------------------------------------------------
_card_c2_clear_bit3::
	ld	hl,_card_power_status_flags
	res	3,(hl)
	ld	a,(hl)
	out0	(0c2h),a
	ret

;----------------------------------------------------------------------------------------------
; card_clock_bit  (0d25h, 23 B)  SetSle4406ClockHigh + 3x TST delay + SetSle4406ClockLow (one SK pulse)
;----------------------------------------------------------------------------------------------
_card_clock_bit::
	call	_SetSle4406ClockHigh
	tst	(hl)
	tst	(hl)
	tst	(hl)
	call	_SetSle4406ClockLow
	ret
;----------------------------------------------------------------------------------------------
; card_bus_c1_clear_bit2  (0d32h, 10 B)  b963 bit2 clear -> out0 C1 (card RST low); called from bank 5a
;----------------------------------------------------------------------------------------------
_card_bus_c1_clear_bit2::
	ld	hl,_card_bus_c1_shadow
	res	2,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret

;----------------------------------------------------------------------------------------------
; card_reset  (0d3ch, 11 B)  b963 bit2 set -> out0 C1 (card RST high)
;----------------------------------------------------------------------------------------------
_card_reset::
	ld	hl,_card_bus_c1_shadow
	set	2,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret

;----------------------------------------------------------------------------------------------
; ReadSle4406CardPresentBit  (0d46h, 15 B)  delay (3x TST) then IN0 C0 bit1 -> A=0/1 (card data-in sample); true entry 0x0d46 (ED-prefixed TST), classification starts 1 byte late
;----------------------------------------------------------------------------------------------
_ReadSle4406CardPresentBit::
	tst	(hl)
	tst	(hl)
	tst	(hl)
	in0	a,(0c0h)
	and	2h
	jr	z,L0d55
	ld	a,1h
L0d55:
	ret

;----------------------------------------------------------------------------------------------
; ReadSle4406Byte  (0d56h, 35 B)  DI, 8x { SK high, delay, sample C0 bit1 into shift reg, SK low }, EI; returns byte
;----------------------------------------------------------------------------------------------
_ReadSle4406Byte::
	ld	b,8h
	di
L0d59:
	in0	c,(0c0h)
	call	_SetSle4406ClockHigh
	sla	e
	srl	d
	tst	(hl)
	tst	(hl)
	call	_SetSle4406ClockLow
	tst	(hl)
	bit	1,c
	jr	z,L0d74
	set	0,e
	set	7,d
L0d74:
	djnz	L0d59
	ei
	ld	a,e
	ret

;----------------------------------------------------------------------------------------------
; card_line_arm  (0d79h, 20 B)  C2 bit2 set, ~5 TST delays, bit2 clear, SK high (arm/strobe)
;----------------------------------------------------------------------------------------------
_card_line_arm::
	call	_card_c2_set_bit2
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	call	_card_c2_clear_bit2
	call	_SetSle4406ClockHigh
	ret

;----------------------------------------------------------------------------------------------
; card_line_reset  (0d8dh, 69 B)  DI; long TST-delay card line reset sequence (cd0/cda/cbc/cc6) per SLE4406 reset timing; EI
;----------------------------------------------------------------------------------------------
_card_line_reset::
	di
	call	_card_c2_set_bit2
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	call	_SetSle4406ClockHigh
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	call	_SetSle4406ClockLow
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	tst	(hl)
	call	_card_c2_clear_bit2
	ei
	ret

;----------------------------------------------------------------------------------------------
; popcount8  (0dd2h, 16 B)  E = number of set bits in L (srl loop)
;----------------------------------------------------------------------------------------------
_popcount8::
	ld	e,0h
	ld	a,0h
L0dd6:
	cp	l
	jr	z,L0de0
	srl	l
	jr	nc,L0dd6
	inc	e
	jr	L0dd6
L0de0:
	ld	a,e
	ret

;----------------------------------------------------------------------------------------------
; __bitmask_n  (0de2h, 35 B)  A = ~(0xFF<<n)-style bit mask of n bits, shifted by E (bit-field helper)
;----------------------------------------------------------------------------------------------
___bitmask_n::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	b,l
	ld	a,0ffh
	tst	b
	jr	z,L0e03
L0df9:
	srl	a
	jr	z,L0e03
	sla	e
	jr	nc,L0df9
	djnz	L0df9
L0e03:
	cpl
	ret
	; 2.12: the 2.11 card-line helpers that followed here (card_c3_line_ops 0dc6, card_rst_high,
	; card_pin_prep_rst_low/_rst_high/_clk_low, card_read_byte_adv 0e1c, card_write_byte 0e2a; 137 B)
	; are gone from the 2.12 ROM; int1_isr_body follows __bitmask_n directly.
	.end
