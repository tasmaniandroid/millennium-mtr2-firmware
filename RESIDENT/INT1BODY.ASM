; INT1BODY.ASM -- INT1 interrupt handler body (resident, hand assembly)
;==============================================================================================
; int1_body.asm -- MTR2 (Nortel Millennium, Z180) NKA1X02 2.11 resident region
; INT1 service body
; Placement: CODE linked at 0e4fh (ROM 0x0e4f-0x0e8e, 64 B), logical == physical.
; Resident routine(s) at 0e4f; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.include	"ASM\TASKIDSA.INC"	; TASK_<role> kernel task ids (generated per ROM)
	.extern	_coin_task_flag
	.extern	_coin_uart_rx_event_post
	.extern	_coin_uart_tx_next_or_dis
	.extern	_task_post_evt_nodata

;----------------------------------------------------------------------------------------------
; int1_isr_body  (0e4fh, 64 B)  INT1 service body: IN0 status, error-bit (0x10/0x21/0x0f) decode, set 8f93 flags, post event task 0x1b via task_post_evt_nodata (0733)
;----------------------------------------------------------------------------------------------
_int1_isr_body::
	in0	a,(0e5h)
	out0	(0e7h),a
	ld	b,a
	and	10h
	jr	nz,L0e7e
	ld	a,b
	and	21h
	jr	z,L0e7e
	ld	a,b
	and	0fh
	call	nz,_coin_uart_rx_event_post
	in0	a,(0e7h)
	and	20h
	ret	z
	ld	a,(_coin_task_flag)
	and	1h
	ld	b,a
	in0	a,(0e1h)
	and	2h
	xor	b
	jp	po,L0e7e
	call	_coin_uart_tx_next_or_dis
	ret
L0e7e:
	ld	a,(_coin_task_flag)
	set	1,a
	ld	(_coin_task_flag),a
	ld	l,TASK_PERIPH_POLL
	ld	de,800h
	call	_task_post_evt_nodata
	ret
	.end
