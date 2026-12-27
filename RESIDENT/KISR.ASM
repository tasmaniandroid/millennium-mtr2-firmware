; KISR.ASM -- kernel interrupt service routines (resident, hand assembly)
;==============================================================================================
; kern_isr.asm -- MTR2 (Nortel Millennium, Z180) NLA1X05 2.12 resident region
; PRT0 tick ISR and INT2 ISR (sub-tick / periodic task wake)
; Placement: CODE linked at 04bfh (ROM 0x04bf-0x0602, 324 B), logical == physical.
; Resident routine(s) at 04bf; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.include	"ASM\TASKIDSA.INC"	; TASK_<role> kernel task ids (generated per ROM)
	.extern	_ncc_rx_timeout_reset_state
	.extern	_line_signal_poll_p41_bit7
	.extern	_line_signal_poll_p41_2c
	.extern	_dtmf_code_poll
	.extern	_swipe_state_machine
	.extern	_csio_peer_link_fsm
	.extern	_modem_signal_debounce_tick
	.extern	_asci_hook_countdown_call
	.extern	_card_asci0_timeout_tick
	.extern	_coin_uart_periodic_check
	.extern	_asci1_b03_tx_cur
	.extern	_ring_flags
	.extern	_isr_enter_save_regs
	.extern	_isr_exit_restore_regs
	.extern	_ncc_rx_state
	.extern	_os_tick
	.extern	_os_tick32
	.extern	_task_post_evt_nodata
	.extern	_tone_seq_tick
	.extern	_isr_flag_c03c
	.extern	_task_table
	.extern	_ncc_conn_cfg_copy
	.extern	_ram_811c
	.extern	_ram_947b
	.extern	_ram_96fe
	.extern	_ram_u8_cab6
	.extern	_call_0d_line_poll
	.extern	_int2_active
	.extern	_itc_shadow
	.extern	_prt0_prescale
	.extern	_tick100_count

;----------------------------------------------------------------------------------------------
; prt0_tick_isr  (04bfh, 78 B)  PRT0 ISR: clear TIF0, call csio_peer_link_fsm / card_asci0_timeout_tick, /8 prescaler, os_tick (bf3f) / 32-bit tick (bf41/bf43)++
;----------------------------------------------------------------------------------------------
_prt0_tick_isr::
	call	_isr_enter_save_regs
	in0	a,(10h)
	in0	a,(0ch)
	in0	a,(0dh)
	call	_csio_peer_link_fsm
	call	_card_asci0_timeout_tick
	ld	a,(_prt0_prescale)
	inc	a
	cp	8h
	jp	c,L0508
	in0	a,(34h)
	or	4h
	ld	(_itc_shadow),a
	ld	b,a
	ld	a,(_int2_active)
	and	a
	jp	nz,L04ed
	out0	(34h),b
L04ed:
	ld	hl,_tick100_count
	inc	(hl)
	ld	hl,(_os_tick32)
	ld	de,1h
	add	hl,de
	ld	(_os_tick32),hl
	ld	(_os_tick),hl
	jr	nc,L0507
	ld	hl,(_os_tick32+2)
	inc	hl
	ld	(_os_tick32+2),hl
L0507:
	xor	a
L0508:
	ld	(_prt0_prescale),a
	jp	_isr_exit_restore_regs

;----------------------------------------------------------------------------------------------
; int_int2_isr  (050eh, 245 B)  INT2 ISR (vector 0x0102): 100-count sub-tick (bf3d/bf3e) setting TCB flag 0x40 on tasks 1/0, per-N-tick service fan-outs (veneers 485f..4895), the call-state-0x0d line poll (cab6), tone_seq_tick, task_post_evt_
;----------------------------------------------------------------------------------------------
_int_int2_isr::
	di
	push	af
	push	bc
	push	de
	push	hl
	ex	af,af'
	exx
	push	af
	push	bc
	push	de
	push	hl
	push	ix
	push	iy
	ld	a,(_ring_flags)
	or	4h
	ld	(_ring_flags),a
	ld	(_int2_active),a
	in0	a,(34h)
	and	0fbh
	out0	(34h),a
	ld	(_itc_shadow),a
	ld	hl,_tick100_count
	ld	a,(hl)
	and	7fh
	cp	64h
	jp	c,L0556
	sub	64h
	ld	(hl),a
	ld	a,(_isr_flag_c03c)
	inc	a
	ld	(_isr_flag_c03c),a
	ld	ix,_task_table+24
	ld	a,(ix+0h)
	or	40h
	ld	(ix+0h),a
	jr	L057c
L0556:
	cp	19h
	jp	c,L057c
	cp	4bh
	jp	c,L0569
	bit	7,(hl)
	res	7,(hl)
	jp	nz,L0570
	jr	L057c
L0569:
	bit	7,(hl)
	set	7,(hl)
	jp	nz,L057c
L0570:
	ld	ix,_task_table
	ld	a,(ix+0h)
	or	40h
	ld	(ix+0h),a
L057c:
	ei
	ld	a,(_ncc_rx_state)
	and	a
	jr	z,L0595
	ld	hl,_ncc_conn_cfg_copy
	ld	a,(_ram_811c)
	inc	a
	cp	(hl)
	jp	c,L0592
	call	_ncc_rx_timeout_reset_state
	xor	a
L0592:
	ld	(_ram_811c),a
L0595:
	ld	a,(_asci1_b03_tx_cur)
	and	a
	jr	z,L05aa
	dec	a
	ld	(_asci1_b03_tx_cur),a
	and	a
	jr	nz,L05aa
	ld	l,TASK_NCC_L2
	ld	de,20h
	call	_task_post_evt_nodata
L05aa:
	ld	a,(_ram_947b)
	xor	1h
	ld	(_ram_947b),a
	jr	nz,L05c6
	call	_line_signal_poll_p41_bit7
	call	_line_signal_poll_p41_2c
	call	_dtmf_code_poll
	ld	a,(_ram_u8_cab6)
	and	a
	jr	z,L05c6
	call	_call_0d_line_poll
L05c6:
	ld	a,(_ram_96fe)
	inc	a
	cp	5h
	jp	c,L05d3
	call	_swipe_state_machine
	xor	a
L05d3:
	ld	(_ram_96fe),a
	call	_tone_seq_tick
	call	_modem_signal_debounce_tick
	call	_asci_hook_countdown_call
	call	_coin_uart_periodic_check
	di
	xor	a
	ld	(_int2_active),a
	ld	a,(_itc_shadow)
	and	4h
	in0	b,(34h)
	or	b
	out0	(34h),a
	pop	iy
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	exx
	ex	af,af'
	pop	hl
	pop	de
	pop	bc
	pop	af
	ei
	ret
	.end
