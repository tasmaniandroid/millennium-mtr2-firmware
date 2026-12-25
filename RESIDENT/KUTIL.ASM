; KUTIL.ASM -- kernel utility routines (resident, hand assembly)
;==============================================================================================
; kern_util.asm -- MTR2 (Nortel Millennium, Z180) NKA1X02 2.11 resident region
; scheduler-locked counter/snapshot helpers, checksum, busy delays
; Placement: CODE linked at 09eeh (ROM 0x09ee-0x0b73, 390 B), logical == physical.
; Resident routine(s) at 09ee; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.extern	_timer_now
	.extern	_sched_lock
	.extern	_sched_unlock

;----------------------------------------------------------------------------------------------
; sched_locked_copy4_inc_u32  (09eeh, 60 B)  4-byte counter +1 snapshot into c005, copied back under sched_lock (batch3)
;----------------------------------------------------------------------------------------------
_sched_locked_copy4_inc_u32::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	a,4h
	jr	L0a14

;----------------------------------------------------------------------------------------------
; sched_locked_copy3_inc_u32_alt  (0a02h, 58 B)  3-byte variant of 09ee
;----------------------------------------------------------------------------------------------
_sched_locked_copy3_inc_u32_alt::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	a,3h
L0a14:
	push	ix
	push	hl
	pop	ix
	ld	l,(ix+0h)
	ld	h,(ix+1h)
	ld	bc,1h
	add	hl,bc
	ld	(_timer_now),hl
	ld	l,(ix+2h)
	ld	h,(ix+3h)
	ld	bc,0h
	adc	hl,bc
	ld	(_timer_now+2),hl
	push	ix
	pop	hl
	pop	ix
	ld	b,a
	jr	L0a76

;----------------------------------------------------------------------------------------------
; sched_locked_snapshot4  (0a3ch, 20 B)  delay loops then copy 4 bytes from c005 under sched_lock (timer helper) (batch3)
;----------------------------------------------------------------------------------------------
_sched_locked_snapshot4::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	b,4h
	jr	L0a76

;----------------------------------------------------------------------------------------------
; sched_locked_snapshot3  (0a50h, 20 B)  3-byte variant of 0a3c (batch3)
;----------------------------------------------------------------------------------------------
_sched_locked_snapshot3::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	b,3h
	jr	L0a76

;----------------------------------------------------------------------------------------------
; sched_locked_snapshot2  (0a64h, 67 B)  2-byte variant of 0a3c (batch3)
;----------------------------------------------------------------------------------------------
_sched_locked_snapshot2::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	b,2h
L0a76:
	ld	a,(de)
	push	de
	ld	d,h
	ld	e,l
	ld	c,b
	ld	b,0h
	push	bc
	call	_busy_delay_loop_a
	pop	bc
	ld	hl,_timer_now
	push	bc
	call	_busy_delay_loop_b
	pop	bc
	ex	de,hl
	ld	e,c
	pop	bc
	call	_sched_lock
	ld	(bc),a
	jr	L0a96
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	call	_sched_lock
L0a96:
	ld	c,e
	ld	b,0h
	ld	de,_timer_now
	ex	de,hl
	ld	a,c
	and	a
	jr	nz,L0aa2
	nop
L0aa2:
	ldir
	jp	_sched_unlock

;----------------------------------------------------------------------------------------------
; sched_locked_store8_clear_u16  (0aa7h, 37 B)  store byte, clear u16 at p4 under sched_lock (batch3)
;----------------------------------------------------------------------------------------------
_sched_locked_store8_clear_u16::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	call	_sched_lock
	ld	(hl),e
	ld	a,c
	or	b
	jr	z,L0ac9
	xor	a
	ld	(bc),a
	inc	bc
	ld	(bc),a
L0ac9:
	jp	_sched_unlock

;----------------------------------------------------------------------------------------------
; inc_u16_at  (0acch, 36 B)  16-bit increment of word at ptr, under sched_lock (stat counters) (~87) [tentative]
;----------------------------------------------------------------------------------------------
_inc_u16_at::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	a,(de)
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	dec	hl
	sub	c
	sub	b
	inc	bc
	add	a,c
	add	a,b
	call	_sched_lock
	ld	(de),a
	ld	(hl),c
	inc	hl
	ld	(hl),b
	jp	_sched_unlock

;----------------------------------------------------------------------------------------------
; sched_locked_delta_update  (0af0h, 34 B)  sched_lock; *p3 = (*p3-*HL)+p4; *HL=p4 (batch3)
;----------------------------------------------------------------------------------------------
_sched_locked_delta_update::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	ld	a,(de)
	ld	b,(hl)
	sub	b
	add	a,c
	call	_sched_lock
	ld	(de),a
	ld	(hl),c
	jp	_sched_unlock

;----------------------------------------------------------------------------------------------
; sum8_buf  (0b12h, 26 B)  8-bit additive checksum over a buffer (~20) [tentative]
;----------------------------------------------------------------------------------------------
_sum8_buf::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	xor	a
	ld	c,e
	ld	b,d
	call	_busy_delay_loop_b
	ld	l,a
	ld	h,0h
	ret

;----------------------------------------------------------------------------------------------
; delay_then_store_byte  (0b2ch, 31 B)  read *p, delay via 0b57, store back; returns byte
;----------------------------------------------------------------------------------------------
_delay_then_store_byte::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	ld	a,(de)
	call	_busy_delay_loop_b
	ld	(de),a
	ld	l,a
	ld	h,0h
	ret

;----------------------------------------------------------------------------------------------
; busy_delay_loop_a  (0b4bh, 12 B)  decrement-to-zero spin loop (batch3)
;----------------------------------------------------------------------------------------------
_busy_delay_loop_a::
	push	de
L0b4c:
	sub	(hl)
	inc	hl
	dec	bc
	ld	e,a
	ld	a,b
	or	c
	ld	a,e
	jr	nz,L0b4c
	pop	de
	ret

;----------------------------------------------------------------------------------------------
; busy_delay_loop_b  (0b57h, 12 B)  decrement-to-zero spin loop (batch3)
;----------------------------------------------------------------------------------------------
_busy_delay_loop_b::
	push	de
L0b58:
	add	a,(hl)
	inc	hl
	dec	bc
	ld	e,a
	ld	a,b
	or	c
	ld	a,e
	jr	nz,L0b58
	pop	de
	ret

;----------------------------------------------------------------------------------------------
; delay_loop  (0b63h, 17 B)  busy-wait timing loop (HL=count; VFD bus timing) (~15)
;----------------------------------------------------------------------------------------------
_delay_loop::
	nop
	nop
	nop
	push	hl
	pop	hl
	nop
	nop
	push	hl
	pop	hl
	push	hl
	pop	hl
	dec	hl
	ld	a,h
	or	l
	jr	nz,_delay_loop
	ret
	.end
