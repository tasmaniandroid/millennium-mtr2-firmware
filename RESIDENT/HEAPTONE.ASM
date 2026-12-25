; HEAPTONE.ASM -- heap and tone generator (resident, hand assembly)
;==============================================================================================
; heap_tone.asm -- MTR2 (Nortel Millennium, Z180) NKA1X02 2.11 resident region
; heap wrappers (realloc/calloc/panic-on-fail) and the tone-sequence player
; Placement: CODE linked at 0b74h (ROM 0x0b74-0x0c7c, 265 B), logical == physical.
; Resident routine(s) at 0b74; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.extern	_error_report
	.extern	_modem_cr3_set_nib_cr0_bit1
	.extern	_modem_cr3_keep_hi_cr0_clear
	.extern	_provision_param_9879
	.extern	_free
	.extern	_malloc
	.extern	_memset
	.extern	_panic_dispatch
	.extern	_realloc
	.extern	_evt_bcast_pending_set
	.extern	_call_tone_state_b
	.extern	_tone_param_9878

;----------------------------------------------------------------------------------------------
; heap_realloc_wrappers  (0b74h, 36 B)  JP realloc; calloc-style alloc+memset wrapper (0b77), calloc/zero wrappers (0b81..)
;----------------------------------------------------------------------------------------------
_heap_realloc_wrappers::
	jp	_realloc
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	push	hl
	call	_malloc
	pop	de
	ld	a,l
	or	h
	jr	nz,L0b8b
	ret
L0b81:
	ex	de,hl
	push	hl
	call	_malloc
	pop	de
	ld	a,l
	or	h
	jr	z,L0bb7
L0b8b:
	push	de
	ld	de,0h
	push	de
	push	hl
	call	_memset
	pop	hl
	pop	de
	pop	de
	ret

;----------------------------------------------------------------------------------------------
; heap_alloc_or_panic  (0b98h, 62 B)  realloc wrapper; panic 0x182f on failure; (0bbd.. free-chain helper)
;----------------------------------------------------------------------------------------------
_heap_alloc_or_panic::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	a,l
	or	h
	jr	z,L0b81
	push	de
	push	hl
	call	_realloc
	pop	de
	pop	de
	ld	a,l
	or	h
	jr	nz,L0bc2
L0bb7:
	ld	hl,182fh
	jp	_panic_dispatch
L0bbd:
	ld	a,l
	or	h
	jp	nz,_free
L0bc2:
	ret
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	a,l
	or	h
	jp	z,L0bc2
	ld	b,0h
	ld	e,(hl)
	ld	(hl),b
	inc	hl
	ld	d,(hl)
	ld	(hl),b
	ex	de,hl
	push	hl
	call	L0bbd
	pop	hl
	ret
_tbl_0bd6::
	; 16-byte lookup table
	.db	0h,1h,2h,3h,4h,5h,6h,7h
	.db	8h,9h,0ah,0bh,0ch,0dh,0eh,0fh

;----------------------------------------------------------------------------------------------
; call_tone_state_b_set_flag  (0be6h, 9 B)  store HL at 9124, flag 9123=1 (tone sequence start)
;----------------------------------------------------------------------------------------------
_call_tone_state_b_set_flag::
	ld	(9124h),hl
	ld	a,1h
	ld	(_call_tone_state_b),a
	ret

;----------------------------------------------------------------------------------------------
; tone_seq_stop  (0befh, 9 B)  modem_cr3_keep_hi_cr0_clear (stop), 9123=0
;----------------------------------------------------------------------------------------------
_tone_seq_stop::
	call	_modem_cr3_keep_hi_cr0_clear
	ld	a,0h
	ld	(_call_tone_state_b),a
	ret

;----------------------------------------------------------------------------------------------
; tone_seq_tick  (0bf8h, 117 B)  9123 state machine stepping a 0-terminated tone string via far calls (0xC6D tail)
;----------------------------------------------------------------------------------------------
_tone_seq_tick::
	ld	a,(_call_tone_state_b)
	cp	0h
	jr	z,L0c7c
	cp	1h
	jr	z,L0c1d
	cp	2h
	jr	z,L0c49
	cp	3h
	jr	z,L0c5e
	cp	4h
	jr	z,L0c5e
	ld	a,0h
	ld	(_call_tone_state_b),a
	ld	hl,2030h		; CONST pool 2030
	push	hl
	call	_error_report
	pop	hl
	ret
L0c1d:
	ld	hl,(9124h)
	ld	a,(hl)
L0c21:
	cp	0dh
	jr	z,L0c3d
	ld	e,a
	ld	d,0h
	ld	hl,_tbl_0bd6
	add	hl,de
	ld	l,(hl)
	call	_modem_cr3_set_nib_cr0_bit1
	ld	a,2h
	ld	(_call_tone_state_b),a
	ld	a,(_provision_param_9879)
	ld	(9122h),a
	jr	L0c7c
L0c3d:
	ld	a,0c8h
	ld	(9122h),a
	ld	a,4h
	ld	(_call_tone_state_b),a
	jr	L0c7c
L0c49:
	ld	hl,9122h
	dec	(hl)
	jr	nz,L0c7c
	ld	a,3h
	ld	(_call_tone_state_b),a
	ld	a,(_tone_param_9878)
	ld	(9122h),a
	call	_modem_cr3_keep_hi_cr0_clear
	ret
L0c5e:
	ld	hl,9122h
	dec	(hl)
	jr	nz,L0c7c
	ld	hl,(9124h)
	inc	hl
	ld	(9124h),hl
	ld	hl,(9124h)
	ld	a,(hl)
	and	a
	jr	nz,L0c21
	ld	a,0h
	ld	(_call_tone_state_b),a
	ld	l,4h
	call	_evt_bcast_pending_set
L0c7c:
	ret
	.end
