; KSCHED.ASM -- kernel scheduler (resident, hand assembly)
;==============================================================================================
; kern_sched.asm -- MTR2 (Nortel Millennium, Z180) NLA1X05 2.12 resident region
; cooperative scheduler, context stack, deadline checks, task-order sort, task-id / TCB address helpers
; Placement: CODE linked at 01c9h (ROM 0x01c9-0x04be, 758 B), logical == physical.
; Resident routine(s) at 01c9; the source of record, byte-exact against the ROM.
; Hand-written assembly (no SC180 codegen shapes: entries share tails / fall through into the next
; entry, IX frames are popped right after fetching stack args). C-callable entries follow the SC180
; ABI as observed here: arg1 in HL (its stack slot (ix+4) is not re-read), arg2.. at (ix+6),(ix+8);
; result in HL / A.  Register-ABI entry variants (L=task id, DE/BC=flag words, IX=TCB) are noted per fn.
; Names: _far_bBB_TTTT = the linker's __bank_entry veneer for bank BB:TTTT.
;==============================================================================================
	.z180
	.include	"ASM\TASKIDSA.INC"	; TASK_<role> kernel task ids + TASK_COUNT (generated per ROM)
	.extern	_ring_flags
	.extern	_crit_exit
	.extern	_ctx_nest_level
	.extern	_ctx_stack_ptr
	.extern	_cur_tcb
	.extern	_event_grp0
	.extern	_event_grp23
	.extern	_cur_task_id
	.extern	_os_tick
	.extern	_terminal_cond_msg_id
	.extern	_rst_trap_common
	.extern	_sysflag_c035_fanout_to_tasks
	.extern	_task_flags_notify_c044
	.extern	_task_flags_set40_notify
	.extern	_task_table
	.extern	_task_val_notify_c044
	.extern	_wdog_strobe
	.extern	_sched_flags_c043
	.extern	_sram_magic_cc86
	.extern	_sram_magic_marker_d
	.extern	_task_desc_table
	.extern	_evt_bcast_pending
	.extern	_sys_event_word
	.extern	_sys_stack_top

;----------------------------------------------------------------------------------------------
; scheduler_loop  (01c9h, 271 B)  non-preemptive scheduler: scan 46 (0x2e) TCBs, compute ready bits, dispatch first ready task (state bit 0x40); fragments continue at 02bf/039e
;----------------------------------------------------------------------------------------------
_scheduler_loop::
	di
	ld	sp,_sys_stack_top
	ld	hl,_ctx_stack_ptr+2		; context stack storage starts right after its pointer cell
	ld	(_ctx_stack_ptr),hl
	ei
	ld	a,(_sched_flags_c043)
	and	a
	call	nz,_sched_rebuild_task_order
L01db:
	ld	a,(_evt_bcast_pending)
	and	a
	call	nz,_sysflag_c035_fanout_to_tasks
	ld	hl,_task_table+23
	ld	bc,18h
	xor	a
	sbc	hl,bc
L01eb:
	ld	a,b
	cp	TASK_COUNT		; task id < number of TCBs
	jr	nc,L01db
	inc	b
	ld	de,18h
	add	hl,de
	ld	a,(hl)
	call	_tcb_addr_from_id
	ld	a,(ix+0h)
	tst	0fh
	jr	z,L020a
	tst	80h
	call	z,_task_val_notify_c044
	call	_task_deadline_check_all
L020a:
	ld	a,(ix+0h)
	tst	80h
	jr	nz,L01eb
	push	hl
	ld	a,(ix+0bh)
	cpl
	and	(ix+2h)
	ld	l,a
	ld	a,(ix+0ch)
	cpl
	and	(ix+3h)
	ld	h,a
	ld	a,(ix+0dh)
	cpl
	and	(ix+4h)
	ld	e,a
	ld	a,(ix+0eh)
	cpl
	and	(ix+5h)
	ld	d,a
	ld	a,(ix+0h)
	tst	10h
	jr	z,L0263
	ld	a,(ix+2h)
	ld	c,(ix+7h)
	and	c
	cp	c
	jr	nz,L026a
	ld	a,(ix+3h)
	ld	c,(ix+8h)
	and	c
	cp	c
	jr	nz,L026a
	ld	a,(ix+4h)
	ld	c,(ix+9h)
	and	c
	cp	c
	jr	nz,L026a
	ld	a,(ix+5h)
	ld	c,(ix+0ah)
	and	c
	cp	c
	jr	nz,L026a
