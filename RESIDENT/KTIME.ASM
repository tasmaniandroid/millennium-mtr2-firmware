; KTIME.ASM -- kernel time base (resident, hand assembly)
;==============================================================================================
; kern_time.asm -- MTR2 (Nortel Millennium, Z180) NLA1X05 2.12 resident region
; tick access, watchdog strobe, critical sections, scheduler lock
; Placement: CODE linked at 0986h (ROM 0x0986-0x09e7, 98 B), logical == physical.
; Resident routine(s) at 0986; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.extern	_ring_flags
	.extern	_crit_nest
	.extern	_memcpy
	.extern	_os_tick
	.extern	_os_tick32
	.extern	_port63_out_shadow
	.extern	_rst_trap_common
	.extern	_nmi_latch

;----------------------------------------------------------------------------------------------
; tick_get  (0986h, 4 B)  return the 16-bit tick/time word at os_tick (bf3f) (~13)
;----------------------------------------------------------------------------------------------
_tick_get::
	ld	hl,(_os_tick)
	ret

;----------------------------------------------------------------------------------------------
; tick_elapsed  (098ah, 8 B)  HL = os_tick - DE: elapsed ticks since DE (~10)
;----------------------------------------------------------------------------------------------
_tick_elapsed::
	ex	de,hl
	ld	hl,(_os_tick)
	xor	a
	sbc	hl,de
	ret

;----------------------------------------------------------------------------------------------
; desc_stamp_now  (0992h, 21 B)  copy 4 bytes of the 32-bit tick (bf41..bf44) into *out under DI (memcpy 129b)
;----------------------------------------------------------------------------------------------
_desc_stamp_now::
	di
	ex	de,hl
	ld	hl,4h
	push	hl
	ld	hl,_os_tick32
	push	hl
	ex	de,hl
	push	hl
	call	_memcpy
	pop	de
	pop	de
	pop	de
	jr	_crit_exit_keep_ix

;----------------------------------------------------------------------------------------------
; idle_task_entry  (09a6h, 3 B)  task 0 (TASK_IDLE) handler: HL = 0, then falls into wdog_strobe; no code calls it,
; its address is the entry word of task_desc_table[0] in the CONST pool
;----------------------------------------------------------------------------------------------
_idle_task_entry::
	ld	hl,0h

;----------------------------------------------------------------------------------------------
; wdog_strobe  (09a9h, 18 B)  watchdog strobe: pulse port63 bit7 under DI (~12)
;----------------------------------------------------------------------------------------------
_wdog_strobe::
	di
	ld	a,(_port63_out_shadow)
	or	80h
	out0	(63h),a
	nop
	nop
	and	7fh
	out0	(63h),a
	jr	_crit_exit_keep_ix

;----------------------------------------------------------------------------------------------
; irq_disable  (09bbh, 2 B)  disable maskable interrupts (DI; ret) (~21)
;----------------------------------------------------------------------------------------------
_irq_disable::
	di
	ret

;----------------------------------------------------------------------------------------------
; crit_exit  (09bdh, 2 B)  re-enable interrupts if crit_nest==0 (leave critical section)
;----------------------------------------------------------------------------------------------
_crit_exit::
	pop	ix

;----------------------------------------------------------------------------------------------
; crit_exit_keep_ix  (09bfh, 10 B)  crit_exit entry past the pop-ix (EI if crit_nest==0) (~25)
;----------------------------------------------------------------------------------------------
_crit_exit_keep_ix::
	push	af
	ld	a,(_crit_nest)
	and	a
	jr	nz,L09c7
	ei
L09c7:
	pop	af
	ret

;----------------------------------------------------------------------------------------------
; sched_lock  (09c9h, 12 B)  DI + set scheduler-lock bit (ring_flags bf35 bit0) (~29)
;----------------------------------------------------------------------------------------------
_sched_lock::
	di
	push	af
	ld	a,(_ring_flags)
	or	1h
	ld	(_ring_flags),a
	pop	af
	ret

;----------------------------------------------------------------------------------------------
; sched_unlock  (09d5h, 19 B)  clear scheduler-lock; reschedule if pending (~28)
;----------------------------------------------------------------------------------------------
_sched_unlock::
	ld	a,(_ring_flags)
	and	0feh
	ld	(_ring_flags),a
	ld	a,(_nmi_latch)
	and	a
	jr	z,_crit_exit_keep_ix
	ld	l,2h
	jp	_rst_trap_common
	.end
