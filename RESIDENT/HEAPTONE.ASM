; HEAPTONE.ASM -- heap and tone generator (resident, hand assembly)
;==============================================================================================
; heap_tone.asm -- MTR2 (Nortel Millennium, Z180) NLA1X05 2.12 resident region
; heap wrappers (realloc/calloc/panic-on-fail) and the tone-sequence player
; Placement: CODE linked at 0b6eh (ROM 0x0b6e-0x0cbb, 334 B), logical == physical.
; Resident routine(s) at 0b6e; the source of record, byte-exact against the ROM.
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
	.extern	_ringbuf_push_byte_stkarg
	.extern	_periph_txq_empty_flag_inc
	.extern	_provision_param_9879
	.extern	_free
	.extern	_malloc
	.extern	_memset
	.extern	_panic_dispatch
	.extern	_realloc
	.extern	_evt_bcast_pending_set
	.extern	_call_tone_state_b
	.extern	_tone_param_9878
	.extern	_ram_u8_92c2
	.extern	_tone_dial_mode
	.extern	_tone_seq_countdown
	.extern	_tone_seq_digit_ptr

;----------------------------------------------------------------------------------------------
; heap_realloc_wrappers  (0b6eh, 36 B)  JP realloc; calloc-style alloc+memset wrapper (0b71), calloc/zero wrappers (0b7b..)
;----------------------------------------------------------------------------------------------
_heap_realloc_wrappers::
	jp	_realloc
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	push	hl
	call	_malloc
	pop	de
	ld	a,l
	or	h
	jr	nz,L0b85
	ret
L0b7b:
	ex	de,hl
	push	hl
	call	_malloc
	pop	de
	ld	a,l
	or	h
	jr	z,L0bb1
L0b85:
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
; heap_alloc_or_panic  (0b92h, 62 B)  realloc wrapper; panic 0x182f on failure; (0bb7.. free-chain helper)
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
	jr	z,L0b7b
	push	de
	push	hl
	call	_realloc
	pop	de
	pop	de
	ld	a,l
	or	h
	jr	nz,L0bbc
L0bb1:
	ld	hl,182fh
	jp	_panic_dispatch
L0bb7:
	ld	a,l
	or	h
	jp	nz,_free
L0bbc:
	ret
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	a,l
	or	h
	jp	z,L0bbc
	ld	b,0h
	ld	e,(hl)
	ld	(hl),b
	inc	hl
	ld	d,(hl)
	ld	(hl),b
	ex	de,hl
	push	hl
	call	L0bb7
	pop	hl
	ret
_tbl_0bd6::
	; 16-byte lookup table
	.db	0h,1h,2h,3h,4h,5h,6h,7h
	.db	8h,9h,0ah,0bh,0ch,0dh,0eh,0fh

;----------------------------------------------------------------------------------------------
; call_tone_state_b_set_flag  (0be0h, 9 B)  store HL (digit string) at 9057, call_tone_state_b (9056)=1 (tone sequence start)
;----------------------------------------------------------------------------------------------
_call_tone_state_b_set_flag::
	ld	(_tone_seq_digit_ptr),hl
	ld	a,1h
	ld	(_call_tone_state_b),a
	ret

;----------------------------------------------------------------------------------------------
; tone_dial_post_mode_clear  (0be9h, 12 B)  new in 2.12: clear bit0 of the tone-dial mode byte 9055, then start the
; sequence (call_tone_state_b_set_flag, HL = digit string).  Every 2.12 caller of the 2.11 0be6 entry calls this one.
;----------------------------------------------------------------------------------------------
_tone_dial_post_mode_clear::
	ld	a,(_tone_dial_mode)
	and	0feh
	ld	(_tone_dial_mode),a
	call	_call_tone_state_b_set_flag
	ret

