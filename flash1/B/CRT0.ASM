; CRT0.ASM -- from src/flash1/dl_b/dlb_crt0.asm
;==============================================================================================
; dlb_crt0.asm -- "Download Appl 0.95" (second flash chip, sector D, mirrored in E), image logical 0000-0360
; reset/RST vectors, NMI, warm entry, Z180 internal-interrupt vector table, cold start (Cstart shape:
; MMU init through __bank_init, initialised-DATA copy, TRAP check), trap/halt path, the nine interrupt
; service routines (each with its own inline save/restore of both register sets), 32-bit constant pool.
; Placement: first module of the image link, CODE at 0000h; the library follows at 0400h (pad below).
; Hand-written assembly (entries share tails / fall through, register-passed values, no SC180 frames).
;==============================================================================================
	.z180
	.cseg
	.dseg
	.bseg
	.defseg	IOSHADOW,data
	.defseg	RAM_E000			; agent RAM e000-f0da: this module's kernel/ISR cells come first (segment block at the end)
	.defseg	RAM_F559			; entry flags f559-f55a + the EEPROM image buffer (dlb_kern.asm)
	.cseg
	.extern	__bank_init			; MMU set-up of the banked start-up (CBAR/BBR, far-call stack), continues at (HL)
	.extern	_dl_main			; hardware init + agent main loop (never returns normally)
	.extern	_dl_dial_step			; DTMF dial sequencer step (called every INT2)
	.extern	_dl_debounce_tick			; status-bit debounce tick (called every INT2)
	.extern	_dl_xm_tick			; INT2 service in the C start-up/periph range
	.extern	_dl_timers_tick			; agent timers: 32-bit countdown + two 16-bit countdowns
	.extern	_dl_xm_rx_isr			; ASCI1 receive byte handler (L = RDR1, E = STAT1)
	.extern	_dl_xm_tx_isr			; ASCI1 transmit-ready handler

;----------------------------------------------------------------------------------------------
; dl_reset  (0000h, 6 B)  reset vector: DI, C = 1 (entry code, stored to dl_entry_code by dl_main), JP dl_init
;----------------------------------------------------------------------------------------------
_dl_reset::
	di
	ld	c,1h
	jp	_dl_init
	.ds	2			; erased (FF)

;----------------------------------------------------------------------------------------------
; RST1..RST6  (0008h-0030h)  unused restarts: L = code (dead: dl_start does not read it), JP dl_start (soft restart)
;----------------------------------------------------------------------------------------------
_dl_rst1::
	ld	l,8h
	jp	_dl_start
	.ds	3
_dl_rst2::
	ld	l,8h
	jp	_dl_start
	.ds	3
_dl_rst3::
	ld	l,7h
	jp	_dl_start
	.ds	3
_dl_rst4::
	ld	l,7h
	jp	_dl_start
	.ds	3
_dl_rst5::
	ld	l,7h
	jp	_dl_start
	.ds	3
_dl_rst6::
	ld	l,7h
	jp	_dl_start
	.ds	3

;----------------------------------------------------------------------------------------------
; RST7  (0038h, 3 B)  JP dl_start (soft restart)
;----------------------------------------------------------------------------------------------
_dl_rst7::
	jp	_dl_start
	.ds	43			; erased (FF) up to the NMI vector

;----------------------------------------------------------------------------------------------
; dl_nmi_isr  (0066h, 29 B)  NMI: I==0 (before the vector table is armed) -> spin-wait then restart;
; dl_nmi_defer bit0 clear -> trap code 2 (dl_trap_halt); set -> latch it (dl_nmi_latched, dl_crit_nest) and return
;----------------------------------------------------------------------------------------------
_dl_nmi_isr::
	di
	push	hl
	ld	l,2h
	push	af
	ld	a,i
	and	a
	jp	z,L0156
	ld	a,(_dl_nmi_defer)
	tst	1h
	jp	z,_dl_trap_halt
	ld	(_dl_nmi_latched),a
	ld	(_dl_crit_nest),a
	pop	af
	pop	hl
	ret
	.ds	13			; erased (FF)

;----------------------------------------------------------------------------------------------
; dl_warm_entry  (0090h, 31 B)  entry from the running application / loader (no reset): SP, latch 41h = 80h,
; RCR = 0 (refresh off), MMU init via __bank_init, then dl_reset_entry = 0, dl_flag_f55a = 1, join dl_data_init
;----------------------------------------------------------------------------------------------
_dl_warm_entry::
	ld	sp,0fffeh
	ld	a,80h
	out0	(41h),a
	xor	a
	out0	(36h),a
	ld	hl,L00a2
	jp	__bank_init
