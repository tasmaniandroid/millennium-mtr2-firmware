; SLE4406.ASM -- SLE4406 card driver (resident, hand assembly)
;==============================================================================================
; sle4406.asm -- MTR2 (Nortel Millennium, Z180) NKA1X02 2.11 resident region
; SLE4406 prepaid-card bit-bang primitives (ports C0-C3), bit helpers
; Placement: CODE linked at 0c7dh (ROM 0x0c7d-0x0e4e, 466 B), logical == physical.
; Resident routine(s) at 0c7d; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.extern	_card_bit_pos
	.extern	_card_power_status_flags
	.extern	_card_c3_shadow
	.extern	_card_bus_c1_shadow

;----------------------------------------------------------------------------------------------
; SetSle4406ClockHigh  (0c7dh, 10 B)  card SK high (b9f3 bit3 -> out0 C1)
;----------------------------------------------------------------------------------------------
_SetSle4406ClockHigh::
	ld	hl,_card_bus_c1_shadow
	set	3,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret

;----------------------------------------------------------------------------------------------
; SetSle4406ClockLow  (0c87h, 10 B)  card SK low (b9f3 bit3 -> out0 C1)
;----------------------------------------------------------------------------------------------
_SetSle4406ClockLow::
	ld	hl,_card_bus_c1_shadow
	res	3,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret

;----------------------------------------------------------------------------------------------
; card_c2_set_bit2  (0c91h, 10 B)  b9f2 bit2 set -> out0 C2 (card line, reset/power)
;----------------------------------------------------------------------------------------------
_card_c2_set_bit2::
	ld	hl,_card_power_status_flags
	set	2,(hl)
	ld	a,(hl)
	out0	(0c2h),a
	ret

;----------------------------------------------------------------------------------------------
; card_c2_clear_bit2  (0c9bh, 10 B)  b9f2 bit2 cleared -> out0 C2
;----------------------------------------------------------------------------------------------
_card_c2_clear_bit2::
	ld	hl,_card_power_status_flags
	res	2,(hl)
	ld	a,(hl)
	out0	(0c2h),a
	ret

;----------------------------------------------------------------------------------------------
; card_c3_clear_bit0  (0ca5h, 10 B)  b9f1 bit0 cleared -> out0 C3
;----------------------------------------------------------------------------------------------
_card_c3_clear_bit0::
	ld	hl,_card_c3_shadow
	res	0,(hl)
	ld	a,(hl)
	out0	(0c3h),a
	ret

;----------------------------------------------------------------------------------------------
; ResetSle4406Card  (0cafh, 45 B)  card power/reset line sequence on C2/C1/C3 (ResetSle4406Card)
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
; card_c2_clear_bit3  (0cdch, 10 B)  b9f2 bit3 cleared -> out0 C2
;----------------------------------------------------------------------------------------------
_card_c2_clear_bit3::
	ld	hl,_card_power_status_flags
	res	3,(hl)
	ld	a,(hl)
	out0	(0c2h),a
	ret

;----------------------------------------------------------------------------------------------
; card_clock_bit  (0ce6h, 23 B)  SetSle4406ClockHigh + 3x TST delay + SetSle4406ClockLow (one SK pulse)
;----------------------------------------------------------------------------------------------
_card_clock_bit::
	call	_SetSle4406ClockHigh
	tst	(hl)
	tst	(hl)
	tst	(hl)
	call	_SetSle4406ClockLow
	ret
;----------------------------------------------------------------------------------------------
; card_bus_c1_clear_bit2  (0cf3h, 10 B)  b9f3 bit2 clear -> out0 C1 (card RST low); called from bank 5a
;----------------------------------------------------------------------------------------------
_card_bus_c1_clear_bit2::
	ld	hl,_card_bus_c1_shadow
	res	2,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret

;----------------------------------------------------------------------------------------------
; card_reset  (0cfdh, 11 B)  b9f3 bit2 set -> out0 C1 (card RST high)
;----------------------------------------------------------------------------------------------
_card_reset::
	ld	hl,_card_bus_c1_shadow
	set	2,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret

;----------------------------------------------------------------------------------------------
; ReadSle4406CardPresentBit  (0d07h, 15 B)  delay (3x TST) then IN0 C0 bit1 -> A=0/1 (card data-in sample); true entry 0x0d07 (ED-prefixed TST), classification starts 1 byte late
;----------------------------------------------------------------------------------------------
_ReadSle4406CardPresentBit::
	tst	(hl)
	tst	(hl)
	tst	(hl)
	in0	a,(0c0h)
	and	2h
	jr	z,L0d16
	ld	a,1h
L0d16:
	ret

