; CRT0.ASM -- from src/flash1/dl_a/dla_crt0.asm
;==============================================================================================
; dla_crt0.asm -- FLASH1 image A (boot loader, reset-window sector C): reset/RST vectors, NMI, Z180 IM2
; interrupt vector table at 0100, cold start chain (Cstart shape: __bank_init, DATA copy, trap check),
; interrupt service entries.  CODE linked at 0000; the library and the C follow at 0400.
; Hand-written assembly in the shape of the application's resident crt0 (entries share tails, fall through).
;==============================================================================================
	.z180
	.cseg
	.dseg
	.bseg
	.cseg
	.extern	__bank_init
	.extern	_dl_hw_init
	.extern	_port40_out_shadow
	.extern	_crit_nest
	.extern	_ring_flags
	.extern	_nmi_latch
	.extern	_int2_in_service
	.extern	_itc_shadow
	.extern	_int2_mask_ticks

;----------------------------------------------------------------------------------------------
; RST0  (0000h)  reset vector: DI, C = reset code 1, JP dl_init
;----------------------------------------------------------------------------------------------
_RST0::
	di
	ld	c,1h
	jp	_dl_init
	.ds	2			; erased

;----------------------------------------------------------------------------------------------
; RST1..RST7  trap entries: L = trap code (8 or 7), restart through the start chain
;----------------------------------------------------------------------------------------------
_RST1::
	ld	l,8h
	jp	_start_data_init
	.ds	3
_RST2::
	ld	l,8h
	jp	_start_data_init
	.ds	3
_RST3::
	ld	l,7h
	jp	_start_data_init
	.ds	3
_RST4::
	ld	l,7h
	jp	_start_data_init
	.ds	3
_RST5::
	ld	l,7h
	jp	_start_data_init
	.ds	3
_RST6::
	ld	l,7h
	jp	_start_data_init
	.ds	3
_RST7::
	jp	_start_data_init
	.ds	66h-3bh			; erased up to the NMI vector

;----------------------------------------------------------------------------------------------
; NMI_ISR  (0066h)  NMI: I == 0 (not started) -> trap delay path; ring_flags bit0 set -> latch, return;
;                   else trap code 2 restart
;----------------------------------------------------------------------------------------------
_NMI_ISR::
	di
	push	hl
	ld	l,2h
	push	af
	ld	a,i
	and	a
	jp	z,_trap_delay
	ld	a,(_ring_flags)
	tst	1h
	jp	z,_trap_restart
	ld	(_nmi_latch),a
	ld	(_crit_nest),a
	pop	af
	pop	hl
	ret
	.ds	100h-83h		; erased up to the vector table

;----------------------------------------------------------------------------------------------
; Z180 internal interrupt vector table (0100h; I = 1, IL = 0): INT1 INT2 PRT0 PRT1 DMA0 DMA1 CSIO ASCI0 ASCI1
;----------------------------------------------------------------------------------------------
_int_vectors::
	.dw	_int1_trap
	.dw	_int2_isr
	.dw	_prt0_tick_isr
	.dw	_prt1_isr_exit_only
	.dw	_dma0_isr
	.dw	_dma1_isr
	.dw	_csio_isr
	.dw	_asci0_isr
	.dw	_asci1_isr

;----------------------------------------------------------------------------------------------
; dl_init  (0112h)  reset entry: SP, latch 41 = 80h, refresh off, then the banked-program MMU set-up
;                   (__bank_init continues at start_data_init)
;----------------------------------------------------------------------------------------------
_dl_init::
	ld	sp,0fffeh
	ld	a,80h
	out0	(41h),a
	xor	a
	out0	(36h),a
	ld	hl,_start_data_init
	jp	__bank_init

;----------------------------------------------------------------------------------------------
; start_data_init  (0124h)  copy the initialised DATA image (RAM-resident sector-switch code) from ROM,
;                           then: I != 0 (already started: trap/RST entry) -> trap code 7 restart, else cold start
;----------------------------------------------------------------------------------------------
_start_data_init::
	ld	bc,sgsz DATA
	ld	a,b
	or	c
	jr	z,L0133
	ld	de,sgst DATA
	ld	hl,sgat DATA
	ldir
L0133:
	ex	af,af'
	ld	a,i
	and	a
	jr	nz,_trap_code7
	jp	_cold_restart
_trap_code7:
	ld	l,7h

;----------------------------------------------------------------------------------------------
; trap_restart  (013eh)  DI, port-40 latch bit5 off, I = 0, delay (C = code), fall into the cold restart
;----------------------------------------------------------------------------------------------
_trap_restart::
	di
	ld	a,(_port40_out_shadow)
	and	0dfh
	out0	(40h),a
	xor	a
	ld	i,a
_trap_delay::
	ld	c,l
	ld	hl,0b00h
L014e:
	mlt	de
	ld	de,1h
	xor	a
	sbc	hl,de
	jr	nz,L014e