L00a2:
	ld	a,0h
	ld	(_dl_reset_entry),a
	ld	a,1h
	ld	(_dl_rx_flag_f55a),a
	jp	_dl_data_init
	.ds	81			; erased (FF) up to the vector table

;----------------------------------------------------------------------------------------------
; dl_int_vectors  (0100h, 18 B)  Z180 internal interrupt vector table (I = 01h, IL = 00h): INT1 INT2 PRT0 PRT1 DMA0 DMA1 CSIO ASCI0 ASCI1
;----------------------------------------------------------------------------------------------
_dl_int_vectors::
	.dw	_dl_int1_trap
	.dw	_dl_int2_isr
	.dw	_dl_prt0_isr
	.dw	_dl_prt1_isr
	.dw	_dl_dma0_isr
	.dw	_dl_dma1_isr
	.dw	_dl_csio_isr
	.dw	_dl_asci0_isr
	.dw	_dl_asci1_isr

;----------------------------------------------------------------------------------------------
; dl_init  (0112h, 18 B)  cold start: SP = FFFE, latch 41h = 80h, RCR = 0, MMU init via __bank_init -> dl_start
;----------------------------------------------------------------------------------------------
_dl_init::
	ld	sp,0fffeh
	ld	a,80h
	out0	(41h),a
	xor	a
	out0	(36h),a
	ld	hl,_dl_start
	jp	__bank_init

;----------------------------------------------------------------------------------------------
; dl_start  (0124h, 5 B)  dl_reset_entry = 1, fall into the DATA copy
;----------------------------------------------------------------------------------------------
_dl_start::
	ld	a,1h
	ld	(_dl_reset_entry),a

;----------------------------------------------------------------------------------------------
; dl_data_init  (0129h, 59 B)  Cstart data copy (sgsz/sgst/sgat DATA: size, RAM start, ROM image), then the
; ITC TRAP check: TRAP set -> code 7 -> dl_trap_halt; else clear ITC and go to the cold start proper
;----------------------------------------------------------------------------------------------
_dl_data_init::
	ld	bc,sgsz DATA
	ld	a,b
	or	c
	jr	z,L0138
	ld	de,sgst DATA
	ld	hl,sgat DATA
	ldir
L0138:
	ex	af,af'
	in0	a,(34h)
	and	80h
	jr	nz,L0148
	out0	(34h),a
	jr	nz,L0148		; never taken (flags from the AND); kept as ROM content
	jp	L0164
L0148:
	ld	l,7h

;----------------------------------------------------------------------------------------------
; dl_trap_halt  (014ah, 26 B)  trap/halt path, L = code: DI, latch 40h bit5 cleared (port40_out_shadow),
; I = 0, spin-wait (MLT delay HL = 0B00h), then restart through the cold start (code is not stored anywhere)
;----------------------------------------------------------------------------------------------
_dl_trap_halt::
	di
	ld	a,(_port40_out_shadow)
	and	0dfh
	out0	(40h),a
	xor	a
	ld	i,a
L0156:
	ld	c,l
	ld	hl,0b00h
L015a:
	mlt	de
	ld	de,1h
	xor	a
	sbc	hl,de
	jr	nz,L015a

;----------------------------------------------------------------------------------------------
; dl_cold_start  (0164h, 23 B)  DI, I = 0, ICR = 0, BBR = 0, SP = FFFE, dl_main; a return is trap code 8
;----------------------------------------------------------------------------------------------
L0164:
	di
	xor	a
	ld	i,a
	ld	b,0h
	out0	(3fh),b
	out0	(39h),a
	ld	sp,0fffeh
	call	_dl_main

;----------------------------------------------------------------------------------------------
; dl_int1_trap  (0176h, 5 B)  INT1 vector target (unused line): trap code 8
;----------------------------------------------------------------------------------------------
_dl_int1_trap::
	ld	l,8h
	jp	_dl_trap_halt

;----------------------------------------------------------------------------------------------
; dl_int2_isr  (017bh, 73 B)  INT2 (periodic line): save both register sets + IX; dl_int2_active = 1;
; ITC bit2 (ITE2) cleared and remembered in dl_itc_shadow; EI; display step, tone tick, periph service, timers;
; DI; dl_int2_active = 0; ITE2 restored from the shadow; restore; EI; RET
;----------------------------------------------------------------------------------------------
_dl_int2_isr::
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
	ld	(_dl_int2_active),a
	in0	a,(34h)
	and	0fbh
	out0	(34h),a
	ld	(_dl_itc_shadow),a
	ei
	call	_dl_dial_step
	call	_dl_debounce_tick
	call	_dl_xm_tick
	call	_dl_timers_tick
	di
	xor	a
	ld	(_dl_int2_active),a
	ld	a,(_dl_itc_shadow)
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
; dl_data_reinit  (01c4h, 16 B)  re-copy the initialised DATA segment from ROM (same triple as dl_data_init)
;----------------------------------------------------------------------------------------------
_dl_data_reinit::
	ld	bc,sgsz DATA
	ld	a,b
	or	c
	jr	z,L01d3
	ld	de,sgst DATA
	ld	hl,sgat DATA
	ldir