L0263:
	ld	a,h
	or	l
	or	d
	or	e
	call	nz,_task_flags_set40_notify
L026a:
	ld	a,(ix+0h)
	tst	40h
	jr	nz,L0276
	pop	hl
	jp	L01eb
L0276:
	ex	(sp),hl
	ld	a,(hl)
	pop	hl
	ld	(_cur_task_id),a
	ld	(_cur_tcb),ix
	di
	ld	(_event_grp23),hl
	ld	(_event_grp0),de
	ld	a,l
	cpl
	and	(ix+2h)
	ld	(ix+2h),a
	ld	a,h
	cpl
	and	(ix+3h)
	ld	(ix+3h),a
	ld	a,e
	cpl
	and	(ix+4h)
	ld	(ix+4h),a
	ld	a,d
	cpl
	and	(ix+5h)
	ld	(ix+5h),a
	call	_task_flags_notify_c044
	and	0bfh
	and	0efh
	ld	(ix+0h),a
	xor	a
	ld	(ix+7h),a
	ld	(ix+8h),a
	ld	(ix+9h),a
	ld	(ix+0ah),a

;----------------------------------------------------------------------------------------------
; scheduler_loop_dispatch_return  (02bfh, 85 B)  scheduler tail: return-into-task path, context-depth dec, SRAM sentinel check (continuation of scheduler_loop; mis-split as a separate fn)
;----------------------------------------------------------------------------------------------
_scheduler_loop_dispatch_return::
	inc	a
	ld	(_ctx_nest_level),a
	ld	a,(_cur_task_id)
	call	_task_check_ctx
	ld	l,(ix+6h)
	ld	h,(ix+7h)
	ei
	push	de
	ld	bc,2d8h
	push	bc
	push	hl
	ex	de,hl
	ret
	; --- unreachable here, no direct call/jp to it anywhere in the ROM (dead entry or data; kept as ROM content) ---
	pop	de
	ld	ix,(_cur_tcb)
	di
	xor	a
	or	l
	call	nz,_task_flags_set40_notify
	ld	a,(_ctx_nest_level)
	dec	a
	ld	(_ctx_nest_level),a
	jp	nz,_ctx_restore_pop
	ei
	ld	a,(_ring_flags)
	and	20h
	jp	z,_scheduler_loop
	ld	hl,(_sram_magic_cc86)
	ld	bc,0a55ah
	xor	a
	sbc	hl,bc
	ld	hl,182eh
	jp	nz,_panic_dispatch
	ld	hl,(_sram_magic_marker_d)
	ld	bc,0a55ah
	xor	a
	sbc	hl,bc
	ld	hl,1836h
	jp	z,_scheduler_loop

;----------------------------------------------------------------------------------------------
; panic_dispatch  (0314h, 8 B)  fatal-panic entry: latch panic_code (b969), stop PRT, spin ~0xB00, then panic_fatal(10)
;----------------------------------------------------------------------------------------------
_panic_dispatch::
	ld	(_terminal_cond_msg_id),hl
	ld	l,0ah
	jp	_rst_trap_common

;----------------------------------------------------------------------------------------------
; sys_event_word_or_hl  (031ch, 14 B)  sys_event_word (bf38/bf39) |= HL (system event-flag word; context_push also borrows it as SP scratch)
;----------------------------------------------------------------------------------------------
; bf38/bf39 = system event-flag word: this ORs HL in; the scheduler moves it to the event bytes bebb/bebc; context_push borrows the cell as SP scratch and zeroes it after
_sys_event_word_or_hl::
	ld	a,(_sys_event_word)
	or	l
	ld	l,a
	ld	a,(_sys_event_word+1)
	or	h
	ld	h,a
	ld	(_sys_event_word),hl
	ret

