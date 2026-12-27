; CRT0.ASM -- startup and C runtime entry (resident, hand assembly)
;==============================================================================================
; crt0.asm -- MTR2 (Nortel Millennium, Z180) NLA1X05 2.12 resident region
; reset/RST vectors, trap + NMI entry, cold start, panic/reset, ISR prologue/epilogue + vector stubs, Z180 IM2 vector table, the custom Cstart-style startup chain (__bank_init protocol), heap bounds
; Placement: CODE linked at 0000h (ROM 0x0000-0x01c8, 457 B), logical == physical.
; Resident routine(s) at 0000; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.extern	_asci_stat1_isr
	.extern	_hw_init_clear_ram
	.extern	_speech_queue_drain_step
	.extern	_portc3_toggle_bit1
	.extern	_card_jump_via_8a07_handler
	.extern	_csio_transfer_isr
	.extern	_dma0_stop
	.extern	_dma1_stop_post
	.extern	__bank_init
	.extern	__freep
	.extern	__heap_base
	.extern	_ring_flags
	.extern	_crit_exit_keep_ix
	.extern	_crit_nest
	.extern	_int1_isr_body
	.extern	_int_int2_isr
	.extern	_irq_disable
	.extern	_port40_out_shadow
	.extern	_prt0_tick_isr
	.extern	_scheduler_loop
	.extern	_sram_magic_cc86
	.extern	_sram_magic_marker_d
	.extern	_sram_magic_marker_c
	.extern	_sram_magic_marker_a
	.extern	_sram_integrity_magic
	.extern	_sram_magic_marker_b
	.extern	_sram_integrity_magic_9282
	.extern	_nmi_latch
	.extern	_sys_stack_top

;----------------------------------------------------------------------------------------------
; RST0  (0000h, 8 B)  reset vector: DI, C=L, JP 0171 (ITC trap check -> panic or cold start)
;----------------------------------------------------------------------------------------------
_RST0::
	di
	ld	c,l
	jp	_rst0_itc_trap_check
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ld	de,_sys_stack_top

;----------------------------------------------------------------------------------------------
; RST1  (0008h, 2 B)  JR 0010 (alias into RST2: ld l,8 ; jr 003c)
;----------------------------------------------------------------------------------------------
_RST1::
	jr	_RST2
	.db	0h,0h,0h,0h,0h,0h		; zero pad (unreferenced)

;----------------------------------------------------------------------------------------------
; RST2  (0010h, 5 B)  LD L,8 ; JR 003c: trap/panic code 8
;----------------------------------------------------------------------------------------------
_RST2::
	ld	l,8h
	jr	_rst_trap_common
	; long-constant pool in the restart-vector gaps: 32-bit constants read by banked code (no code reaches these bytes)
_k_long5::
	.db	5h,0h,0h,0h		; 5L

;----------------------------------------------------------------------------------------------
; RST3  (0018h, 4 B)  JP 0028 (alias of RST5)
;----------------------------------------------------------------------------------------------
_RST3::
	jp	_RST5
	; long-constant pool (cont.)
_k_long60::
	.db	3ch,0h,0h,0h		; 60L
	.db	0h			; zero pad (unreferenced)

;----------------------------------------------------------------------------------------------
; RST4  (0020h, 4 B)  JP 0028 (alias of RST5)
;----------------------------------------------------------------------------------------------
_RST4::
	jp	_RST5
	; long-constant pool (cont.): 1L at 0023h; 0L at 0024h shares its three upper zero bytes
_k_long1::
	.db	1h
_k_long0::
	.db	0h,0h,0h,0h		; 0L (k_long1 = 01 00 00 00, k_long0 = 00 00 00 00)

;----------------------------------------------------------------------------------------------
; RST5  (0028h, 4 B)  LD L,7 ; JR 003c: trap/panic code 7 (unused-RST landing)
;----------------------------------------------------------------------------------------------
_RST5::
	ld	l,7h
	jr	_rst_trap_common
	.db	0h,0h,0h,0h		; zero pad (unreferenced)