L01d3:
	ret

;----------------------------------------------------------------------------------------------
; dl_prt0_isr  (01d4h, 79 B)  PRT0: read TCR/TMDR0 (clears TIF0); every 8th tick re-arm ITE2 (ITC bit2)
; through dl_itc_shadow -- written to ITC only when no INT2 service is running; dl_crit_nest set during the body
;----------------------------------------------------------------------------------------------
_dl_prt0_isr::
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
	ld	(_dl_crit_nest),a
	in0	a,(10h)
	in0	a,(0ch)
	in0	a,(0dh)
	ld	a,(_dl_tick_div8)
	inc	a
	cp	8h
	jr	c,L020c
	in0	a,(34h)
	or	4h
	ld	(_dl_itc_shadow),a
	ld	b,a
	ld	a,(_dl_int2_active)
	and	a
	jr	nz,L020b
	out0	(34h),b
L020b:
	xor	a
L020c:
	ld	(_dl_tick_div8),a
	xor	a
	ld	(_dl_crit_nest),a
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
; dl_prt1_isr  (0223h, 49 B)  PRT1: read TCR/TMDR1 (clears TIF1), nothing else
;----------------------------------------------------------------------------------------------
_dl_prt1_isr::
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
	ld	(_dl_crit_nest),a
	in0	a,(10h)
	in0	a,(14h)
	in0	a,(15h)
	xor	a
	ld	(_dl_crit_nest),a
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
; dl_dma0_isr  (0254h, 45 B)  DMA0: DSTAT = 0 (stop both channels)
;----------------------------------------------------------------------------------------------
_dl_dma0_isr::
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
	ld	(_dl_crit_nest),a
	ld	a,0h
	out0	(30h),a
	xor	a
	ld	(_dl_crit_nest),a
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
; dl_dma1_isr  (0281h, 40 B)  DMA1: empty service (save, dl_crit_nest 1/0, restore)
;----------------------------------------------------------------------------------------------
_dl_dma1_isr::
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
	ld	(_dl_crit_nest),a
	xor	a
	ld	(_dl_crit_nest),a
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
; dl_csio_isr  (02a9h, 40 B)  CSIO: empty service
;----------------------------------------------------------------------------------------------
_dl_csio_isr::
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
	ld	(_dl_crit_nest),a
	xor	a
	ld	(_dl_crit_nest),a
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
; dl_asci0_isr  (02d1h, 40 B)  ASCI0: empty service
;----------------------------------------------------------------------------------------------
_dl_asci0_isr::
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
	ld	(_dl_crit_nest),a
	xor	a
	ld	(_dl_crit_nest),a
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
; dl_asci1_isr  (02f9h, 65 B)  ASCI1: STAT1 bits 7-4 (RDRF/OVRN/PE/FE) -> receive handler (L = RDR1, E = STAT1);
; then TDRE and TIE both set -> transmit-ready handler
;----------------------------------------------------------------------------------------------
_dl_asci1_isr::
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
	ld	(_dl_crit_nest),a
	in0	a,(5h)
	ld	e,a
	and	0f0h
	jr	z,L031c
	in0	a,(9h)
	ld	l,a
	call	_dl_xm_rx_isr
L031c:
	in0	a,(5h)
	and	3h
	cp	3h
	call	z,_dl_xm_tx_isr
	xor	a
	ld	(_dl_crit_nest),a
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
; 32-bit constant pool  (033ah, 16 B)  long constants read by the C (ld de,(k) ; ld bc,(k+2))
;----------------------------------------------------------------------------------------------
_dl_phys_base::
	.db	00h,80h,0bh,00h		; 000B8000h  physical base used for logical->physical arithmetic
_dl_ram_lo_bound::
	.db	02h,80h,00h,00h		; 00008002h  buffer addresses below this are flash (far copy), else RAM
_dl_long_c7ffe::
	.db	0feh,7fh,0ch,00h	; 000C7FFEh
_dl_crc_table_phys::
	.db	00h,0f0h,0bh,00h	; 000BF000h  the CRC table on this chip (sector 3, 0x3F000; loaded by dl_crc_table_load)