;----------------------------------------------------------------------------------------------
; tone_dial_post_mode_set  (0bf5h, 12 B)  new in 2.12: twin of tone_dial_post_mode_clear that SETS bit0 of 9055; with
; bit0 set, tone_seq_tick also queues each dialled digit (| 0x10) into the 91c3 ring buffer (callers: bank 30 dtmf_sess_*)
;----------------------------------------------------------------------------------------------
_tone_dial_post_mode_set::
	ld	a,(_tone_dial_mode)
	or	1h
	ld	(_tone_dial_mode),a
	call	_call_tone_state_b_set_flag
	ret

;----------------------------------------------------------------------------------------------
; tone_seq_stop  (0c01h, 9 B)  modem_cr3_keep_hi_cr0_clear (stop), call_tone_state_b (9056)=0
;----------------------------------------------------------------------------------------------
_tone_seq_stop::
	call	_modem_cr3_keep_hi_cr0_clear
	ld	a,0h
	ld	(_call_tone_state_b),a
	ret

;----------------------------------------------------------------------------------------------
; tone_seq_tick  (0c0ah, 178 B)  call_tone_state_b (9056) state machine stepping a 0-terminated tone string via far calls;
; 2.12: with 9055 bit0 set each digit is also pushed into the 91c3 ring buffer (if its count byte < 0xa0) and the buffer kicked
;----------------------------------------------------------------------------------------------
_tone_seq_tick::
	ld	a,(_call_tone_state_b)
	cp	0h
	jp	z,L0cbb
	cp	1h
	jr	z,L0c30
	cp	2h
	jr	z,L0c88
	cp	3h
	jr	z,L0c9d
	cp	4h
	jr	z,L0c9d
	ld	a,0h
	ld	(_call_tone_state_b),a
	ld	hl,2030h		; literal 2030 (unchanged from 2.11; 2.12 CONST pool address)
	push	hl
	call	_error_report
	pop	hl
	ret
L0c30:
	ld	hl,(_tone_seq_digit_ptr)
	ld	a,(hl)
L0c34:
	cp	0dh
	jr	z,L0c7c
	ld	e,a
	ld	d,0h
	ld	hl,_tbl_0bd6
	add	hl,de
	ld	l,(hl)
	call	_modem_cr3_set_nib_cr0_bit1
	ld	a,(_tone_dial_mode)		; 2.12: post-dial capture mode (bit0, tone_dial_post_mode_set)
	and	1h
	jr	z,L0c6f
	push	ix
	ld	ix,_ram_u8_92c2		; 91c3 ring buffer (count byte at +2)
	ld	a,(ix+2h)
	cp	0a0h
	jr	nc,L0c6d
	ld	hl,(_tone_seq_digit_ptr)
	ld	a,(hl)
	or	10h
	ld	l,a
	ld	h,0h
	push	hl
	ld	hl,_ram_u8_92c2
	push	hl
	call	_ringbuf_push_byte_stkarg
	pop	hl
	pop	hl
	call	_periph_txq_empty_flag_inc
L0c6d:
	pop	ix
L0c6f:
	ld	a,2h
	ld	(_call_tone_state_b),a
	ld	a,(_provision_param_9879)
	ld	(_tone_seq_countdown),a
	jr	L0cbb
L0c7c:
	ld	a,0c8h
	ld	(_tone_seq_countdown),a
	ld	a,4h
	ld	(_call_tone_state_b),a
	jr	L0cbb
L0c88:
	ld	hl,_tone_seq_countdown
	dec	(hl)
	jr	nz,L0cbb
	ld	a,3h
	ld	(_call_tone_state_b),a
	ld	a,(_tone_param_9878)
	ld	(_tone_seq_countdown),a
	call	_modem_cr3_keep_hi_cr0_clear
	ret
L0c9d:
	ld	hl,_tone_seq_countdown
	dec	(hl)
	jr	nz,L0cbb
	ld	hl,(_tone_seq_digit_ptr)
	inc	hl
	ld	(_tone_seq_digit_ptr),hl
	ld	hl,(_tone_seq_digit_ptr)
	ld	a,(hl)
	and	a
	jr	nz,L0c34
	ld	a,0h
	ld	(_call_tone_state_b),a
	ld	l,4h
	call	_evt_bcast_pending_set
L0cbb:
	ret
	.end