;----------------------------------------------------------------------------------------------
; RST6  (0030h, 2 B)  JR 0028 (alias)
;----------------------------------------------------------------------------------------------
_RST6::
	jr	_RST5
	.db	0h,0h,0h,0h,0h,0h		; zero pad (unreferenced)

;----------------------------------------------------------------------------------------------
; RST7  (0038h, 4 B)  JR 00ad: RST7 vectors to the isr_dispatch_far_b03_65f7 stub
;----------------------------------------------------------------------------------------------
_RST7::
	jr	_isr_dispatch_far_b03_65f7
L003a:
	ld	l,0bh

;----------------------------------------------------------------------------------------------
; rst_trap_common  (003ch, 40 B)  common trap entry: DI, ITC(0x34) &=0x7f (clear TRAP), latch trap code in L (+port-0x40 shadow 8002) -> panic path
;----------------------------------------------------------------------------------------------
_rst_trap_common::
	di
	in0	a,(34h)
	and	7fh
	out0	(34h),a
	push	hl
	ld	a,(_port40_out_shadow)

;----------------------------------------------------------------------------------------------
; cold_start_clear_p40_bit5_wait  (0049h, 28 B)  clear port-0x40 bit5, spin-wait (MLT delay HL=0x0B00), jump to start
;----------------------------------------------------------------------------------------------
_cold_start_clear_p40_bit5_wait::
	and	0dfh
	out0	(40h),a
	call	_sram_magic_init_c033_bit1
	pop	hl
	xor	a
	ld	i,a
L0055:
	ld	c,l
	ld	hl,0b00h
L0059:
	mlt	de
	ld	de,1h
	xor	a
	sbc	hl,de
	jr	nz,L0059
	jr	_panic_fatal
	.db	0h		; zero pad (unreferenced)

;----------------------------------------------------------------------------------------------
; NMI_ISR  (0066h, 27 B)  NMI handler: latch (bf48/crit_nest), return
;----------------------------------------------------------------------------------------------
_NMI_ISR::
	di
	push	hl
	ld	l,2h
	push	af
	ld	a,i
	and	a
	jr	z,L0055
	ld	a,(_ring_flags)
	tst	1h
	jr	z,_rst_trap_common
	ld	(_nmi_latch),a
	ld	(_crit_nest),a
	pop	af
	pop	hl
	ret

;----------------------------------------------------------------------------------------------
; panic_fatal  (0081h, 29 B)  terminal reset: DI, CR=0, BBR=0, RCR=0, poke ports 0x41/0xC0, -> 017c warm reboot (classification calls it InitZ180SystemRegisters)
;----------------------------------------------------------------------------------------------
_panic_fatal::
	di
	xor	a
	ld	i,a
	ld	b,0h
	out0	(3fh),b
	out0	(39h),a
	ld	b,80h
	out0	(41h),b
	out0	(36h),a
	ld	a,6h
	out0	(0c0h),a
	exx
	jp	_panic_restart_stack_reset

;----------------------------------------------------------------------------------------------
; sched_boot_enter_loop  (009eh, 15 B)  SP=cfc8, crit_nest=1, hw_init_clear_ram (boot task init) then enter scheduler_loop
;----------------------------------------------------------------------------------------------
_sched_boot_enter_loop::
	exx
	ld	sp,_sys_stack_top
	ld	a,1h
	ld	(_crit_nest),a
	call	_hw_init_clear_ram
	jp	_scheduler_loop

;----------------------------------------------------------------------------------------------
; isr_dispatch_far_b03_65f7  (00adh, 6 B)  isr_enter_save_regs + far call b03:65f7 + isr_exit_restore_regs (RST7 body)
;----------------------------------------------------------------------------------------------
_isr_dispatch_far_b03_65f7::
	call	_isr_enter_save_regs
	call	_speech_queue_drain_step