;----------------------------------------------------------------------------------------------
; dl_halt_loop  (034ah, 3 B)  JP self (the Cstart "halt" stand-in; nothing jumps here in this image)
;----------------------------------------------------------------------------------------------
_dl_halt_loop::
	jp	_dl_halt_loop
	; --- unreachable: a detached ISR epilogue (no entry reaches it); kept as ROM content ---
	xor	a
	ld	(_dl_crit_nest),a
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
	.ds	159			; erased (FF) pad: the library starts at 0400h

;==============================================================================================
; I/O latch shadow shared with the application (RAM at 8000h; the IOSHADOW segment also gives the linker the
; common-area-1 mapping: logical 8000h at physical 0c0000h -> CBR 0b8h)
;==============================================================================================
	.seg	IOSHADOW
			.ds	2			; 8000-8001
_port40_out_shadow::	.ds	1			; 8002
; The CRC-sealed parameter block shared with the application (8003-8083): dl_nv_crc seals the 7fh bytes of
; dl_nv_body; the application's download record (phase, tags, retry/delay parameters, block bits, callback
; number, result) lies inside the body.  One label per cell the agent reads or writes; the gaps are bytes the
; agent never touches.  Labels only: the C modules see these cells through their own extern declarations.
_dl_nv_crc::		.ds	2			; 8003  CRC-16 of dl_nv_body (dl_crc16_far, 7fh bytes)
_dl_nv_body::						; 8005  start of the sealed 7fh bytes
			.ds	21h			; 8005-8025  agent parameters (dl_nv_body_t in dl_agent.c; defaults dl_status_default)
_dl_settings_block_image::	.ds	1			; 8026  filled by eecfg_read_blk22
_dl_nv_phase::		.ds	1			; 8027
_dl_nv_f28::		.ds	5			; 8028
_dl_nv_f2d::		.ds	7			; 802d
_dl_nv_tag_a::		.ds	4			; 8034
_dl_nv_f38::		.ds	7			; 8038
_dl_nv_tag_b::		.ds	4			; 803f
ram_gap_8043:		.ds	1			; 8043  not referenced
_dl_nv_f44::		.ds	1			; 8044
_dl_nv_retries::	.ds	1			; 8045
_dl_nv_block_bits::	.ds	20h			; 8046  one bit per 4 KB block, application-side copy
_dl_nv_callback_bcd::	.ds	0ah			; 8066  callback number, 10 BCD bytes
_dl_nv_delay_min::	.ds	1			; 8070
_dl_nv_delay_sec::	.ds	1			; 8071
_dl_nv_retry_max::	.ds	2			; 8072
_dl_nv_mode_8074::	.ds	1			; 8074
_dl_nv_tag_a_saved::	.ds	4			; 8075  last dl_nv_tag_a
_dl_nv_alt::		.ds	1			; 8079  bit 0
_dl_target_region::	.ds	1			; 807a
ram_gap_807b:		.ds	1			; 807b  not referenced
_dl_nv_result::		.ds	1			; 807c
ram_gap_807d:		.ds	1			; 807d  not referenced
_dl_settings_tail_image::	.ds	6			; 807e-8083  filled by eecfg_read_blk76

;==============================================================================================
; Kernel / ISR state: RAM e000-e015, the first cells of the agent RAM (the link places each module's cells
; in link order; dlb_kern.asm continues at e016).
;==============================================================================================
	.seg	RAM_E000
_dl_entry_code::	.ds	1			; e000  entry code passed in C by the reset vector / warm entry, stored by dl_main
_dl_crit_nest::		.ds	1			; e001  1 while interrupts are to stay off (ISR body / critical section)
_dl_nmi_defer::		.ds	1			; e002  bit0: an NMI is to be latched, not trapped (flash write in progress)
_dl_cell_e003::		.ds	1			; e003  written by dl_main
_dl_nmi_latched::	.ds	1			; e004  NMI seen while deferred
ram_gap_e005:		.ds	10			; e005-e00e  not referenced
_dl_int2_active::	.ds	1			; e00f  1 while the INT2 service runs (PRT0 must not touch ITC then)
ram_gap_e010:		.ds	4			; e010-e013  not referenced
_dl_itc_shadow::	.ds	1			; e014  ITC value kept across the INT2 hold-off
_dl_tick_div8::		.ds	1			; e015  PRT0 ticks since INT2 was masked (re-enabled after 8)

;==============================================================================================
; Entry flags: RAM f559-f55a (dlb_kern.asm continues at f55b with the EEPROM image buffer)
;==============================================================================================
	.seg	RAM_F559
_dl_reset_entry::	.ds	1			; f559  1 = started through the reset vector, 0 = through the warm entry
_dl_rx_flag_f55a::	.ds	1			; f55a  set on warm entry; later copied from the application dl block
	.end