;----------------------------------------------------------------------------------------------
; ReadSle4406Byte  (0d17h, 35 B)  DI, 8x { SK high, delay, sample C0 bit1 into shift reg, SK low }, EI; returns byte
;----------------------------------------------------------------------------------------------
_ReadSle4406Byte::
	ld	b,8h
	di
L0d1a:
	in0	c,(0c0h)
	call	_SetSle4406ClockHigh
	sla	e
	srl	d
	tst	(hl)
	tst	(hl)
	call	_SetSle4406ClockLow
	tst	(hl)
	bit	1,c
	jr	z,L0d35
	set	0,e
	set	7,d
L0d35:
	djnz	L0d1a
	ei
	ld	a,e
	ret

;----------------------------------------------------------------------------------------------
; card_line_arm  (0d3ah, 20 B)  C2 bit2 set, ~5 TST delays, bit2 clear, SK high (arm/strobe)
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
; card_line_reset  (0d4eh, 69 B)  DI; long TST-delay card line reset sequence (c91/c9b/c7d/c87) per SLE4406 reset timing; EI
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
; popcount8  (0d93h, 16 B)  E = number of set bits in L (srl loop)
;----------------------------------------------------------------------------------------------
_popcount8::
	ld	e,0h
	ld	a,0h
L0d97:
	cp	l
	jr	z,L0da1
	srl	l
	jr	nc,L0d97
	inc	e
	jr	L0d97
L0da1:
	ld	a,e
	ret

;----------------------------------------------------------------------------------------------
; __bitmask_n  (0da3h, 35 B)  A = ~(0xFF<<n)-style bit mask of n bits, shifted by E (bit-field helper)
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
	jr	z,L0dc4
L0dba:
	srl	a
	jr	z,L0dc4
	sla	e
	jr	nc,L0dba
	djnz	L0dba
L0dc4:
	cpl
	ret

;----------------------------------------------------------------------------------------------
; card_c3_line_ops  (0dc6h, 86 B)  small card-line ops: c3 bit0 clear/set, c2 bit2 clear, c1 bit2 set, composites (0dd0..0e0b) used by card_pin_prep_*
;----------------------------------------------------------------------------------------------
_card_c3_line_ops::
	ld	hl,_card_c3_shadow
	res	0,(hl)
	ld	a,(hl)
	out0	(0c3h),a
	ret
L0dd0:
	ld	hl,_card_c3_shadow
	set	0,(hl)
	ld	a,(hl)
	out0	(0c3h),a
	ret
L0dda:
	ld	hl,_card_bus_c1_shadow
	res	2,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret
_card_rst_high::
	ld	hl,_card_bus_c1_shadow
	set	2,(hl)
	ld	a,(hl)
	out0	(0c1h),a
	ret
; card_pin_prep_rst_low (0deeh): C3 bit0 set, RST low, CLK high
_card_pin_prep_rst_low::
	call	L0dd0
	call	L0dda
	call	_SetSle4406ClockHigh
	ret
; card_pin_prep_rst_high (0df8h): C3 bit0 set, RST high, CLK high
_card_pin_prep_rst_high::
	call	L0dd0
	call	_card_rst_high
	call	_SetSle4406ClockHigh
	ret
; card_pin_prep_clk_low (0e02h): CLK low, RST high, C3 bit0 clear
_card_pin_prep_clk_low::
	call	_SetSle4406ClockLow
	call	_card_rst_high
	call	_card_c3_line_ops
	ret
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	tst	(hl)
	tst	(hl)
	tst	(hl)
	in0	a,(0c0h)
	and	2h
	jr	z,L0e1b
	ld	a,1h
L0e1b:
	ret

;----------------------------------------------------------------------------------------------
; card_read_byte_adv  (0e1ch, 14 B)  ReadSle4406Byte then card_bit_pos (896b) += 8
;----------------------------------------------------------------------------------------------
_card_read_byte_adv::
	call	_ReadSle4406Byte
	ld	hl,(_card_bit_pos)
	ld	de,8h
	add	hl,de
	ld	(_card_bit_pos),hl
	ret

;----------------------------------------------------------------------------------------------
; card_write_byte  (0e2ah, 37 B)  shift out 8 bits MSB-first on card data (SK pulses + 0dda/0de4)
;----------------------------------------------------------------------------------------------
_card_write_byte::
	ld	e,l
	ld	b,8h
L0e2d:
	tst	(hl)
	tst	(hl)
	tst	(hl)
	sla	e
	jr	c,L0e43
	call	_SetSle4406ClockHigh
	call	L0dda
	call	_SetSle4406ClockLow
	djnz	L0e2d
	ret
L0e43:
	call	_SetSle4406ClockHigh
	call	_card_rst_high
	call	_SetSle4406ClockLow
	djnz	L0e2d
	ret
	.end