;----------------------------------------------------------------------------------------------
; isr_dispatch_tail_00b3  (00b3h, 2 B)  JR over to isr_exit; glue between ISR stubs 00ad and 00b5
;----------------------------------------------------------------------------------------------
_isr_dispatch_tail_00b3::
	jr	_isr_exit_restore_regs

;----------------------------------------------------------------------------------------------
; int_asci0_isr  (00b5h, 6 B)  vector word @0x010E -> 00b5: save regs, call card_jump_via_8a07_handler (veneer 48ad), restore (ASCI0 service)
;----------------------------------------------------------------------------------------------
_int_asci0_isr::
	call	_isr_enter_save_regs
	call	_card_jump_via_8a07_handler

;----------------------------------------------------------------------------------------------
; isr_exit_restore_regs  (00bbh, 20 B)  common ISR epilogue: clear crit_nest (bf34), pop all + shadow set, EI, RETI
;----------------------------------------------------------------------------------------------
_isr_exit_restore_regs::
	xor	a
	ld	(_crit_nest),a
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
	pop	iy
	pop	ix
	ei
	ret

;----------------------------------------------------------------------------------------------
; isr_enter_save_regs  (00cfh, 23 B)  common ISR prologue: DI, save IX/IY/AF/BC/DE/HL + shadow set, crit_nest (bf34)=1
;----------------------------------------------------------------------------------------------
_isr_enter_save_regs::
	di
	ex	(sp),ix
	push	iy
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
	ld	a,1h
	ld	(_crit_nest),a
	push	ix
	ret
hex_digits:
	; ASCII hex digit table "0123456789ABCDEF" (+ zero pad to the vector table)
	.db	"0123456789ABCDEF"
	.db	0,0,0,0,0,0,0,0,0,0		; zero pad
_vector_table::
	; Z180 IM2 interrupt vector table (I=01h): INT1, INT2, PRT0, PRT1, DMA0, DMA1, CSIO, ASCI0, ASCI1
	.dw	_int_int1_isr		; INT1 vector -> 0132
	.dw	_int_int2_isr		; INT2 vector -> 050e
	.dw	_prt0_tick_isr		; PRT0 vector -> 04bf
	.dw	_int_prt1_isr		; PRT1 vector -> 0120
	.dw	_dma0_stop		; DMA0 vector -> 48b9
	.dw	_dma1_stop_post		; DMA1 vector -> 48bf
	.dw	_csio_transfer_isr		; CSIO vector -> 48b3
	.dw	0b5h		; ASCI0 vector -> 00b5
	.dw	_asci_stat1_isr		; ASCI1 vector -> 489b
	.dw	0
	.dw	0
	.dw	0
	.dw	0
	.dw	0
	.dw	0
	.dw	0

;----------------------------------------------------------------------------------------------
; int_prt1_isr  (0120h, 18 B)  PRT1 ISR: save regs, clear TIF1 (in0 TCR/TMDR1L/H), call portc3_toggle_bit1 (resident 0ee8 in 2.12), restore
;----------------------------------------------------------------------------------------------
_int_prt1_isr::
	call	_isr_enter_save_regs
	in0	a,(10h)
	in0	a,(14h)
	in0	a,(15h)
	call	_portc3_toggle_bit1
	jp	_isr_exit_restore_regs

;----------------------------------------------------------------------------------------------
; int_int1_isr  (0132h, 9 B)  INT1 ISR: save regs, call int1_isr_body (0e05), restore
;----------------------------------------------------------------------------------------------
_int_int1_isr::
	call	_isr_enter_save_regs
	call	_int1_isr_body
	jp	_isr_exit_restore_regs