;----------------------------------------------------------------------------------------------
; cold_restart  (0158h)  I = 0, ICR = 0, BBR = 0, SP, hardware init (C = reset code); trap code 8 if it returns
;----------------------------------------------------------------------------------------------
_cold_restart::
	di
	xor	a
	ld	i,a
	ld	b,0h
	out0	(3fh),b
	out0	(39h),a
	ld	sp,0fffeh
	call	_dl_hw_init
_int1_trap::
	ld	l,8h
	jp	_trap_restart

;----------------------------------------------------------------------------------------------
; int2_isr  (016fh)  INT2: mask INT2 in ITC (re-enabled by the PRT0 tick after int2_mask_ticks ticks)
;----------------------------------------------------------------------------------------------
_int2_isr::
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
	ld	a,1h
	ld	(_int2_in_service),a
	in0	a,(34h)
	and	0fbh
	out0	(34h),a
	ld	(_itc_shadow),a
	di
	xor	a
	ld	(_int2_in_service),a
	ld	a,(_itc_shadow)
	and	4h
	in0	b,(34h)
	or	b
	out0	(34h),a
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

;----------------------------------------------------------------------------------------------
; data_init_copy  (01abh)  DATA image copy as a callable (unreferenced here)
;----------------------------------------------------------------------------------------------
_data_init_copy::
	ld	bc,sgsz DATA
	ld	a,b
	or	c
	jr	z,L01ba
	ld	de,sgst DATA
	ld	hl,sgat DATA
	ldir
L01ba:
	ret

;----------------------------------------------------------------------------------------------
; prt0_tick_isr  (01bbh)  PRT0: acknowledge (TCR, TMDR0), count ticks; at 8 re-enable INT2 (ITC bit2)
;                         unless int2 is in service, and restart the count
;----------------------------------------------------------------------------------------------
_prt0_tick_isr::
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
	ld	a,1h
	ld	(_crit_nest),a
	in0	a,(10h)
	in0	a,(0ch)
	in0	a,(0dh)
	ld	a,(_int2_mask_ticks)
	inc	a
	cp	8h
	jr	c,L01f3
	in0	a,(34h)
	or	4h
	ld	(_itc_shadow),a
	ld	b,a
	ld	a,(_int2_in_service)
	and	a
	jr	nz,L01f2
	out0	(34h),b
L01f2:
	xor	a
L01f3:
	ld	(_int2_mask_ticks),a
	xor	a
	ld	(_crit_nest),a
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

;----------------------------------------------------------------------------------------------
; prt1_isr_exit_only  (020ah)  PRT1 vector target: interrupt exit sequence only
;----------------------------------------------------------------------------------------------
_prt1_isr_exit_only::
	xor	a
	ld	(_crit_nest),a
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

;----------------------------------------------------------------------------------------------
; dma0_isr  (021eh)  DMA0: stop the DMA (DSTAT = 0)
;----------------------------------------------------------------------------------------------
_dma0_isr::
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
	ld	a,1h
	ld	(_crit_nest),a
	ld	a,0h
	out0	(30h),a
	xor	a
	ld	(_crit_nest),a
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

;----------------------------------------------------------------------------------------------
; dma1_isr / csio_isr / asci0_isr / asci1_isr  (024bh, 0273h, 029bh, 02c3h)  empty interrupt bodies
;----------------------------------------------------------------------------------------------
_dma1_isr::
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
	ld	a,1h
	ld	(_crit_nest),a
	xor	a
	ld	(_crit_nest),a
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
_csio_isr::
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
	ld	a,1h
	ld	(_crit_nest),a
	xor	a
	ld	(_crit_nest),a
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
_asci0_isr::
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
	ld	a,1h
	ld	(_crit_nest),a
	xor	a
	ld	(_crit_nest),a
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
_asci1_isr::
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
	ld	a,1h
	ld	(_crit_nest),a
	xor	a
	ld	(_crit_nest),a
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

;----------------------------------------------------------------------------------------------
; long-constant pool (02ebh, 14 B; no code in this image reads it): physical window base 0B8000h,
; 8002h, 7FFEh, 000Ch, record-table physical address 0BF000h
;----------------------------------------------------------------------------------------------
_k_phys_window_base::
	.db	0h,80h,0bh,0h		; 0B8000h
_k_word_8002::
	.db	2h,80h
_k_word_7ffe::
	.db	0feh,7fh
_k_word_000c::
	.db	0ch,0h
_k_phys_record_table::
	.db	0h,0f0h,0bh,0h		; 0BF000h

;----------------------------------------------------------------------------------------------
; halt_loop  (02f9h)  Cstart halt: spin forever
;----------------------------------------------------------------------------------------------
_halt_loop::
	jp	_halt_loop

;----------------------------------------------------------------------------------------------
; isr_exit_restore  (02fch)  interrupt exit sequence (unreferenced copy)
;----------------------------------------------------------------------------------------------
_isr_exit_restore::
	xor	a
	ld	(_crit_nest),a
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
	.ds	400h-310h		; erased: the library and the C start at 0400
	.end