;----------------------------------------------------------------------------------------------
; context_push  (032ah, 116 B)  save cur ctx (bebb/bebd/b96d/bebf) on ctx stack (b96f), switch task id, nesting limit 4 else panic 0x182c
;----------------------------------------------------------------------------------------------
_context_push::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	call	_wdog_strobe
	push	ix
	ld	a,(_cur_task_id)
	push	af
	ld	ix,(_cur_tcb)
	push	ix
	ld	ix,(_event_grp23)
	push	ix
	ld	ix,(_event_grp0)
	push	ix
	call	_task_check_id
	ld	(_cur_task_id),a
	ld	(_cur_tcb),ix
	ld	(_event_grp23),de
	ld	de,(_sys_event_word)
	ld	(_event_grp0),de
	ld	a,(_ctx_nest_level)
	sub	4h
	ld	hl,182ch
	jp	nc,_panic_dispatch
	di
	ld	hl,(_ctx_stack_ptr)
	ld	(_sys_event_word),sp
	ld	de,(_sys_event_word)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(_ctx_stack_ptr),hl
	ld	de,0h
	ld	(_sys_event_word),de
	push	bc
	pop	de
	ld	a,(_ctx_nest_level)
	jp	_scheduler_loop_dispatch_return

;----------------------------------------------------------------------------------------------
; ctx_restore_pop  (039eh, 36 B)  context pop: unwind ctx stack (b96f) restoring bebb/bebd/b96d/bebf (scheduler nested-return path)
;----------------------------------------------------------------------------------------------
_ctx_restore_pop::
	ld	hl,(_ctx_stack_ptr)
	dec	hl
	ld	d,(hl)
	dec	hl
	ld	e,(hl)
	ld	(_ctx_stack_ptr),hl
	ex	de,hl
	ld	sp,hl
	pop	hl
	ld	(_event_grp0),hl
	pop	hl
	ld	(_event_grp23),hl
	pop	hl
	ld	(_cur_tcb),hl
	pop	af
	ld	(_cur_task_id),a
	ld	a,(ix+0h)
	and	40h
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; task_deadline_check_all  (03c2h, 24 B)  call task_deadline_check for each of the 4 deadline groups of a TCB
;----------------------------------------------------------------------------------------------
_task_deadline_check_all::
	push	hl
	push	ix
	pop	hl
	ld	de,0fh
	add	hl,de
	ld	c,1h
	call	_task_deadline_check
	call	_task_deadline_check
	call	_task_deadline_check
	call	_task_deadline_check
	pop	hl
	ret

;----------------------------------------------------------------------------------------------
; task_deadline_check  (03dah, 47 B)  deadline expiry: if os_tick >= TCB deadline, clear pending bit and set fired bit (TCB+4)
;----------------------------------------------------------------------------------------------
_task_deadline_check::
	push	hl
	di
	ld	a,(ix+0h)
	tst	c
	jr	z,L0402
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	de,(_os_tick)
	xor	a
	sbc	hl,de
	jr	z,L03f3
	jp	p,L0402
L03f3:
	ld	a,c
	cpl
	and	(ix+0h)
	ld	(ix+0h),a
	ld	a,(ix+4h)
	; --- entry called directly from banked code (unnamed) ---
_res_03fe::
	or	c
	ld	(ix+4h),a
L0402:
	ei
	pop	hl
	inc	hl
	inc	hl
	sla	c
	ret

;----------------------------------------------------------------------------------------------
; sched_rebuild_task_order  (0409h, 55 B)  init 0x2e-entry order table @ba71, then sort
;----------------------------------------------------------------------------------------------
_sched_rebuild_task_order::
	push	ix
	push	iy
	xor	a
	ld	(_sched_flags_c043),a
	ld	hl,_task_table+23
	ld	de,18h