;----------------------------------------------------------------------------------------------
; itc_enable_int1  (013bh, 16 B)  ITC(0x34) |= 0x02 (enable INT1) under DI/crit
;----------------------------------------------------------------------------------------------
_itc_enable_int1::
	call	_irq_disable
	in0	a,(34h)
	or	2h
	out0	(34h),a
	call	_crit_exit_keep_ix
	ret
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	ret

;----------------------------------------------------------------------------------------------
; sram_magic_init_c033_bit1  (014bh, 38 B)  if ring_flags&2: write SRAM sentinel words 0xA55A/0xA5C4/0xE1F0 to cb76/86e4/86e2/80fe/bf31/8766/9183
;----------------------------------------------------------------------------------------------
_sram_magic_init_c033_bit1::
	ld	a,(_ring_flags)
	tst	2h
	ret	z
	ld	hl,0a55ah
	ld	(_sram_magic_cc86),hl
	ld	(_sram_magic_marker_d),hl
	ld	hl,0a5c4h
	ld	(_sram_magic_marker_c),hl
	ld	(_sram_magic_marker_a),hl
	ld	hl,0e1f0h
	ld	(_sram_integrity_magic),hl
	ld	(_sram_magic_marker_b),hl
	ld	(_sram_integrity_magic_9282),hl
	ret

;----------------------------------------------------------------------------------------------
; rst0_itc_trap_check  (0171h, 11 B)  RST0 tail: ITC TRAP bit? -> trap (0028) else cold start 0081
;----------------------------------------------------------------------------------------------
_rst0_itc_trap_check::
	in0	a,(34h)
	and	80h
	jp	nz,_RST5
	jp	_panic_fatal

;----------------------------------------------------------------------------------------------
; panic_restart_stack_reset  (017ch, 9 B)  LD SP,0xCFC8 ; restart through __bank_init (30f3) chain
;----------------------------------------------------------------------------------------------
_panic_restart_stack_reset::
	ld	sp,_sys_stack_top
	ld	hl,_bank_init_clear_cc81
	jp	__bank_init

;----------------------------------------------------------------------------------------------
; bank_init_clear_cc81  (0185h, 15 B)  zero heap free-list cb72/cb74 (__freep/__heap_base), continue __bank_init chain
;----------------------------------------------------------------------------------------------
_bank_init_clear_cc81::
	ld	hl,0h
	ld	(__freep),hl
	ld	(__heap_base),hl
	ld	hl,_vec_trampolines_0194
	jp	__bank_init

;----------------------------------------------------------------------------------------------
; vec_trampolines_0194  (0194h, 22 B)  DATA/CODE: 2x JP 009e / JP 003a boot trampolines + magic bytes @0x0194-0x01a9
;----------------------------------------------------------------------------------------------
_vec_trampolines_0194::
	jp	_sched_boot_enter_loop
reset_trampoline_003a:
	jp	L003a
_abort::
	halt
	jr	_abort
__heap_start::
	; __heap_start / __heap_end (Cstart convention; read by SC180.LIB _sbrk)
	.dw	_sys_stack_top
__heap_end::
	.dw	0ffffh
startup_data_01a1:
	; startup data bytes (unreferenced from resident code)
	.db	0h,80h
_phys_rom_split::
	.dw	5000h			; near addresses below it are ROM/resident (banked code adds phys_ram_base above it)
	.db	5ch,86h,0h,0h
_phys_ram_base::
_phys_ram_base_arr::
	; 8 x u32 physical window bases 000b8000 .. 000f0000; [0] = phys_ram_base (near RAM)
	.db	0h
_sched_data_table_01aa::
	; (2.11 label one byte into phys_ram_base_arr; no reference in the 2.12 resident)
	.db	80h,0bh,0h,0h,0h,0ch,0h,0h
	.db	80h,0ch,0h,0h,0h,0dh,0h,0h
	.db	80h,0dh,0h,0h,0h,0eh,0h,0h
	.db	80h,0eh,0h,0h,0h,0fh,0h
	.end