L0417:
	ld	(hl),a
	add	hl,de
	inc	a
	cp	TASK_COUNT		; task id < number of TCBs
	jr	c,L0417
	ld	b,0h
	ld	de,_task_table+23
L0423:
	ld	c,b
	inc	c
	ld	hl,18h
	add	hl,de
L0429:
	ld	a,(hl)
	call	_tcb_addr_from_id
	push	ix
	pop	iy
	ld	a,(de)
	call	_tcb_addr_from_id
	push	bc
	ld	a,(ix+1h)
	cp	(iy+1h)
	jr	nc,L0443
	ld	c,(hl)
	ld	a,(de)

;----------------------------------------------------------------------------------------------
; task_table_priority_sort  (0440h, 37 B)  bubble sort of the task order table by TCB key (stride 0x18)
;----------------------------------------------------------------------------------------------
_task_table_priority_sort::
	ld	(hl),a
	ld	a,c
	ld	(de),a
L0443:
	ld	bc,18h
	add	hl,bc
	pop	bc
	inc	c
	ld	a,c
	cp	TASK_COUNT		; task id < number of TCBs
	jr	c,L0429
	inc	b
	ld	hl,18h
	add	hl,de
	ex	de,hl
	ld	a,b
	inc	a
	cp	TASK_COUNT		; task id < number of TCBs
	jr	c,L0423
	pop	iy
	pop	ix
	ld	a,(_sched_flags_c043)
	and	a
	jr	nz,_sched_rebuild_task_order
	ret

;----------------------------------------------------------------------------------------------
; task_swap_byte1  (0465h, 36 B)  validate id, swap TCB byte+1 with arg, return old; sets sched_flags_c043 (bf45)
;----------------------------------------------------------------------------------------------
_task_swap_byte1::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	ix
	call	_task_check_id
	ld	c,(ix+1h)
	ld	(ix+1h),e
	ld	a,1h
	ld	(_sched_flags_c043),a
	ld	a,c
	pop	ix
	ret

;----------------------------------------------------------------------------------------------
; task_id_valid  (0489h, 8 B)  A = (id < 0x2e) predicate (L=id): LD A,L; CP 0x2e; LD A,1; RET C ...
;----------------------------------------------------------------------------------------------
_task_id_valid::
	ld	a,l
	cp	TASK_COUNT		; task id < number of TCBs
	ld	a,1h
	ret	c
	xor	a
	ret

;----------------------------------------------------------------------------------------------
; task_tcb_ptr_by_id  (0491h, 11 B)  HL = TCB address for id (via task_check_id), IX preserved
;----------------------------------------------------------------------------------------------
_task_tcb_ptr_by_id::
	push	ix
	call	_task_check_id
	push	ix
	pop	hl
	pop	ix
	ret

;----------------------------------------------------------------------------------------------
; task_check_id  (049ch, 1 B)  validate id <54 (else panic 0x182d); falls into tcb_addr_from_id
;----------------------------------------------------------------------------------------------
_task_check_id::
	ld	a,l

;----------------------------------------------------------------------------------------------
; tcb_addr_from_id  (049dh, 25 B)  IX = task_table (0xBA5A) + id*0x18 (MLT); panic 0x182d if id >= 0x2e
;----------------------------------------------------------------------------------------------
_tcb_addr_from_id::
	ld	ix,_task_table
	push	hl
	ld	h,18h
L04a4:
	ld	l,a
	mlt	hl
	ex	de,hl
	add	ix,de
	ex	de,hl
	pop	hl
	cp	TASK_COUNT		; task id < number of TCBs
	ret	c
	nop
	ld	hl,182dh
	jp	_panic_dispatch

;----------------------------------------------------------------------------------------------
; task_check_ctx  (04b6h, 9 B)  validate id vs 8-byte ROM descriptor table @2a56 (IX=2a56+id*8); panic if bad
;----------------------------------------------------------------------------------------------
_task_check_ctx::
	ld	ix,_task_desc_table
	push	hl
	ld	h,8h
	jr	L04a4
	.end
